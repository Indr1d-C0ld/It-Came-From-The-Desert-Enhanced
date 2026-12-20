"""Surface maps and damage to an active tank in dshell."""
from codec import *
import json,subprocess,tempfile,itertools
import numpy as np
from PIL import Image
import base64
src=(root/'dshell.bin').read_bytes()
data={k:d for v,f,k,b,d in resources() if f=='WANI' and v=='Amiga'}
assert data['tilemaps']==(pc/'TILEMAPS').read_bytes()
slots=[*range(54),*range(127,142),*range(149,154),*range(159,184)]
maps=np.frombuffer(data['tilemaps'],'>u2').reshape(99,20,20)-1
atlas=json.loads((out/'atlas.js').read_text().split('const images=')[1].split(',sounds=')[0])
pic=atlas['WANI/tiles.pic']
tiles=np.frombuffer(base64.b64decode(pic['data']),'u1').reshape(18,10,35,16).transpose(2,0,1,3).reshape(-1,10,16)
scenes=tiles[maps].transpose(0,2,3,1,4).reshape(99,200,320)
sheet=Image.fromarray(scenes.reshape(11,9,200,320).transpose(0,2,1,3).reshape(2200,2880))
sheet.putpalette(pic['palette']);sheet.resize((864,660)).save(out/'districts.png')
base=0x29a56
world=src[base-0x5de6:base-0x5de6+3600]
assert set(world)=={0,*[i+1 for i in slots]}
img=bytearray(0x50000)
for a,b in [(0x1507c,0x151e6),(0x15eb2,0x15f1e)]:img[a:b]=src[a:b]
img[base-0x5de6:base-0x5de6+3600]=bytes((v-1 if v else 127) for v in world)
img[0x30000:0x30000+720]=data['obs.dat']
dest=0x200000
def emit(s):img.extend(bytes.fromhex(s))
def word(off,v):emit('397c %04x %04x'%(v,off))
def store(off,v):emit('297c %08x %04x'%(v,off))
expected=bytearray()
def check(off,v):
 emit('33ec %04x %08x'%(off,dest+len(expected)))
 expected.extend(struct.pack('>H',v))
emit('287c 00039a56')
store(0xf318,0x40000)
for i,slot in enumerate(slots):
 j=0x31000+i*800
 img[j:j+800]=(maps[i]*2).astype('>u2').tobytes()
 store(0xb08+4*slot,0x10000+j)
for i,slot in enumerate(slots):
 p=world.index(slot+1)
 for x,y in [(0,0),(319,199),(16,10),(15,9),(144,159)]:
  emit('2f3c %04x %04x 4eb9 00025eb2 584f'%(320*(p%60)+x,200*(p//60)+y))
  k=maps[i,x//16,y//10]
  check(0x12ac,k)
  emit('13c0 %08x'%(dest+len(expected)));expected.append(data['obs.dat'][k])
# Align word writes.
emit('13c0 %08x'%(dest+len(expected)));expected.append(expected[-1])
word(0xaea,8);word(0x12a6,1);word(0x11e4,300);word(0x11ec,200)
store(0x11a0,0x40000+720);word(0x10b8,1)
img[0x302d2:0x302d5]=bytes([0,19,28])
for dx,dy,count in itertools.product([-150,-149,-16,-15,0,31,32,159,160],[-75,-74,-10,-9,0,22,23,99,100],[0,23,24]):
 for off in (0x128a,0x1214,0xaee):word(off,0)
 word(0x12a8,1);word(0x121c,count)
 emit('2f3c %04x %04x 4eb9 0002507c 584f'%(300+dx,200+dy))
 hit=-16<dx<32 and -10<dy<23
 dead=hit and count==24
 check(0x128a,-150<dx<160 and -75<dy<100)
 check(0x121c,count+hit);check(0x1214,dead);check(0x12a8,1-dead);check(0xaee,dead)
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x60000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'front.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
if actual!=expected:
 j=next(i for i,(a,b) in enumerate(zip(actual,expected)) if a!=b)
 raise AssertionError((j,actual[j],expected[j]))
(out/'districts.json').write_text(json.dumps(dict(slots=slots,world=list(world),maps=maps.tolist())))
print('FRONT OK 495 terrain probes, 243 tank probes;',world.count(0),'variable sectors')
