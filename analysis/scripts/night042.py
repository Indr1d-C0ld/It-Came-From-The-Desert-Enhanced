"""Connect the original clock to the hourly and midnight handlers for three hours."""
from codec import *
import json,tempfile,subprocess
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
base=0x29a56
for a,b in [(0x44b2,0x451a),(0x4ac4,0x4cb6),(0x70a2,0x715c),(0x21adc,0x21ae2),(0x21e96,0x2228c)]:
 img[a:b]=src[a:b]
img[0x5406:0x54d0]=src[0x5406:0x54d0]
for off in [0x8cfe,0x9020,0x7108,0x6126,0x72a2]:
 img[off:off+2]=bytes.fromhex('4e75')
# The first two lists overlap the ELF header. Relocate all lists together.
img[0x18000:0x1809a]=src[:0x9a]
def ptr(i):
 p=struct.unpack_from('>I',src,i)[0]-65536
 struct.pack_into('>I',img,i,0x28000+p)
 return p
lists=[]
for day in range(15):
 a=ptr(0x21e96+4*day);b=ptr(0x21ed2+4*day)
 sites=list(src[a:src.index(0,a)])
 levels=list(src[b:b+len(sites)])
 assert src[b+len(sites)]==255
 lists.append((sites,levels,b))
rates=list(src[base-0x7aa6:base-0x7aa2])
assert rates==[1,1,2,3]
dest=0x200000
def emit(s):img.extend(bytes.fromhex(s))
emit('287c 00039a56')
expected=bytearray()
def check(addr,data):
 for i,v in enumerate(data):
  emit('13f9 %08x %08x'%(addr+i,dest+len(expected)))
  expected.append(v)
def result(off,n):check(65536+base+off,struct.pack('>H',n))
rows=[]
for day,(sites,levels,b) in enumerate(lists):
 for alert in (0,1):
  for initial in ([0]*4,[5]*4,[1,1,1,1],[6,7,12,18]):
   emit('4eb9 000170a2 4eb9 000144b2 397c %04x 83c8 426c fd82'%day)
   if alert:emit('3f3c 00e9 4eb9 000170ca 544f')
   for j,n in enumerate([99,40,60,80]):result(-0xe38+j*2,n)
   strength=levels.copy()
   forces={k:initial.copy() for k in sites if k<=39}
   for k in forces:emit('297c %s %04x'%(bytes(initial).hex(),0xf102+4*(k-1)))
   for i,v in enumerate(levels):emit('13fc %04x %08x'%(v,0x28000+b+i))
   score=0
   emit('397c 0015 83cc 426c 83ce 426c 83d0 426c 9312 426c ce2c')
   for tick in range(3):
    emit('3e3c 003b 4eb9 00015406 51cf fff8')
    result(-0x7c34,(22+tick)%24);result(-0x7c32,0)
    result(-0x7c38,max(0,day-int(tick==2)))
    result(-0x6cee,3 if day==0 and tick==2 else 0)
    if tick<2:check(65536+base-0xe62,[0]*39)
    for i,k in enumerate(sites):
     if k>39:continue
     for u,cost in enumerate(rates):
      old=forces[k][u]
      if not old or not strength[i]:continue
      forces[k][u]=max(0,old-cost)
      if old>=cost:
       score+=1
       if strength[i]>(5 if day else 30):strength[i]-=1
     check(65536+base-0xefe+4*(k-1),forces[k])
    check(0x28000+b,strength);result(-0x27e,score)
   result(-0x31d4,1)
   destroyed=[k for k in forces if day<7 and alert and src[0x21fde+18*(k-1)] and strength[sites.index(k)]]
   check(65536+base-0xe62,[int(k in destroyed) for k in range(1,40)])
   rows.append([15-day,alert,initial,sites,levels,strength,score,destroyed])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'night042.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
assert actual==expected
with open(out/'night042.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow('day flag233 deployed sites strength after3 counter destroyed'.split())
 w.writerows(rows)
print('NIGHT OK',len(rows),len(expected))
