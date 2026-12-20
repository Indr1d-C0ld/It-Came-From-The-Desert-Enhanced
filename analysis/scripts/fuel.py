"""Elmer, flag 51, initial reserve and consumption on the Amiga 68000."""
from codec import *
import json,tempfile,subprocess
src=(root/'dshell.bin').read_bytes()
story=json.loads((out/'story.json').read_text())
def windows(records):
 return {16-int(r['id'].split('-')[0]):b['time'] for r in records for b in r['branches']
         if any('>51' in p[-1] for _,p in b['raw'])}
days=windows(story['Amiga'])
assert days==windows(story['DOS'])=={10:[10,19],11:[10,19],12:[9,19],14:[11,17]}
img=bytearray(0x30000)
img[0x70a2:0x715c]=src[0x70a2:0x715c]
for a,b in [(0xbfde,0xbfee),(0xc186,0xc18c),(0xc766,0xc804)]:
 img[a:b]=src[a:b];img[b:b+2]=bytes.fromhex('4e75')
for vec in [0x80b6,0x80c2]:
 a=0x19a56+vec;img[a:a+2]=bytes.fromhex('4e75')
rng=0x19a56+0x8188
img[rng:rng+6]=bytes.fromhex('302c 0700 4e75')
dest=0x200000
def emit(s):img.extend(bytes.fromhex(s))
emit('287c 00039a56')
expected=bytearray()
def result(value):
 emit('33c0 %08x'%(dest+len(expected)))
 expected.extend(struct.pack('>h',value))
def word(offset,value):
 emit('302c %04x'%offset);result(value)
def setword(offset,value):
 emit('397c %04x %04x'%(value,offset))
def flag(k):
 emit('3f3c %04x 4eb9 000170ca 544f'%k)
rows=[]
for count in range(5):
 emit('4eb9 000170a2')
 setword(0x8432,0)
 for k in [50]+[51]*count+[52]:flag(k)
 emit('4eb9 0001bfde 4eb9 0001c186')
 word(0x8432,count);word(0x073c,400+50*count);word(0x0738,400+50*count)
 emit('3f3c 0033 4eb9 0001711c 544f');result(int(count>0))
for fuel in [0,1,39,40,41,400,600]:
 for trigger in [0,1]:
  for stage in range(6):
   for roll in [0,1]:
    for offset,value in [(0x738,fuel),(0xb02e,trigger),(0x4e6,stage),(0x700,roll),(0x50a,999)]:
     setword(offset,value)
    emit('4eb9 0001c766')
    active=int(bool(fuel and trigger))
    left=fuel-active
    step=(stage+1 if stage<5 else 4) if active else max(0,stage-1)
    output=0 if left<40 and roll==0 else 11*step
    emit('3004');result(output)
    word(0x738,left);word(0x4e6,step);word(0x50a,1000*active)
    rows.append([fuel,trigger,stage,roll,left,step,output])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'fuel.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
assert actual==expected
with open(out/'fuel.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow('fuel trigger stage rng left next output'.split())
 w.writerows(rows)
(out/'fuel.json').write_text(json.dumps(days))
print('FUEL OK',len(rows),days)

# Execute only the 16-bit range check from the DOS gauge. BIOS boot in an isolated VM.
exe=(pc/'UNDER.EXE').read_bytes()
base=struct.unpack_from('<H',exe,8)[0]*16
start=exe.index(bytes.fromhex('833eca3d007d06'),base+0x3323,base+0x3370)
check=exe[start:start+27]
assert check.hex()=='833eca3d007d06c706ca3d0000813eca3d90017e06c706ca3d9001'
samples=[-1,0,1,39,40,399,400,401,450,500,550,600]
boot=bytearray.fromhex('fa 31c0 8ed8 8ed0 bc007c eb1c')+check+b'\xc3'
for n in samples:
 boot.extend(bytes.fromhex('c706 ca3d')+struct.pack('<h',n)+b'\xe8'+struct.pack('<h',12-len(boot)-9)+bytes.fromhex('a1ca3d e6e9 88e0 e6e9'))
boot.extend(bytes.fromhex('b001 e6f4 f4'))
assert len(boot)<=510
with tempfile.TemporaryDirectory() as d:
 disk=Path(d)/'probe.img'
 disk.write_bytes((boot.ljust(510,b'\0')+b'\x55\xaa').ljust(1474560,b'\0'))
 report=Path(d)/'result'
 proc=subprocess.run(['qemu-system-i386','-accel','tcg','-display','none','-no-reboot',
  '-nic','none','-monitor','none','-serial','none','-debugcon','file:'+str(report),
  '-device','isa-debug-exit,iobase=0xf4,iosize=0x04','-boot','a','-drive',
  'file='+str(disk)+',if=floppy,format=raw,readonly=on'],timeout=15)
 assert proc.returncode==3
 values=struct.unpack('<12h',report.read_bytes())
assert list(values)==[max(0,min(i,400)) for i in samples]
(out/'fuel-dos.tsv').write_text('before\tafter\n'+''.join(f'{a}\t{b}\n' for a,b in zip(samples,values)))
print('DOS GAUGE OK',len(samples))
