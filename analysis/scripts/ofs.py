from pathlib import Path
import struct,zipfile
root=Path(__file__).resolve().parents[1]
def block(i):
 assert 0<i<1760 and i not in seen,i
 seen.add(i)
 b=data[i*512:][:512]
 w=struct.unpack('>128I',b)
 assert sum(w)%2**32==0,i
 return b,w
def directory(i,out):
 b,w=block(i)
 name=b[433:433+b[432]].decode('latin1')
 assert name not in ('','.','..') and '/' not in name
 out=out/name
 if w[-1] in (1,2):
  out.mkdir(exist_ok=True,parents=True)
  for n in w[6:78]:
   while n:n=directory(n,out)
 else:
  assert w[-1]==0xfffffffd
  n=w[4]; buf=bytearray(); seq=1
  while n:
   c,v=block(n)
   assert v[:3]==(8,i,seq) and v[3]<=488
   buf+=c[24:24+v[3]]; n=v[4];seq+=1
  assert len(buf)==w[81]
  out.write_bytes(buf)
  print(out.relative_to(root),len(buf),buf[:8].hex(),sep='\t')
 return w[-4]
for z in sorted((root.parent/'pre_assets').glob('*/Amiga/*.zip')):
 with zipfile.ZipFile(z) as f:
  item,=f.namelist()
  data=f.read(item)
 assert len(data)==901120 and data[:4]==b'DOS\0'
 seen=set()
 directory(880,root/'amiga')
