"""Surface detection and sliding collision masks, dshell 68000."""
from codec import *
import json,itertools,tempfile,subprocess
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
for a,b in [(0x1348c,0x13530),(0x13cca,0x13d5e),(0x13dba,0x13ff6)]:img[a:b]=src[a:b]
dest=0x200000
def emit(s):img.extend(bytes.fromhex(s))
def word(off,v):emit('397c %04x %04x'%(v,off))
expected=bytearray()
def check(off,v):
 emit('33ec %04x %08x'%(off,dest+len(expected)))
 expected.extend(struct.pack('>H',v))
emit('287c 00039a56')
word(0xfd8a,300);word(0xfd8c,200)
tests=[]
for i,dx,dy,flag,mode in itertools.product([0,9],[-161,-160,-159,0,159,160,161],[-101,-100,-99,0,99,100,101],[0,1],[0,1]):
 offset=i*22
 word(0xaf6,mode);word(0xf38e+offset,flag*256);word(0xf384+offset,0);word(0xf386+offset,0)
 lock=flag or int(not mode and abs(dx)<160 and abs(dy)<100)
 for cycle in range(2):
  emit('3f3c %04x 2f3c %04x %04x 4eb9 0002348c 5c4f'%(200+dy,i,300+dx))
  check(0xf38e+offset,lock*256)
  check(0xf384+offset,285 if flag or cycle and lock else 0)
  check(0xf386+offset,185 if flag or cycle and lock else 0)
 tests.append([dx,dy,flag,mode,lock])
collisions=[]
for x,y,u,v in itertools.product([-31,-30,-29,0,29,30,31],repeat=4):
 emit('2f3c %04x %04x 2f3c 012c 00c8 2f3c 001e 001e 2f3c %04x %04x 4eb9 00023cca 4fef 0010'%(300+u,200+v,300+x,200+y))
 val=(2*(abs(u)<30)+(abs(v)<30)) if abs(x)<30 and abs(y)<30 else 0
 emit('33c0 %08x'%(dest+len(expected)))
 expected.extend(struct.pack('>H',val))
 collisions.append([x,y,u,v,val])
# Non-destructive overlap query with WANI sprite dimensions in synthetic headers.
frames=[[int(r['width']),int(r['height'])] for r in csv.DictReader(open(out/'frames.tsv'),delimiter='\t') if r['name'].startswith('WANI/ANTS')]
assert len(frames)==32
word(0xfd58,1);word(0xf37c,300);word(0xf37e,200);word(0xf38e,1)
for idx,(w,h) in enumerate(frames):
 word(0xf388,idx)
 emit('297c 0003aa56 %04x'%(0xfc14+4*idx))
 word(0x1002,h);word(0x1004,w*256)
 for x,y in itertools.product([4,5,w//2,w-1,w],[4,5,h//2,h-1,h]):
  emit('3f3c 0001 2f3c 0004 0004 2f3c %04x %04x 4eb9 00023dba 4fef 000a'%(300+x,200+y))
  emit('33c0 %08x'%(dest+len(expected)))
  expected.extend(struct.pack('>H',4<x<w and 4<y<h))
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'chase.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
if actual!=expected:
 j=next(i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b)
 raise AssertionError((j,actual[j],expected[j]))
(out/'chase.json').write_text(json.dumps(dict(sizes=frames,detect=tests,contacts=collisions)))
print('CHASE OK',len(tests),len(collisions),len(expected)//2)
