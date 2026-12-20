"""Execute the Amiga world initialiser including the actual random service."""
from codec import *
import json,tempfile,subprocess,base64
from PIL import Image
import numpy as np
src=(root/'dshell.bin').read_bytes()
base=0x29a56
offset=base-0x5de6
world=src[offset:offset+3600]
words=struct.unpack_from('>57H',src,base-0x33fa)
assert src[base-0x33fc:base-0x33fa]==bytes(2)
exe=(pc/'WGAME.EXE').read_bytes()
pos=exe.find(world[:60])
assert pos==64901
dos=exe[pos:pos+3600]
diff=[[i%60,i//60,a,b] for i,(a,b) in enumerate(zip(world,dos)) if a!=b]
assert len(diff)==13
with open(out/'terrain.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow(['x','y','Amiga','DOS']);w.writerows(diff)
def oracle(seed):
 img=bytearray(src)
 entry=0x10000+len(img)
 def emit(s):img.extend(bytes.fromhex(s))
 emit('287c 00039a56')
 if seed:
  emit('2e3c %08x 4eb9 0002ec16 5387 66f6'%seed)
 emit('4eb9 00020dfa')
 for start,size in [(offset,3600),(base-0x33fc,116)]:
  emit('7004 7201 243c %08x 263c %08x 4e40'%(start+65536,size))
 emit('7001 7200 4e40')
 img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,entry,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),len(img),7,0x1000)
 with tempfile.TemporaryDirectory() as d:
  f=Path(d)/'terrain.elf';f.write_bytes(img);f.chmod(0o700)
  return subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=10)
def generate(seed):
 a=list(words);i=0
 def draw():
  nonlocal i
  i=(i-1)%57;j=(i+7)%57
  a[j]=(a[j]+a[i])&65535
  return a[j]%4
 for _ in range(seed):draw()
 return bytes(x-1 if x else 127+draw() for x in world)+struct.pack('>58H',i*2,*a)
samples={}
for seed in (0,1,56,57,195707,999999):
 raw=oracle(seed)
 assert raw==generate(seed)
 samples[seed]=base64.b64encode(raw[:3600]).decode()
(out/'terrain.json').write_text(json.dumps(dict(words=words,samples=samples,diff=diff)))
print('TERRAIN OK',len(samples)*3600,'sectors,',len(samples)*58,'state words',diff)
districts=json.loads((out/'districts.json').read_text())
pic=json.loads((out/'atlas.js').read_text().split('const images=')[1].split(',sounds=')[0])['WANI/tiles.pic']
tiles=np.frombuffer(base64.b64decode(pic['data']),'u1').reshape(18,10,35,16).transpose(2,0,1,3).reshape(-1,10,16)
scenes=tiles[np.array(districts['maps'])].transpose(0,2,3,1,4).reshape(99,200,320)
idx=np.array([districts['slots'].index(v) for v in base64.b64decode(samples[195707])]).reshape(60,60)
def mosaic(name,grid,h,w):
 small=np.stack([np.array(Image.fromarray(scene).resize((w,h),Image.Resampling.NEAREST)) for scene in scenes])
 y,x=grid.shape
 im=Image.fromarray(small[grid].transpose(0,2,1,3).reshape(y*h,x*w))
 im.putpalette(pic['palette']);im.save(out/name)
mosaic('valley.png',idx,10,16)
mosaic('town.png',idx[20:40,20:40],30,48)
