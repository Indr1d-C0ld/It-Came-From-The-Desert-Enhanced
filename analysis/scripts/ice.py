"""Run original encounter gate and hot rod swerve comparison on m68000."""
from codec import *
import subprocess,tempfile,json
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
base=0x29a56
dest=0x300000
for lo,hi in [(0x1cbae,0x1cd94),(0x1c838,0x1c9c8),(base-0x354a,base-0x34fc)]:img[lo:hi]=src[lo:hi]
days=src[base-0x351e:base-0x3518]
pcdata=(pc/'CHICKEN.EXE').read_bytes()
assert pcdata.find(days)==27648
zones={}
for day,p in zip(days,struct.unpack_from('>6I',src,base-0x3518)):
 zones[day]=list(src[p-0x10000:].split(b'\0')[0])
packed=b''.join(bytes(v)+b'\0' for v in zones.values())
assert len(packed)==26
for file,offset in [('SHELL.EXE',63895),('INIT.EXE',42844)]:
 data=(pc/file).read_bytes()
 assert data[offset:offset+26]==packed and days in data
assert len(zones)==6 and all(1<=n<=39 for a in zones.values() for n in a)
# External effects, full game loop, drawing and math services outside the two functions.
for off in [0x805c,0x8056,0x8110,0x807a,0x82cc,0x82d8,0x8188,0x823c,0x8152]:
 at=base+off-65536;img[at:at+4]=bytes.fromhex('7000 4e75')
for at in [0x1ba3e,0x1c174]:img[at:at+2]=bytes.fromhex('4e75')
def emit(s):img.extend(bytes.fromhex(s))
def word(off,n):emit('397c %04x %04x'%(n,off))
def store(off,n):emit('297c %08x %04x'%(n,off))
expected=bytearray()
def result(v,off=None):
 emit(('33c0' if off==None else '33ec %04x'%off)+' %08x'%(dest+len(expected)))
 expected.extend(struct.pack('>h',v))
def travel(i,j,v):
 emit('42a7 2f3c %04x %04x 4eb9 0002cc2e 508f'%(i,j))
 result(int(v))
emit('287c 00039a56')
word(0x227e,1)
rows=[]
for day in range(1,16):
 word(0x83c8,day-1);zone=zones.get(day,[])
 count=0
 for i in range(1,40):
  for j in range(1,40):
   emit('4eb9 0002cbc8')
   hit=(i in zone)!=(j in zone)
   travel(i,j,hit);travel(j,i,False)
   count+=hit
 rows.append([day,','.join(map(str,zone)),count])
emit('4eb9 0002cbc8')
word(0x2288,1);store(0x2654,0x30000)
bounds=[]
for n,(day,zone) in enumerate(zones.items()):
 word(0x83c8,day-1);travel(1,zone[0],True)
 low,high=120+10*n,260-10*n
 result(low,0x26aa);result(high,0x26ac)
 bounds.append([low,high])
 for x in range(364):
  word(0x227e,0);word(0x227c,2);word(0x269c,0);store(0x2642,x)
  emit('4eb9 0002c838')
  result(int(low<x<high),0x227e)
 word(0x227e,1)
# Crash path: use actual dispatcher, flag setter, special list lookup and strcmp.
for lo,hi in [(0x2c92,0x2cc8),(0x70ca,0x715c),(0x7338,0x737e),(0x208e8,0x2091a)]:
 img[lo:hi]=src[lo:hi]
for offset in (0x7fbc,0x7f80,0x7d46):
 a=base-offset;img[a:a+6]=src[a:a+6]
stars=[s['id'][1:] for s in json.load(open(out/'story.json'))['Amiga'] if s['id'].startswith('*')]
head=0x20000
for j,name in enumerate(stars):
 node=head+j*24
 struct.pack_into('>III',img,node-65536,node+12,0,node+24 if j+1<len(stars) else 0)
 tag=name.encode()+b'\0'
 assert len(tag)<=12
 img[node-65536+12:node-65536+12+len(tag)]=tag
emit('4eb9 0002cbc8')
store(0xef90,head);word(0x83c8,5);word(0x227e,0);word(0x2278,0)
travel(1,6,True)
for off,v in [(0x8b56,stars.index('30')),(0x83d6,1),(0x8b54,1),(0xefe4,29),(0xefec,29)]:result(v,off)
for v in [1,0]:
 emit('3f3c 00f6 4eb9 0001711c 544f')
 result(v)
assert len(img)<dest-65536
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'ice.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
assert actual==expected
with open(out/'ice.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow(['day','zone','triggers']);w.writerows(rows)
(out/'ice.json').write_text(json.dumps(dict(zones=zones,bounds=bounds)))
print('ICE OK',len(expected)//2,sum(r[2] for r in rows))
