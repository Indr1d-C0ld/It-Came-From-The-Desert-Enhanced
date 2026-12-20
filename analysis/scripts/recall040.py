"""Test the menu consumer at 0x1949a on a real m68000 instruction path."""
from codec import *
import subprocess,tempfile,itertools
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
img[0x949a:0x9556]=src[0x949a:0x9556]
def stub(addr,code):
 b=bytes.fromhex(code);img[addr-65536:addr-65536+len(b)]=b
# Capture first word passed to the flag vector and to the scene renderer.
stub(0x39a56-0x7f80,'342f 0004 4e75')
stub(0x122ba,'362f 0004 4e75')
stub(0x19556,'4e75')
dest=0x200000
def emit(code):img.extend(bytes.fromhex(code))
emit('287c 00039a56 267c 00200000 2a7c 00038000')
expected=bytearray();rows=[]
for mask,seen,nextInfo in itertools.product(range(16),range(16),[16,17]):
 emit('3b7c 0001 fff2 3b7c 000c fffa 3b7c 0001 ffee 426d fff0')
 emit('3b7c %04x fff4 397c %04x efd6 7400 7600'%(mask,nextInfo))
 for i in range(4):emit('397c %04x %04x'%((seen>>i)&1,0xefca+i*2))
 emit('4eb9 0001949a 36ed fff4 36ed ffee 36ed fff0 36c2 36c3')
 for i in range(4):emit('36ec %04x'%(0xefca+i*2))
 bit=mask&-mask
 i=bit.bit_length()-1
 flag=225+i if mask and not seen&bit else 0
 scene=(4 if flag else 8)+i if mask else 12
 state=[mask-bit,int(bool(mask)),int(bool(mask) and nextInfo<17),flag,scene]
 expected.extend(struct.pack('>9H',*state,*[((seen|bit)>>k)&1 for k in range(4)]))
 rows.append([mask,seen,nextInfo,*state,seen|bit])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as folder:
 f=Path(folder)/'recall040.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=folder,timeout=30)
assert actual==expected,(len(actual),actual[:50],expected[:50])
with (out/'recall040.tsv').open('w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow('mask seen nextInfo remaining enabled addedInfo flag scene seenAfter'.split());w.writerows(rows)
