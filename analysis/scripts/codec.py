from pathlib import Path
import struct,csv,collections
root=Path(__file__).resolve().parents[1]
out=root/'research'
pc,=(root.parent/'pre_assets').glob('*/desert')
def unpack(b):
 if b[:2]!=b'LZ':return b
 n=int.from_bytes(b[3:7],'big')
 bits=acc=0; size=9; buf=bytearray();prev=None
 literals=[bytes([i]) for i in range(256)]
 table=literals.copy()
 for byte in b[7:]:
  acc=acc*256+byte;bits+=8
  if bits<size:continue
  bits-=size;code=acc>>bits;acc&=(1<<bits)-1
  if code==(1<<size)-1:break
  if code==(1<<size)-2:
   table=literals.copy();size=min(size+1,12);prev=None;continue
  assert code<=len(table),(len(buf),code,len(table))
  cur=table[code] if code<len(table) else prev+prev[:1]
  if prev:table.append(prev+cur[:1])
  buf.extend(cur);prev=cur
 buf.append(b[2])
 assert len(buf)==n,(len(buf),n)
 return bytes(buf)
def resources():
 files={}
 for row in csv.DictReader(open(root/'resources.tsv'),delimiter='\t'):
  v,a,k=[row[t] for t in ('version','archive','name')]
  if (v,a) not in files:files[v,a]=(pc/a if v=='DOS' else next(root.glob('amiga/Desert*/'+a))).read_bytes()
  p=int(row['offset']);b=files[v,a][p:p+int(row['size'])]
  yield v,a,k,b,unpack(b)
if __name__=='__main__':
 c=collections.Counter()
 for v,a,k,b,d in resources():
  if b[:2]==b'LZ':c[d[:4]]+=1
  if k in ('Bird1.win','!B01','!B14','main.pal','SkyB.win','Mine.Spic'):print(v,a,k,len(d),d[:60].hex())
 print(c.most_common(10))
def frames(d):
 off=0
 while d[off:off+3]==b'SMS':
  n,w,h,ox,oy,depth,flags,key,mask,pal,mode=struct.unpack_from('>IHHHHBBHIBB',d,off+4)
  start=off+26+128*bool(pal)
  end=start+n
  assert end<=len(d)
  planes=[mask>>(4*i)&15 for i in range(depth)]
  count=sum(p not in [8,12,13] for p in planes)
  stride=2*((w+15)//16)
  data=d[start:end]
  pixels=bytearray()
  i=0
  while i<n and len(pixels)<stride*h*count:
   x=data[i];i+=1
   if x==174:
    pixels+=data[i:i+1]*(data[i+1]+1);i+=2
   else:pixels.append(x)
  yield off,w,h,depth,planes,mode,d[off+26:start],pixels[:stride*h*count],end
  off=end
