from codec import *
import json
def parse(d):
 i=0
 def read(n):
  nonlocal i
  b=d[i:i+n];assert len(b)==n,(i,n);i+=n;return b
 def u():return read(1)[0]
 def w():return int.from_bytes(read(2),'big')
 def text():return read(w()).decode('latin1')
 def ref():
  code=u()
  return [code,list(read(3)) if code==254 else text() if code==253 else None]
 def branch():
  flag=u();extra=[]
  if d[i]>100:extra=[text() for _ in range(u()-100)]
  lines=[];raw=[]
  for _ in range(w()):
   t=chr(u())
   parts=[text() for j in range(3 if t=='d' else 1)]
   raw.append([t,parts])
   lines.append(' · '.join(s for s in parts if s))
  menu=u();fc=None
  if d[i]==252:fc=read(2)[1]
  choices=[[text(),ref(),u()] for _ in range(w())]
  time=list(read(2));tag=u();actions=[[u(),ref()] for _ in range(u())]
  return dict(flag=flag,extra=extra,lines=lines,raw=raw,menu=menu,fc=fc,options=[x[0] for x in choices],choices=choices,time=time,tag=tag,actions=actions)
 scenes=[]
 for j in range(w()):
  start=i;name=text()
  try:scenes.append(dict(index=j,offset=start,id=name,branches=[branch() for _ in range(w())],end=ref()))
  except Exception:print(j,start,name,i,d[i-15:i+20]);raise
 assert d[i:] in (b'',b'\0'),(i,len(d))
 return scenes
if __name__=='__main__':
 both={}
 for v,p in [('Amiga',root/'amiga/Desert2/desert.dat'),('DOS',pc/'DESERT.DAT')]:
  s=parse(p.read_bytes())
  both[v]=s
  assert [o['offset'] for o in s]==[int(r[v.lower()+'_offset']) for r in csv.DictReader(open(root/'scenes.tsv'),delimiter='\t')]
  b=[b for o in s for b in o['branches']]
  print(v,len(s),len(b),collections.Counter(t for j in b for t,_ in j['raw']),sum(len(j['choices']) for j in b),sum(len(j['actions']) for j in b),collections.Counter(j['menu'] for j in b),collections.Counter(j['flag'] for j in b).most_common(10))
 (out/'story.json').write_text(json.dumps(both,ensure_ascii=False))
