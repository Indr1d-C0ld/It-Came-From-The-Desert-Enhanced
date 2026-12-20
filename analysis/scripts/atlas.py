from codec import *
import numpy as np, base64,json,io,wave
def encode(b):return base64.b64encode(b).decode()
def readframe(f):
 off,w,h,z,planes,mode,pal,px,e=f
 stride=2*((w+15)//16)
 count=sum(p not in [8,12,13] for p in planes)
 delta=stride*h*count-len(px)
 px=px+bytes(delta)
 if mode:raw=np.frombuffer(px,dtype='u1').reshape(count,stride,h)
 else:raw=np.frombuffer(px,dtype='u1').reshape(stride,count,h).transpose(1,0,2)
 img=np.zeros((h,w),dtype='u1');p=0
 for i,j in enumerate(planes):
  if j==13:img|=1<<i
  elif j not in (8,12):
   img|=np.unpackbits(raw[p].T,axis=1)[:,:w]<<i;p+=1
 return dict(w=w,h=h,planes=z,mode=mode,missing=delta,palette=[(v>>4)*17 for v in pal[:96]],data=encode(img.tobytes()),offset=off)
atlas={};audio={};checks=[];seen={}
for v,a,k,b,d in resources():
 if v=='Amiga':
  seen[a,k]=d
  if d[:3]!=b'SMS':continue
  for i,f in enumerate(frames(d)):
   key=a+'/'+k+(' #'+str(i+1) if i else '')
   assert key not in atlas
   atlas[key]=readframe(f)
   ox,oy,_,_,keycolor,mask=struct.unpack_from(">HHBBHI",d,f[0]+12)
   atlas[key].update(ox=ox,oy=oy,key=keycolor,mask=mask)
  assert f[-1]==len(d)
 elif (a,k) in seen:
  x=seen[a,k]
  checks.append((a,k,len(x),len(d),int(x==d),int(x[:26]==d and d[:3]==b'SMS')))
with open(out/'comparison.tsv','w') as f:
 print('archive name amiga_unpacked dos identical header_only'.replace(' ','\t'),file=f)
 for row in checks:print(*row,sep='\t',file=f)
with open(out/'frames.tsv','w') as f:
 print('name offset width height planes mode missing embedded_palette'.replace(' ','\t'),file=f)
 for k,o in atlas.items():print(k,*[o[t] for t in ('offset','w','h','planes','mode','missing')],int(bool(o['palette'])),file=f,sep='\t')
for path in sorted(root.glob('amiga/Desert*/**/*')):
 if not path.is_file():continue
 d=path.read_bytes()
 if d[8:12]!=b'8SVX':continue
 i=12;chunks={}
 while i+8<=len(d):
  tag,n=struct.unpack_from('>4sI',d,i)
  chunks[tag]=d[i+8:i+8+n];i+=8+n+(n%2)
 vh=chunks[b'VHDR'];hz=int.from_bytes(vh[12:14],'big');assert vh[15]==0
 body=chunks[b'BODY'];obj=io.BytesIO()
 with wave.open(obj,'wb') as wav:
  wav.setparams((1,1,hz,0,'NONE','NONE'));wav.writeframes(bytes(x^128 for x in body))
 audio[str(path.relative_to(root/'amiga'))]=dict(hz=hz,bytes=len(body),data=encode(obj.getvalue()))
with open(out/'audio.tsv','w') as f:
 print('name\thz\tbytes',file=f)
 for k,o in audio.items():print(k,o['hz'],o['bytes'],sep='\t',file=f)
print('frames',len(atlas),'short',sum(bool(o['missing']) for o in atlas.values()),'samples',len(audio),'compared',len(checks),'same',sum(r[-2] for r in checks),'header',sum(r[-1] for r in checks))
(out/'atlas.js').write_text('const images='+json.dumps(atlas)+',sounds='+json.dumps(audio)+',movies='+(out/'movies.json').read_text()+';')
