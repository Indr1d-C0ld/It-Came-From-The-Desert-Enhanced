from codec import *
import json,base64
atlas=json.loads((out/'atlas.js').read_text().split('const images=')[1].split(',sounds=')[0])
sheet=atlas['HOSP/tiles.dat']
raw=base64.b64decode(sheet['data'])
maps=[]
for fl in [1,2]:
 name=str(fl)+'flr.til'
 amiga,dos=[d for v,f,n,b,d in resources() if f=='HOSP' and n.lower()==name]
 assert amiga==dos
 _,h,w,r=struct.unpack_from('>4H',amiga)
 assert (_,h,w,r)==(3,40,18-fl,12)
 ids=struct.unpack_from('>'+str(w*r)+'H',amiga,8)
 pixels=bytearray()
 for y in range(r*h):
  for x in range(w):
   k=ids[x*r+y//h]-1
   offset=(k%5*h+y%h)*864+k//5*48
   pixels.extend(raw[offset:offset+48] if k>=0 else bytes(48))
 print(name,collections.Counter(pixels).most_common(10))
 maps.append(dict(w=w*48,h=r*h,ids=ids,data=base64.b64encode(pixels).decode()))
(out/'hospital.json').write_text(json.dumps(maps))
