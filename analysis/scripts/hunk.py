from pathlib import Path
import struct
root=Path(__file__).resolve().parents[1]
d=(root/'amiga/Desert1/dshell').read_bytes()
w=struct.unpack('>%dI'%(len(d)//4),d)
assert w[:5]==(1011,0,3,0,2)
sizes=[4*n for n in w[5:8]]
bases=[0x10000,0x10000+sizes[0],0x10000+sum(sizes[:2])]
i=8
image=bytearray()
for j,kind in enumerate([1001,1002,1003]):
 assert w[i]==kind
 n=w[i+1];i+=2
 buf=bytearray(sizes[j])
 if kind!=1003:
  buf[:4*n]=d[4*i:4*(i+n)];i+=n
 if w[i]==1004:
  i+=1
  while w[i]:
   count,k=w[i:i+2];i+=2
   print(j,k,count)
   for off in w[i:i+count]:
    value,=struct.unpack_from('>I',buf,off)
    struct.pack_into('>I',buf,off,value+bases[k])
   i+=count
  i+=1
 assert w[i]==1010;i+=1
 image+=buf
assert i==len(w)
(root/'dshell.bin').write_bytes(image)
print(sizes,list(map(hex,bases)),image.count(b'\x4e\x55'))
