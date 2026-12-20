"""Capture the menu list passed by 0x191fe on a real m68000 instruction path."""
from codec import *
import subprocess,tempfile,itertools
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
img[0x91fe:0x92fe]=src[0x91fe:0x92fe]
def stub(addr,code):
 b=bytes.fromhex(code);img[addr-65536:addr-65536+len(b)]=b
# Capture count, then copy each linked node's label address via its +8 link.
stub(0x1247a,'206f 0004 7000 1028 0001 36c0 2068 0002 5340 26d0 2068 0008 51c8 fff8 4e75')
stub(0x12cc8,'7000 4e75')
dest=0x200000
def emit(code):img.extend(bytes.fromhex(code))
emit('287c 00039a56 267c 00200000')
expected=bytearray();rows=[]
for evidence,info in itertools.product([0,1,2,0xffff],repeat=2):
 emit('397c ffff efd4 2f3c %04x%04x 42a7 4eb9 000191fe 504f 36ec efd4'%(evidence,info))
 labels=[0x92d8,0x92da]+([0x92dc] if evidence else [])+([0x92ee] if info else [])
 idx=len(labels)-1 if info else 65535
 expected.extend(struct.pack('>H',len(labels)))
 for addr in labels:expected.extend(struct.pack('>I',addr+65536))
 expected.extend(struct.pack('>H',idx))
 rows.append([evidence,info,len(labels),','.join(hex(x+65536) for x in labels),idx if info else 'unchanged'])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as folder:
 f=Path(folder)/'proof038.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=folder,timeout=30)
assert actual==expected,(len(actual),actual[:50],expected[:50])
with (out/'proof038.tsv').open('w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow('proof info count labels infoIndex'.split());w.writerows(rows)
for offset in (0x92dc,0x92ee):
 label=src[offset:].split(b'\0')[0]
 assert (pc/'SHELL.EXE').read_bytes().index(label)=={0x92dc:0xfb2a,0x92ee:0xfb3c}[offset]
 print(hex(offset),label,[(p.name,hex(p.read_bytes().find(label))) for p in pc.glob('*.EXE') if label in p.read_bytes()])
