"""Amiga fire loop. Real random service, synthetic MovE objects and AV calls."""
from codec import *
import itertools,json,tempfile,subprocess
src=(root/'dshell.bin').read_bytes()
base=0x29a56
img=bytearray(0x30000)
dest=0x200000
for lo,hi in [(0xb7b2,0xbd48),(0x1ec06,0x1ec42),(base-0x7db8,base-0x7db2),(base-0x33fc,base-0x3388),(base-0x6944,base-0x6908)]:
 img[lo:hi]=src[lo:hi]
def table(off,n=8):return list(struct.unpack_from('>%dH'%n,src,base-off))
x,y,cap,wait=table(0x6944),table(0x6934),table(0x6924),table(0x6914,6)
def stub(off,code):
 a=base+off-65536;b=bytes.fromhex(code);img[a:a+len(b)]=b
stub(0x822a,'203c 0003aa56 4e75')
for off in (0x8266,0x8272):stub(off,'4e75')
def emit(s):img.extend(bytes.fromhex(s))
def word(off,v):emit('397c %04x %04x'%(v,off))
def store(off,v):emit('297c %08x %04x'%(v,off))
expected=bytearray()
def check(off,v):
 emit('33ec %04x %08x'%(off,dest+len(expected)))
 expected.extend(struct.pack('>h',v))
emit('287c 00039a56')
store(0xfebe,0x3aa56);store(0x84,0x3aa56);word(0x100c,12)
# Each active jet at age 11 ends, testing the open edges around each target.
hits=[]
for i,dx,dy,level in itertools.product(range(8),[-8,-7,0,7,8],[-8,-7,0,7,8],[1,2]):
 k=i*2
 word(0x102a,11);word(0x432+k,1);word(0x442+k,level)
 word(0x92,1);word(0x9c,x[i]+dx);word(0xa6,y[i]+64+dy)
 emit('4eb9 0001bade')
 left=level-int(abs(dx)<8 and abs(dy)<8)
 check(0x92,0);check(0x442+k,left);check(0x432+k,int(left>0))
 hits.append([i,dx,dy,level,left])
 word(0x432+k,0);word(0x442+k,0)
# The windows of targets 5 and 6 overlap. A single completed jet affects both.
for i in [4,5]:
 word(0x432+2*i,1);word(0x442+2*i,1)
word(0x92,1);word(0x9c,95);word(0xa6,219)
emit('4eb9 0001bade')
for i in [4,5]:
 check(0x432+2*i,0);check(0x442+2*i,0)
word(0x102a,10);word(0xb02e,1)
for i in range(6):
 word(0x8a,100+i);word(0x8c,190+i);emit('4eb9 0001bade')
 check(0x268,min(i+1,5))
for i in range(5):
 check(0x92+2*i,1);check(0x9c+2*i,100+i);check(0xa6+2*i,190+i)
# Reset random state after spray calls.
for i in range(58):word(0xcc04+i*2,table(0x33fc,58)[i])
a=table(0x33fa,57);idx=0
def roll(n):
 global idx
 idx=(idx-1)%57;j=(idx+7)%57
 a[j]=(a[j]+a[idx])&65535
 return a[j]%n
trace=[]
def burn(levels,timers,clock,ticks):
 word(0x462,clock);word(0xfec8,1);word(0x26a,0)
 for i in range(8):
  word(0x432+2*i,int(levels[i]>0));word(0x442+2*i,levels[i]);word(0x452+2*i,timers[i])
 for t in range(ticks):
  emit('4eb9 0001b7b2')
  if clock==0:
   clock=4+roll(16)
   if roll(4)==0:
    for _ in range(10):
     j=roll(8)
     if not levels[j]:
      levels[j]=1
      break
  else:clock-=1
  total=sum(levels)
  for i,h in enumerate(levels):
   if h:
    if timers[i]:timers[i]-=1
    else:
     levels[i]=min(cap[i],h+1);timers[i]=wait[levels[i]]
   check(0x442+2*i,levels[i]);check(0x452+2*i,timers[i])
  check(0x430,total);check(0x462,clock);check(0x26a,int(total==0 or total>=20));check(0xfec8,int(total<20))
  if ticks>1:trace.append([clock,total,*levels,*timers])
  if not total or total>=20:break
burn([5]+[0]*7,[80]*8,40,2000)
assert trace[-1][1]>=20
for total in range(25):
 rem=total;levels=[]
 for limit in cap:
  levels.append(min(rem,limit));rem-=levels[-1]
 burn(levels,[0]*8,1,1)
def step(x,v,d,lo,hi):
 if d>0:v+=2 if x<hi else -int(v/4)-1
 elif d<0:v+=-2 if x>lo else -int(v/4)+1
 elif v:v-=int(v/4)+(1 if v>0 else -1)
 v=min(8,max(-8,v))
 return x+v,v
rows=[]
for x,y in [(40,165),(41,166),(160,180),(299,239),(300,240),(320,260),(20,50)]:
 for dx,dy,v in itertools.product(range(-1,2),range(-1,2),range(-8,9)):
  args=[x,y,v,-v,dx,dy]
  for off,val in zip([0x8a,0x8c,0x8e,0x90,0xb02a,0xb02c],args):word(off,val&65535)
  emit('4eb9 0001b97c')
  a,b=step(x,v,dx,40,300);c,d=step(y,-v,dy,165,240)
  for off,val in zip(range(0x8a,0x92,2),[a,c,b,d]):check(off,val)
  rows.append(args+[a,c,b,d])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'embers.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
if actual!=expected:
 j=next(i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b)
 raise AssertionError((j,actual[j],expected[j]))
movies=json.loads((out/'movies.json').read_text())
film=movies['Amiga/FIRE/FIAN']
assert film==movies['DOS/FIRE/FIAN']
(out/'embers.json').write_text(json.dumps(dict(x=table(0x6944),y=table(0x6934),cap=cap,wait=wait,aim=rows,hits=hits,trace=trace)))
print('EMBERS OK',len(trace),len(hits),len(expected)//2,len(film['tracks']))
