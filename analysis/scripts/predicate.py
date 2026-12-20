"""Use original A4 jump vector, state flags and hospital conditional chain."""
from codec import *
import subprocess,tempfile,itertools,json
src=(root/'dshell.bin').read_bytes()
img=bytearray(0x30000)
for a,b in [(0x169a,0x18ba),(0x70a2,0x715c),(0x21adc,0x21ae2)]:img[a:b]=src[a:b]
assert src[0x21adc:0x21ae2]==bytes.fromhex('4ef90001711c')
dest=0x200000
def emit(s):img.extend(bytes.fromhex(s))
emit('287c 00039a56')
expected=bytearray()
def result(value):
 emit('33c0 %08x'%(dest+len(expected)))
 expected.extend(struct.pack('>h',value))
def check(off,value):
 emit('33ec %04x %08x'%(off&65535,dest+len(expected)))
 expected.extend(struct.pack('>h',value))
def call(addr,k):emit('3f3c %04x 4eb9 %08x 544f'%(k,addr))
def consumed(i):return i>=244 or 195<=i<=197
for k in range(256):
 emit('4eb9 000170a2 397c 0000 8432')
 call(0x1711c,k);result(0)
 call(0x170ca,k)
 check(-0x7bce,int(k==51))
 if 240<=k<=243:call(0x1711c,k-5);result(1)
 for v in [1,int(not consumed(k))]:
  emit('3f3c %04x 4eac 8086 544f'%k);result(v)
 call(0x17108,k);call(0x1711c,k);result(0)
story=json.load(open(out/'story.json'))
def chain(v):return [(k,p[0]) for k,p in next(x for x in story[v] if x['id']=='*30')['branches'][0]['actions']]
actions=chain('Amiga')
assert actions==chain('DOS') and len(actions)==14
p=0x30000
img[p-0x10000+39:p-0x10000+44]=struct.pack('>BI',14,p+44)
for j,(cond,target) in enumerate(actions):
 struct.pack_into('>BBBBHI',img,p-0x10000+44+10*j,cond,0,target,0,0,p+54+j*10 if j<13 else 0)
emit('4eb9 00011742 2f3c 00030000 4eb9 0001176c 584f')
rows=[]
keys=[a for a,_ in actions]
for n in range(4):
 for group in itertools.combinations(keys,n):
  emit('4eb9 000170a2')
  flags=set(group);seq=[]
  for k in group:call(0x170ca,k)
  for t in range(4):
   emit('2f3c 00030000 4eb9 00011826 584f')
   k,v=next(((k,v) for k,v in actions if k in flags),(0,0))
   if consumed(k):flags.remove(k)
   result(v);seq.append(v)
  rows.append([','.join(map(str,group)),*seq])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'flags.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
assert actual==expected
with open(out/'predicate.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow('active first second third fourth'.split());w.writerows(rows)
(out/'admissions.json').write_text(json.dumps([dict(flag=k,branch=v,consume=consumed(k)) for k,v in actions]))
print('PREDICATE OK',len(expected)//2,len(rows))
