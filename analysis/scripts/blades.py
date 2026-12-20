"""Run dshell's contact and drain routines with synthetic MovE objects."""
from codec import *
import itertools,json,tempfile,subprocess
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
base=0x29a56
dest=0x200000
img[0xac30:0xb30c]=src[0xac30:0xb30c]
img[base-0x6b40:base-0x6960]=src[base-0x6b40:base-0x6960]
# Return the synthetic instance passed as second argument; skip AV services.
def stub(off,code):
 a=base+off-65536;b=bytes.fromhex(code);img[a:a+len(b)]=b
stub(0x822a,'202f 0008 4e75')
for off in [0x8266,0x8272,0x80d4,0x8248,0x838c,0x8386,0x8188]:stub(off,'7000 4e75')
def emit(s):img.extend(bytes.fromhex(s))
def word(off,v):emit('397c %04x %04x'%(v,off))
def store(off,v):emit('297c %08x %04x'%(v,off))
expected=bytearray()
def check(off,v):
 emit('33ec %04x %08x'%(off,dest+len(expected)))
 expected.extend(struct.pack('>h',v))
emit('287c 00039a56')
store(0xfebe,0x20000);store(0xcb14,0x20080)
for j in range(10):
 store(0x30a+j*4,0x3aa56);store(0x34a+j*4,0x3ab56)
names=[]
for k in [0x6ce0,0x6ca0,0x6c60]:
 names.append([src[p-65536:p-65536+18].split(b'\0')[0].decode() for p in struct.unpack_from('>10I',src,base-k)])
movies=json.load(open(out/'movies.json'))
assert movies['Amiga/FIGHT/KFAN']==movies['DOS/FIGHT/KFAN']
assert set(sum(names,[]))<=set(t[0] for t in movies['Amiga/FIGHT/KFAN']['tracks'])
points=list(struct.unpack_from('>10h',src,base-0x69c0))
assert points==list(struct.unpack_from('>10h',src,base-0x6990))
def contact(attack,defense,tick):
 if defense>6:return 0
 if attack==4 and tick==5 and defense not in (1,3):return 3
 if attack==5 and tick==2 and defense!=2:return 1
 return 0
rows=[]
for h,o,th,to in itertools.product(range(10),range(10),[0,1,2,3,4,5,6], [0,1,2,3,4,5,6]):
 for off,v in [(0x3ce,h),(0x3d0,o),(0x102a,th),(0x112a,to),(0x3d8,0),(0x3da,0),(0x3e0,118),(0x3e2,118)]:word(off,v)
 emit('4eb9 0001ae16')
 dh=contact(o,h,to);do=0 if dh else contact(h,o,th)
 for off,v in [(0x3ce,7 if dh else h),(0x3d0,7 if do else o),(0x3d8,dh),(0x3da,do)]:check(off,v)
 if th==points[h] and to==points[o]:rows.append([h,o,th,to,dh,do])
for value,counter,life in itertools.product(range(25),[1,2,4],[0,1,118]):
 for off in [0x3d8,0x3da]:word(off,value)
 for off in [0x3dc,0x3de]:word(off,counter)
 for off in [0x3e0,0x3e2]:word(off,life)
 emit('4eb9 0001b12e')
 for i,mul in enumerate([8,4]):
  reset=value and counter==1
  check(0x3dc+2*i,max(1,(20-value)*mul) if reset else counter-int(value>0))
  check(0x3e0+2*i,max(0,life-int(bool(reset))))
patterns=[]
for i in range(12):
 seq=list(struct.unpack_from('>16H',src,base-0x6b40+32*i))
 seq=seq[:seq.index(255)]
 patterns.append(seq)
 for index,move in enumerate(seq):
  for off,v in [(0x96a2,i//3),(0x3ce,0),(0x3d0,0),(0x3d2,i%3),(0x3d4,index),(0x3d6,1)]:word(off,v)
  emit('4eb9 0001ac30')
  check(0x3d0,move);check(0x3d4,(index+1)%len(seq))
for h in (4,5,6):
 word(0x3ce,h);word(0x3d0,0);word(0x3d6,1)
 emit('4eb9 0001ac30')
 check(0x3d0,h-3)
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'fight.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
if actual!=expected:
 j=next(i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b)
 raise AssertionError((j,j//8,actual[j],expected[j]))
with open(out/'blades.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow('player rival tickPlayer tickRival playerLoss rivalLoss'.split());w.writerows(rows)
(out/'blades.json').write_text(json.dumps(dict(patterns=patterns,names=names,points=points,contacts=[r[4:] for r in rows])))
print('BLADES OK',len(expected)//2,len(rows))
