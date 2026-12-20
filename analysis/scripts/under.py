"""UNDER data and independent collision probes against two original 68000 routines."""
from codec import *
import numpy as np,json,base64,tempfile,subprocess
from scipy import ndimage as ndi
src=(root/'dshell.bin').read_bytes()
base=0x39a56
def mem(offset,size):return src[base-65536+offset:base-65536+offset+size]
masks=struct.unpack('>II',mem(-0x6528,8))
coords=np.array(struct.unpack('>24H',mem(-0x6908,48))).reshape(4,6).T.tolist()
assert (pc/'UNDER.EXE').read_bytes().find(struct.pack('<24H',*struct.unpack('>24H',mem(-0x6908,48))))==37956
atlas=json.loads((out/'atlas.js').read_text().split('const images=')[1].split(',sounds=')[0])
pic=atlas['UNDER/tilz.pic']
px=np.frombuffer(base64.b64decode(pic['data']),'u1').reshape(216,608)
tiles=np.concatenate([np.zeros((1,27,32),dtype='u1'),px.reshape(8,27,19,32).transpose(2,0,1,3).reshape(-1,27,32)])
maps=[]
for version,folder,name,b,d in resources():
 if version!='Amiga' or folder!='UNDER' or not name.endswith('.til'):continue
 assert struct.unpack_from('>4H',d)==(2,27,50,37)
 ids=np.frombuffer(d,dtype='>u2',offset=8).reshape(50,37).T
 dos=np.frombuffer((pc/name.upper()).read_bytes(),dtype='>u2',offset=8).reshape(50,37).T
 diff=[[int(x),int(y),int(ids[y,x]),int(dos[y,x])] for y,x in zip(*np.where(ids!=dos))]
 grid=tiles[ids].transpose(0,2,1,3).reshape(999,1600)
 a,b,c,e=coords[len(maps)]
 assert ids[b//27,a//32]>=150
 walk=((masks[1]>>grid.astype('int64'))&1)==0
 data=dict(name=name,start=[a,b],goal=[c,e],diff=diff,ids=base64.b64encode(ids.astype('u1').tobytes()).decode())
 maps.append(data)
 # A 4x3 sampling lattice with a three-pixel clearance for the adaptation.
 floor=ndi.minimum_filter(walk,size=7,mode='constant',cval=0)[1::3,2::4]
 labels,_=ndi.label(floor)
 region=labels[b//3,a//4]
 assert region
 nav=labels==region
 ys,xs=np.where(nav)
 points=[]
 for x,y in [(a,b),(c,e)]:
  j=np.argmin((ys*3+1-y)**2+(xs*4+2-x)**2)
  points.append(int(ys[j]*400+xs[j]))
 data.update(nav=base64.b64encode(np.packbits(nav)).decode(),points=points)
 print(name,diff,nav.sum(),[(j%400*4+2,j//400*3+1) for j in points])
assert sum(len(o['diff']) for o in maps)==1
(out/'under.json').write_text(json.dumps(dict(maps=maps,masks=masks)))
# Synthetic Amiga bitmap, 39-row padded index and offset lookup. Tile zero is a blank.
img=bytearray(0x30000)
img[0xdd20:0xdec4]=src[0xdd20:0xdec4]
def emit(s):img.extend(bytes.fromhex(s))
def long(v):img.extend(struct.pack('>I',v))
def store(off,val):struct.pack_into('>I',img,base-65536+off,val)
def word(off,val):struct.pack_into('>H',img,base-65536+off,val)
def put(addr,data):img[addr-65536:addr-65536+len(data)]=data
emit('287c');long(base)
word(-0xd0c,76);store(-0xcec,0x31000)
for plane in range(5):
 address=0x120000+plane*0x5000
 store(-0xd00+plane*4,address)
 # Planes are placed after the test program.
for idx in range(153):
 off=216*76 if idx==0 else ((idx-1)%8)*27*76+(idx-1)//8*4
 word(0x31000-base+idx*2,off)
for m,mask in enumerate(masks):store(-0x6528+4*m,mask)
dest=0x200000
expected=bytearray()
reports=[]
for k,mp in enumerate(maps):
 ids=np.frombuffer(base64.b64decode(mp['ids']),'u1').reshape(37,50)
 ptr=0x28000+4096*k
 put(ptr,(np.pad(ids.T.astype('>u2'),1)*2).astype('>u2').tobytes())
 emit('297c');long(ptr);emit('f2f8')
 for m,mask in enumerate(masks):
  start=len(expected)
  for y,x in np.ndindex(ids.shape):
   u=(x*13+y*7+k)%32;v=(x*11+y*5+k)%27
   emit('2f3c %04x %04x 4eb9'%(x*32+u,y*27+v));long(0x1dd20+m*210);emit('584f 13c0');long(dest+len(expected))
   expected.append((mask>>int(tiles[ids[y,x],v,u]))&1)
  reports.append((mp['name'],hex(0x1dd20+m*210),hex(mask),start))
emit('7004 7201 243c');long(dest);emit('263c');long(len(expected));emit('4e40 7001 7200 4e40')
assert len(img)<0x110000
img.extend(bytes(0x130000-len(img)))
for plane in range(5):put(0x120000+plane*0x5000,np.packbits((px>>plane)&1).tobytes())
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'under.elf';p.write_bytes(img);p.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(p)],timeout=30)
assert len(actual)==len(expected)
with open(out/'under.tsv','w') as f:
 print('maze\troutine\tmask\tsamples\tblocked\tmatches',file=f)
 for name,addr,mask,i in reports:
  part=actual[i:i+1850];matches=sum(a==b for a,b in zip(part,expected[i:i+1850]))
  print(name,addr,mask,len(part),sum(part),matches,sep='\t',file=f)
assert actual==expected
print('UNDER OK',len(actual))
