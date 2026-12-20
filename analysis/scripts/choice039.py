"""Test the menu consumer at 0x19576 on a real m68000 instruction path."""
from codec import *
import subprocess,tempfile,itertools
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
img[0x91fe:0x92fe]=src[0x91fe:0x92fe]
def stub(addr,code):
 b=bytes.fromhex(code);img[addr-65536:addr-65536+len(b)]=b
# Keep menu construction. Replace UI and the branch back to the scene loop.
img[0x9576:0x95d0]=src[0x9576:0x95d0]
stub(0x195d0,'4e75')
stub(0x1247a,'4e75')
stub(0x12cc8,'7000 4e75')
dest=0x200000
def emit(code):img.extend(bytes.fromhex(code))
emit('287c 00039a56 267c 00200000 2a7c 00038000')
expected=bytearray();rows=[]
for proof,info in itertools.product(range(3),repeat=2):
 for choice in range(2+bool(proof)+bool(info)):
  emit('3b7c %04x ffee 3b7c %04x fff0 3b7c ffff fffa'%(proof,info))
  emit('397c %04x cf84 397c 0014 efd6 4eb9 00019576'%choice)
  emit('36ed ffee 36ed fff0 36ed fff2 36ed fffa 36ec efd6')
  show=proof and choice==2
  ask=info and choice==2+bool(proof)
  state=[0 if show else proof,info-ask,int(show or ask),12 if show else 20 if ask else 65535,20+ask]
  expected.extend(struct.pack('>5H',*state))
  rows.append([proof,info,choice,*state])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as folder:
 f=Path(folder)/'choice039.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=folder,timeout=30)
assert actual==expected,(len(actual),actual[:50],expected[:50])
with (out/'choice039.tsv').open('w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow('proof info choice proofLeft infoLeft changed scene nextInfo'.split());w.writerows(rows)
