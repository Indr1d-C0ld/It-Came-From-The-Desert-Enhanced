"""Decode the 39 location records and exercise the hours and reference helpers."""
from codec import *
import subprocess,tempfile,json
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
base=0x39a56
dest=0x180000
expected=bytearray()
def emit(s):img.extend(bytes.fromhex(s))
def long(n):img.extend(struct.pack('>I',n))
def word(offset,n):emit('397c %04x %04x'%(n&65535,offset&65535))
def call(addr):emit('4eb9');long(addr)
def result(v,*fields):
 p=dest+len(expected)
 emit('33c0');long(p)
 expected.extend(struct.pack('>h',v))
 for i,(off,value) in enumerate(fields):
  emit('33ec %04x'%(off&65535));long(p+2*i+2);expected.extend(struct.pack('>h',value))
for a,b in [(0x169a,0x1742),(0x561c,0x56a0)]:
 img[a:b]=src[a:b]
emit('287c');long(base)
table=0x21fce
assert table==base-65536-0x7a88
img[table:table+702]=src[table:table+702]
translate=json.loads((root/'scripts/locations.it.json').read_text())
places={}
for i in range(39):
 p=table+i*18
 ptr,x,y,X,Y,bg,code,lo,hi,flag,last=struct.unpack_from('>I4H6B',src,p)
 off=ptr-65536
 name=src[off:src.index(b'\0',off)].decode('ascii')
 places[i+1]=dict(en=name,it=translate[str(i+1)],bg=bg,rect=[x,y,X,Y],code=code,start=lo,end=hi,flags=[flag,last])
 for h in range(24):
  word(-0x7c34,h);emit('3f3c %04x'%i);call(0x1561c);emit('544f')
  result(int(not (lo<=h<hi if lo<=hi else h>=lo or h<hi)))
with open(out/'places.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow(['place',*places[1]])
 for i,o in places.items():w.writerow([i,*o.values()])
rows=[]
for ver,story in json.load(open(out/'story.json')).items():
 stars=[s['id'][1:] for s in story if s['id'].startswith('*')]
 for s in story:
  for b in s['branches']:
   for kind,refs in [('menu',b['choices']),('event',b['actions'])]:
    for label,(op,params),*_ in refs:
     if op not in (253,254):continue
     if op==254:
      day,loc,tag=params;bank=0;idx=-1
     else:
      day=stars.index(params);loc=int(params)-1;tag=0;bank=1;idx=day
     word(-0x7c38,11);word(-0x74ac,0);word(-0x74aa,-1);word(-0x7c2a,0);word(-0x101c,38)
     emit('2f3c');img.extend(bytes([op,day,loc,tag]));emit('2f0f');call(0x116c0);emit('508f')
     result(-102,(-0x101c,loc),(-0x7c2a,1),(-0x74ac,bank),(-0x74aa,idx),(-0x7c38,11))
     rows.append([ver,s['index'],s['id'],b['flag'],kind,label,hex(op),params,loc+1,places[loc+1]['en'],idx])
emit('7004 7201 243c');long(dest);emit('263c');long(len(expected));emit('4e40 7001 7200 4e40')
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'routes.elf';p.write_bytes(img);p.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(p)],timeout=30)
assert len(actual)==len(expected)
for j in range(0,len(expected),2):assert actual[j:j+2]==expected[j:j+2],(j,actual[j:j+2],expected[j:j+2])
with open(out/'routes.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow('version index scene variant source label opcode bytes place name starIndex'.split());w.writerows(rows)
(out/'places.json').write_text(json.dumps(places,ensure_ascii=False,indent=1))
(out/'places.js').write_text('const placeTable='+json.dumps(places)+';')
print('1561C OK 936 / 116C0 OK',collections.Counter((r[0],r[6]) for r in rows))
