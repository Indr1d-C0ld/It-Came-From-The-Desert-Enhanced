from codec import *
import json
def movie(d):
 pos=4
 def words(n):
  nonlocal pos
  values=struct.unpack_from('>'+str(n)+'H',d,pos);pos+=2*n
  return values
 fmt,n,m=words(3); names=[]
 for i in range(n+m):
  l,=words(1);names.append(d[pos:pos+l].decode('ascii'));pos+=l
 types=words(n)
 seq=[]
 for name in names[n:]:
  head=words(8)
  ops=[]
  for j in range(head[1]):
   rec=words(8)
   assert rec[0]==65535 or rec[0]<len(names),rec
   ops.append(rec)
  seq.append((name,head,ops))
 entry,=words(1)
 assert pos==len(d) and n<=entry<n+m,(pos,len(d),entry,n,m)
 return dict(format=fmt,assets=names[:n],types=types,entry=entry,tracks=seq)
if __name__=='__main__':
 catalog={}
 with open(out/'movements.tsv','w') as f:
  print('version archive key track index target raw_words'.replace(' ','\t'),file=f)
  for v,a,k,b,d in resources():
   if not d.startswith(b'MovE'):continue
   try:o=movie(d)
   except Exception as e: print('ERR',v,a,k,e);continue
   catalog['/'.join((v,a,k))]=o
   names=o['assets']+[s[0] for s in o['tracks']]
   for name,h,ops in o['tracks']:
    for i,rec in enumerate(ops):
     print(v,a,k,name,i,names[rec[0]] if rec[0]!=65535 else '-',','.join(map(str,rec)),file=f,sep='\t')
 with open(out/'movies.json','w') as f:json.dump(catalog,f)
 print(len(catalog))
