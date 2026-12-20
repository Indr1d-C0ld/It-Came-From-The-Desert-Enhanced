"""Replay day gate, map entry and message dispatch, twice per case."""
from codec import *
import json,tempfile,subprocess
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
base=0x29a56
for a,b in [(0x5d04,0x5d2a),(0x43b8,0x4418),(0x4062,0x407a),
            (0x70a2,0x715c),(0x90dc,0x91ac),(0x21ad6,0x21ae2)]:
 img[a:b]=src[a:b]
def patch(i,s):
 b=bytes.fromhex(s);img[i:i+len(b)]=b
# Stop at boundaries of unrelated UI code. Ignore disk calls, capture text pointer.
patch(0x5d2a,'4e75')
patch(0x4418,'4e5d 4e75')
patch(0x405e,'4e55 0000')
patch(0x407a,'4e5d 4e75')
for addr in (base-0x7de2,base-0x7da0,base-0x7ff2,0xb62):patch(addr,'4e75')
patch(0x4328,'296f 0004 1800 4e75')
dest=0x200000
def emit(s):img.extend(bytes.fromhex(s))
emit('287c 00039a56')
expected=bytearray()
def result(value):
 emit('33c0 %08x'%(dest+len(expected)))
 expected.extend(struct.pack('>H',value))
rows=[]
for day in range(1,16):
 for mask in range(16):
  for prior in (0,1):
   emit('4eb9 000170a2 4eb9 000190dc 426c 8400 426c 853e 397c %04x 83c8'%(15-day))
   for f in [225+i for i in range(4) if mask>>i&1]+[233]*prior:
    emit('3f3c %04x 4eb9 000170ca 544f'%f)
   active=int(day>=11 or prior)
   full=int(mask==15)
   for visit in (1,2):
    emit('4eb9 00015d04 4eb9 000143b8')
    for f,v in [(233,active),(234,full)]+[(k,1-active) for k in range(240,244)]:
     emit('3f3c %04x 4eb9 0001711c 544f'%f);result(v)
    tell=int(active and not full and visit==1)
    emit('302c 8400');result(active)
    emit('302c 853e');result(tell)
    emit('42ac 1800 42a7 4eb9 0001405e 584f 302c 1800');result(tell)
    emit('302c 1802');result(0x420c*tell)
    emit('302c 853e');result(0)
    rows.append([day,mask,prior,visit,active,full,tell])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'alert.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
assert actual==expected
with open(out/'alert.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow('day evidence prior233 visit flag233 flag234 car'.split())
 w.writerows(rows)
en=src[0x420c:].split(b'\0')[0].decode('ascii')
it='Allerta generale. Controlla la strada e cerca la macchina del sindaco.'
(out/'alert.json').write_text(json.dumps(dict(day=min(r[0] for r in rows if not r[2] and r[-1]),text=[it,en]),ensure_ascii=False)+'\n')
print('ALERT OK',len(rows),len(expected))
