"""Test the evidence ledger at 0x19426 on a real m68000 instruction path."""
from codec import *
import subprocess,tempfile,itertools
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
img[0x9426:0x949a]=src[0x9426:0x949a]
def stub(addr,code):
 b=bytes.fromhex(code);img[addr-65536:addr-65536+len(b)]=b
stub(0x39a56-0x7f7a,'342f 0004 3003 4e75')
stub(0x1949a,'4e75')
dest=0x200000
def emit(code):img.extend(bytes.fromhex(code))
emit('287c 00039a56 267c 00200000 2a7c 00038000 397c 0001 cf48')
expected=bytearray();rows=[]
for day,mask,known in itertools.product(range(16),range(16),range(2)):
 offset=0xefaa+2*day
 prior=5 if known else 0
 emit('397c %04x 83c8 397c %04x %04x 3b7c %04x fff6 7400 760%d'%(day,prior,offset,mask,known))
 emit('4eb9 00019426 36ec %04x 36ed fffa 36ed ffee 36ed fff0 36c2'%offset)
 state=[prior|mask,3 if mask else known if day>12 else 2,int(bool(mask)),0,220 if not mask and day>12 else 0]
 expected.extend(struct.pack('>5H',*state))
 rows.append([day,mask,known,prior,*state])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as folder:
 f=Path(folder)/'ledger041.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=folder,timeout=30)
assert actual==expected,(len(actual),actual[:50],expected[:50])
with (out/'ledger041.tsv').open('w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow('counter mask flag220 prior stored scene proof info query'.split());w.writerows(rows)
