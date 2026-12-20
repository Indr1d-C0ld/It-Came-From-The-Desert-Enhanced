"""Run dshell's hour selector on synthetic linked lists from DESERT.DAT."""
from codec import *
import json,subprocess,tempfile
base=0x10000
entry=0x40000
dest=0x200000
img=bytearray(entry-base)
src=(root/'dshell.bin').read_bytes()
img[0x18ba:0x1954]=src[0x18ba:0x1954]
def addr():return base+len(img)
def emit(hexstring):img.extend(bytes.fromhex(hexstring))
def long(n):img.extend(struct.pack('>I',n))
def select(branches,h):
 for b in branches:
  a,z=b['time']
  if a<=h<z:return b['flag']
 return -100
data=json.load(open(out/'story.json'))
assert [(o['id'],[(x['flag'],x['time']) for x in o['branches']]) for o in data['DOS']]==[(o['id'],[(x['flag'],x['time']) for x in o['branches']]) for o in data['Amiga']]
items=data['Amiga']
node=0x100000
nodes=bytearray()
expected=[]
emit('287c 00039a56')
for o in items:
 bs=o['branches']
 head=node+len(nodes) if bs else 0
 for i,b in enumerate(bs):
  buf=bytearray(38)
  buf[0]=b['flag']
  if i+1<len(bs):struct.pack_into('>I',buf,14,node+len(nodes)+38)
  buf[36:]=bytes(b['time'])
  nodes.extend(buf)
 for h in range(24):
  emit('397c %04x 83cc 2f3c'%h);long(head)
  emit('4eb9 000118dc 584f 33c0');long(dest+2*len(expected))
  expected.append(select(bs,h))
emit('7004 7201 243c');long(dest);emit('263c');long(2*len(expected));emit('4e40 7001 7200 4e40')
assert addr()<node
img.extend(bytes(node-addr())+nodes)
assert addr()<dest
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,entry,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,base,base,len(img),dest+2*len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'hours.elf';p.write_bytes(img);p.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(p)],timeout=30)
actual=list(struct.unpack('>%dh'%len(expected),actual))
assert actual==expected
with (out/'hours.tsv').open('w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow(['index','id',*range(24)])
 for i,o in enumerate(items):w.writerow([i,o['id'],*actual[24*i:24*i+24]])
print('68000',len(actual),'matches, active',sum(x>=0 for x in actual),'overlaps',sum(sum(a<=h<z for a,z in (b['time'] for b in o['branches']))>1 for o in items for h in range(24)))
