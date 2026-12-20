"""Execute the original turning function and the emergence branch with eight live slots."""
import struct, subprocess, tempfile, json,base64
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=root/'research'
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
img[0xca5e:0xd57c]=src[0xca5e:0xd57c]
base=0x39a56
dest=0x50000
def emit(code):img.extend(bytes.fromhex(code))
def word(off,value):struct.pack_into('>H',img,base-0x10000+off,value)
for slot in range(8):
 word(0x256+slot*2,1)
 word(0xe6+slot*2,3)
emit('287c %08x'%base)
expected=bytearray()
for a in range(16):
 for b in range(16):
  emit('2f3c %04x %04x 4eb9 0001d51e 584f 13c0 %08x'%(a,b,dest+len(expected)))
  d=(b-a)%16
  expected.append((a+(1 if 0<d<8 else -1 if d>8 else 0))%16)
for tick in range(1,13):
 emit('4eb9 0001ca5e')
 for slot in range(8):
  for off,value in [(0x256,1+(tick==12)),(0x4c0,tick//4%3),(0xe6,3-tick%4)]:
   emit('302c %04x 33c0 %08x'%(off+slot*2,dest+len(expected)))
   expected.extend(struct.pack('>H',value))
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'swarm.elf';p.write_bytes(img);p.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(p)],cwd=d,timeout=10)
assert actual==expected
maps=json.loads((out/'under.json').read_text())['maps']
holes=[[i for i,t in enumerate(base64.b64decode(m['ids'])) if t==41] for m in maps]
assert list(map(len,holes))==[1,2,2,2,4,5]
(out/'swarm.json').write_text(json.dumps(dict(turn=list(actual[:256]),emergence=list(struct.unpack('>288H',actual[256:])),holes=holes)))
print('SWARM OK 256 rotations + 288 words')
