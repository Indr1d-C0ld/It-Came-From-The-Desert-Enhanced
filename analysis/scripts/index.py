from pathlib import Path
import struct,hashlib,re,csv
root=Path(__file__).resolve().parents[1]
src=root.parent/'pre_assets'
pc,=src.glob('*/desert')
def sha(b):return hashlib.sha256(b).hexdigest()
def table(name,head,rows):
 with (root/(name+'.tsv')).open('w',newline='') as f:
  t=csv.writer(f,delimiter='\t',lineterminator='\n')
  t.writerow(head.split());t.writerows(rows)
table('sources','file bytes sha256',[(p.relative_to(root.parent),p.stat().st_size,sha(p.read_bytes())) for p in sorted(src.rglob('*')) if p.is_file()])
def parse(b):
 n,size=struct.unpack_from('>HI',b)
 i=6;end=0
 for k in range(n):
  j=b.index(0,i)
  name=b[i:j].decode('ascii')
  off,l=struct.unpack_from('>II',b,j+1);i=j+9
  assert off==end,(name,off,end)
  end+=l
  pos=6+size+off
  yield name,pos,b[pos:pos+l]
 assert i==size+6 and i+end==len(b)
rows=[];summ=[];sets={}
for version,files in [('Amiga',sorted((root/'amiga').glob('Desert*/*'))),('DOS',sorted(pc.iterdir()))]:
 for p in files:
  if p.name not in 'ANI INSTS OPEN SCORES UNDER BACKS PEOPLE BACKS1 BIGANT CHICK FIGHT FIRE HOSP WANI OPENIBM2'.split():continue
  entries=list(parse(p.read_bytes()))
  prev=sets.get(p.name)
  if prev:assert [e[0] for e in entries]==[e[0] for e in prev]
  sets[p.name]=entries
  summ.append((version,p.name,len(entries),p.stat().st_size,sum(not e[2] for e in entries),sum(bool(x[2]) and x[2]==y[2] for x,y in zip(entries,prev)) if prev else '-'))
  for k,(name,pos,b) in enumerate(entries):
   rows.append((version,p.name,k,name,pos,len(b),b[:8].hex(),sha(b)))
table('archives','version archive entries bytes empty identical_nonempty_vs_Amiga',summ)
table('resources','version archive index name offset size prefix sha256',rows)
def scenes(path):
 d=path.read_bytes()
 matches=list(re.finditer(rb'\x00([\x02-\x09])(\d+-\d+[A-Z]|\*\d+|6-PZ)\x00',d))
 assert len(matches)==int.from_bytes(d[:2],'big') and matches[0].start()==2
 cuts=[m.start() for m in matches]+[len(d)]
 for m,start,end in zip(matches,cuts,cuts[1:]):
  assert len(m[2])==m[1][0]
  yield m[2].decode(),start,d[start:end]
a=list(scenes(root/'amiga/Desert2/desert.dat'));b=list(scenes(pc/'DESERT.DAT'))
assert [x[0] for x in a]==[x[0] for x in b]
table('scenes','index id amiga_offset dos_offset amiga_bytes dos_bytes identical',[(i,x[0],x[1],y[1],len(x[2]),len(y[2]),int(x[2]==y[2])) for i,(x,y) in enumerate(zip(a,b))])
movies=[]
for v,p,k,name,pos,l,prefix,h in rows:
 if not prefix.startswith('4d6f7645'):continue
 path=next((root/'amiga').glob('Desert*/'+p)) if v=='Amiga' else pc/p
 b=path.read_bytes()[pos:pos+l]
 ver,n,m=struct.unpack_from('>HHH',b,4)
 i=10;names=[]
 for _ in range(n+m):
  length,=struct.unpack_from('>H',b,i);i+=2
  assert i+length<=len(b),(v,p,name,n,m,i,length)
  names.append(b[i:i+length].decode('ascii'));i+=length
 movies.append((v,p,name,ver,n,m,i,'|'.join(names[:n]),'|'.join(names[n:])))
table('movies','version archive entry format count1 count2 next_offset names1 names2',movies)
sms=[]
for path in sorted((root/'amiga').glob('Desert*/*')):
 if path.name not in sets or not (pc/path.name).is_file():continue
 for (name,off,x),(other,_,y) in zip(parse(path.read_bytes()),sets[path.name]):
  if x.startswith(b'SMS'):
   assert name==other
   w,h=struct.unpack_from('>HH',x,8)
   sms.append((path.name,name,len(x),len(y),w,h,x[16],int(x[:26]==y)))
table('sms','archive name amiga_size dos_size width_candidate height_candidate planes_candidate same_header',sms)
