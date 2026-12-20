const W=400,H=333,N=W*H
const X=i=>i%W*4+2,Y=i=>Math.floor(i/W)*3+1
const distance=(a,b)=>Math.hypot(X(a)-X(b),Y(a)-Y(b))
const dirs=[-W,1,W,-1]
const bytes=s=>Uint8Array.from(atob(s),x=>x.charCodeAt(0))
for(const m of caves){
 const b=bytes(m.nav)
 m.open=Uint8Array.from({length:N},(_,i)=>b[i>>3]>>(7-i%8)&1)
 m.tiles=bytes(m.ids)
}
function flood(map,dest,limit=Infinity){
 const dist=new Int32Array(N).fill(-1),q=new Int32Array(N)
 q[0]=dest;dist[dest]=0
 for(let r=0,w=1;r<w;r++){
  const i=q[r]
  if(dist[i]>=limit)break
  for(const d of dirs){
   const j=i+d
   if(map.open[j]&&dist[j]<0&&Math.abs(i%W-j%W)<=1){q[w++]=j;dist[j]=dist[i]+1}
  }
 }
 return dist
}
function path(map,start,dest){
 if(!map.open[start]||!map.open[dest])return []
 const field=flood(map,dest),route=[]
 let i=start,dir=0
 while(field[i]>0){
  if(!dir||field[i+dir]!==field[i]-1)dir=dirs.find(d=>field[i+d]===field[i]-1&&Math.abs((i+d)%W-i%W)<=1)
  i+=dir;route.push(i)
 }
 return route
}
function routeFor(seed){return [seed%4,4+Math.floor(seed/4)%2]}
function random(s,n){s.rng=(Math.imul(s.rng,1664525)+1013904223)>>>0;return Math.floor(n*s.rng/4294967296)}
function enter(s,floor){
 s.floor=floor;s.index=(s.plan?.route||routeFor(s.seed))[floor];const m=caves[s.index]
 s.pos=m.points[0];s.dir=2;s.route=[];s.trail=[s.pos];s.frames=0;s.moving=0
 s.fire=0;s.cool=0;s.inv=0;s.ants=[];s.pickups=[];s.armed=false;s.clock=0;s.kills=s.kills||0
 const track=path(m,s.pos,m.points[1])
 const population=s.plan?.counts[floor]??(5+floor*3)
 for(let i=1;i<=population;i++){
  const u=Math.floor((i-.33+random(s,25)/100)*track.length/(population+1))
  s.ants.push({pos:track[u],dir:3,awake:false})
 }
 for(const i of [0.34,0.72])s.pickups.push(track[Math.floor(i*track.length)])
 if(typeof swarmData!=='undefined')prepareEcho(s,m)
 s.message='begin'
}
function start(seed,bonus=0,support=seed%4,cans=0,plan=null){
 const s={seed,bonus,support,rng:seed+51,hp:4+bonus,fuel:10+bonus*2,done:0}
 if(typeof meteredFuel!=='undefined'){s.fuel=8+bonus*2+cans;s.short=false}
 if(plan)s.plan=plan
 enter(s,0);return s
}
function goal(s){return s.side?s.signal:caves[s.index].points[s.armed?0:1]}
function near(s){return distance(s.pos,goal(s))<=19}
function follow(s,dest=goal(s)){
 s.route=path(caves[s.index],s.pos,dest)
 s.message=s.route.length?'walk':'stop'
}
function heading(a,b){return dirs.indexOf(b-a)}
function ignite(s){
 if(s.done||s.cool)return
 if(!s.fuel){s.message='empty';return}
 const short=s.short||s.fuel===0.5
 s.cool=short?6:9;s.fire=short?4:7;s.fuel-=short?0.5:1;s.lastShort=short
 const field=flood(caves[s.index],s.pos)
 const hits=s.ants.filter(a=>field[a.pos]>=0&&field[a.pos]<=(short?10:19))
 if(hits.length){
  const first=hits.sort((a,b)=>field[a.pos]-field[b.pos])[0]
  s.dir=heading(s.pos,path(caves[s.index],s.pos,first.pos)[0]??s.pos+dirs[s.dir])
  s.hit=first.pos
  s.ants=s.ants.filter(a=>!hits.includes(a));s.kills+=hits.length;s.message='clear'
 }else{s.message='miss';s.hit=null}
}
function interact(s){
 if(!near(s)||s.done)return
 if(s.side){rescue(s);return}
 if(!s.floor){enter(s,1);return}
 if(!s.armed){
  s.armed=true;s.clock=2400+s.bonus*150;s.route=[];s.message='escape'
  const way=path(caves[s.index],s.pos,goal(s))
  for(let i=1;i<=4;i+=s.flags&2?2:1)s.ants.push({pos:way[Math.floor(i*way.length/5)],dir:0,awake:false})
 }else{s.done=1;s.route=[]}
}
function step(s,manual=-1){
 if(s.done)return
 const map=caves[s.index]
 s.frames++
 if(s.guard)hatch(s)
 for(const k of ['fire','cool','inv','moving'])if(s[k])s[k]--
 if(s.armed&&--s.clock<=0){s.done=-2;return}
 if(manual>=0){
  s.route=[];s.dir=manual
  const p=s.pos+dirs[manual]
  if(map.open[p]&&Math.abs(p%W-s.pos%W)<=1)s.route=[p]
 }
 if(s.route.length){
  const next=s.route.shift()
  s.dir=heading(s.pos,next);s.pos=next;s.moving=3
  if(distance(s.pos,s.trail.at(-1))>=12)s.trail.push(s.pos)
  const k=s.pickups.findIndex(i=>distance(i,s.pos)<15)
  if(k>=0){s.pickups.splice(k,1);s.fuel+=4;s.hp=Math.min(4+s.bonus,s.hp+1);s.message='kit'}
  if(s.route.length===0)s.message=near(s)?'ready':'stop'
 }
 if(s.frames%3===0){
  let field=null
  for(const a of s.ants){
   if(distance(a.pos,s.pos)>105)continue
   field??=flood(map,s.pos,32)
   const d=field[a.pos]
   if(d<0||d>32)continue
   if(!a.awake&&d<=19){a.awake=true;s.message='alert';s.route=[]}
   if(d<=3&&!s.inv){
    s.hp--;s.inv=37;s.message='hurt';a.dead=true
    if(!s.hp){s.done=-1;return}
   }else if(d>2){
    const j=dirs.findIndex(v=>field[a.pos+v]===d-1)
    if(j>=0){
     if(a.angle!=null){a.angle=swarmData.turn[a.angle*16+j*4];a.dir=Math.round(a.angle/4)%4}
     else a.dir=j
     a.pos+=dirs[j]
    }
   }
  }
  s.ants=s.ants.filter(a=>!a.dead)
 }
}
