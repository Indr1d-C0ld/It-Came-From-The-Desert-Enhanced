// The reel number selects a reproducible point in the Amiga sequence.
function valley(seed){
 const a=Uint16Array.from(words)
 let i=0
 function draw(){
  i=(i+56)%57
  const j=(i+7)%57
  a[j]+=a[i]
  return a[j]%4
 }
 for(let n=0;n<seed;n++)draw()
 return world.map(id=>id?id-1:127+draw())
}
const base=33*60+31,dirs=[-60,1,60,-1]
function next(p,d){
 if(!dirs.includes(d)||d===1&&p%60===59||d===-1&&p%60===0)return -1
 const q=p+d
 return q<0||q>=3600?-1:q
}
function cost(s,p){return s.land[p]===130?3:1}
function distance(p,q){return Math.abs(p%60-q%60)+Math.abs(Math.floor(p/60)-Math.floor(q/60))}
// Bounded integer edge costs, with a bucket per distance.
function routes(s,start){
 const dist=new Uint16Array(3600).fill(65535),queue=[[start]]
 dist[start]=0
 for(let k=0;k<queue.length;k++)for(const p of queue[k]||[]){
  if(dist[p]!==k)continue
  for(const d of dirs){
   const q=next(p,d)
   if(q<0)continue
   const v=k+cost(s,q)
   if(v<dist[q]){
    dist[q]=v
    ;(queue[v]??=[]).push(q)
   }
  }
 }
 return dist
}
function sortie(seed,chapter=0,free=false){
 const s={seed,land:valley(seed),p:base,trail:[base],free,scan:false,done:0}
 const choices=s.land.map((_,i)=>i).filter(i=>world[i]===0&&distance(base,i)===6+chapter)
 s.target=choices[(seed*31+chapter*17)%choices.length]
 const outward=routes(s,base)[s.target]
 s.fuel=s.capacity=outward*2+cost(s,base)-cost(s,s.target)+2
 return s
}
function fly(s,d){
 const p=next(s.p,d)
 if(s.done||p<0||!s.free&&cost(s,p)>s.fuel)return false
 if(!s.free)s.fuel-=cost(s,p)
 s.p=p;s.trail.push(p)
 if(p===s.target)s.scan=true
 if(!s.free){
  if(p===base&&s.scan)s.done=90
  else if(!dirs.some(v=>next(p,v)>=0&&cost(s,p+v)<=s.fuel))s.done=91
 }
 return true
}
