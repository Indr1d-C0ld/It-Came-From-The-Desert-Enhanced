"""Check every directed pair with dshell's row initializer and travel-time lookup."""
from codec import *
import json,tempfile,subprocess
src=(root/'dshell.bin').read_bytes()
table=0x2228c
size=39*38//2
raw=src[table:table+size]
for name,pos in [('SHELL.EXE',62238),('INIT.EXE',41970)]:
 data=(pc/name).read_bytes()
 assert data[pos:pos+size]==raw
img=bytearray(0x30000)
img[table:table+size]=raw
img[0x3692:0x3706]=src[0x3692:0x3706]
img[0x3796:0x379a]=src[0x3706:0x370a] # LINK A5
img[0x379a:0x37fe]=src[0x379a:0x37fe]
img[0x37fe:0x3802]=bytes.fromhex('4e5d 4e75')
dest=0x200000
def emit(s):img.extend(bytes.fromhex(s))
emit('287c 00039a56')
expected=bytearray()
def result(value):
 emit('33c0 %08x'%(dest+len(expected)))
 expected.extend(struct.pack('>h',value))
emit('4eb9 00013692')
matrix=[[0]*40 for _ in range(40)]
for n,(i,j) in enumerate((i,j) for i in range(1,40) for j in range(i+1,40)):
 matrix[i][j]=matrix[j][i]=5*raw[n]
for i in range(1,40):
 for j in range(1,40):
  emit('397c %04x efe4 397c %04x efec 4eb9 00013796 302c efee'%(i-1,j-1))
  result(matrix[i][j])
for a,b in [(0x169a,0x18ba),(0x70a2,0x715c),(0x21ad6,0x21ae2)]:
 img[a:b]=src[a:b]
story=json.loads((out/'story.json').read_text())
groups=[{a['id']:a['branches'] for a in v} for v in story.values()]
rows=[]
for num,key in enumerate(['6-31A','5-31A','4-31A','2-31A']):
 a,b=[g[key] for g in groups]
 assert [(r['actions'],r['choices']) for r in a]==[(r['actions'],r['choices']) for r in b]
 flags=sorted({flag for r in a for flag,_ in r['actions']})
 for branch,r in enumerate(a):
  p=0x1d000+num*0x500+branch*256
  img[p]=branch
  actions=r['actions']
  struct.pack_into('>BI',img,p+39,len(actions),0x10000+p+44)
  for j,(cond,(target,_)) in enumerate(actions):
   link=0x10000+p+54+10*j if j+1<len(actions) else 0
   struct.pack_into('>BBBBHI',img,p+44+j*10,cond,0,target,0,0,link)
 for mask in range(1<<len(flags)):
  emit('4eb9 000170a2 4eb9 00011742')
  active=[f for j,f in enumerate(flags) if mask>>j&1]
  for f in active:emit('3f3c %04x 4eb9 000170ca 544f'%f)
  for branch in range(len(a)):
   p=0x2d000+num*0x500+branch*256
   emit('2f3c %08x 4eb9 0001176c 584f'%p)
  reserved=[target for r in a for _,(target,_) in r['actions']]
  for branch,r in enumerate(a):
   p=0x2d000+num*0x500+branch*256
   emit('2f3c %08x 4eb9 00011826 584f'%p)
   outcome=next((target for flag,(target,_) in r['actions'] if flag in active),-1 if branch in reserved else branch)
   result(outcome)
   rows.append([key,branch,','.join(map(str,active)),outcome])
emit('7004 7201 243c %08x 263c %08x 4e40 7001 7200 4e40'%(dest,len(expected)))
img[:84]=struct.pack('>16sHHIIIIIHHHHHH',b'\x7fELF\1\2\1',2,4,1,0x40000,52,0,0,52,32,1,0,0,0)+struct.pack('>8I',1,0,0x10000,0x10000,len(img),dest+len(expected),7,0x1000)
with tempfile.TemporaryDirectory() as d:
 f=Path(d)/'journey.elf';f.write_bytes(img);f.chmod(0o700)
 actual=subprocess.check_output(['qemu-m68k','-cpu','m68000',str(f)],cwd=d,timeout=30)
assert actual==expected
with open(out/'elmer.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow('scene branch active result'.split())
 w.writerows(rows)
print('Elmer',len(rows))
(out/'journey.json').write_text(json.dumps(matrix))
sites=[int(i) for i,p in json.loads((out/'places.json').read_text()).items() if p['rect'][2]]
rows=[]
for i in sites:
 for j in sites:
  if i==j:continue
  cost,k=min((matrix[i][k]+matrix[k][j],k) for k in sites if k not in [i,j])
  direct=matrix[i][j]
  rows.append([i,j,direct,k if cost<direct else '',min(cost,direct),max(0,direct-cost)])
with open(out/'journey.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n')
 w.writerow('from to direct via minutes saved'.split())
 w.writerows(rows)
print('JOURNEY OK',39*39,len(rows),sum(bool(r[-1]) for r in rows),max(rows,key=lambda r:r[-1]))
