"""Static BACKS composition using MovE Bak/Back and For commands."""
from codec import *
import base64,json
p=out/'atlas.js'
doc=p.read_text()
a=json.loads(doc.split('const images=')[1].split(',sounds=')[0])
a={k:v for k,v in a.items() if not k.startswith('SCENE/')}
keys={k.lower():k for k in a}
movies=json.load(open(out/'movies.json'))
rows=[]
for k,m in movies.items():
 if not k.startswith('Amiga/BACKS'):continue
 folder=k.split('/')[1]
 layers=[]
 for name,h,ops in m['tracks']:
  if name not in ('Bak','Back','For'):continue
  for i,op,x,xf,y,yf,z,_ in ops:
   if op&255!=1 or i>=len(m['assets']):continue
   path=keys.get((folder+'/'+m['assets'][i]).lower())
   if not path:continue
   s=a[path]
   layers.append((name=='For',z-65536 if z>=32768 else z,path,(x if x<32768 else x-65536)-s['ox'],(y if y<32768 else y-65536)-s['oy']))
 layers.sort(key=lambda t:t[:2])
 if not layers or layers[0][0]:continue
 first=a[layers[0][2]]
 if first['w']!=320 or first['h']!=200:continue
 dst=bytearray(base64.b64decode(first['data']))
 key='SCENE/'+k.split('/')[-1]
 for fg,z,path,x,y in layers[1:]:
  s=a[path];count=0
  for i,c in enumerate(base64.b64decode(s['data'])):
   u=x+i%s['w'];v=y+i//s['w']
   if 0<=u<320 and 0<=v<200 and c!=s['key']:
    dst[v*320+u]=c;count+=1
  rows.append([key,layers[0][2],path,x,y,z,count])
 a[key]={**first,'data':base64.b64encode(dst).decode(),'source':k}
p.write_text('const images='+json.dumps(a)+',sounds='+doc.split(',sounds=',1)[1])
with open(out/'layers.tsv','w') as f:
 w=csv.writer(f,delimiter='\t',lineterminator='\n');w.writerow(['scene','base','foreground','x','y','z','opaque']);w.writerows(rows)
print('SCENE',sum(k.startswith('SCENE/') for k in a),len(rows))
