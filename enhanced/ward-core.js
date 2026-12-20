// Floor 2 to floor 1. Intersections follow the usable corridors of the two TIL maps.
const wardPoint=(level,i)=>[[166,359,600][i%3],[60,180,level?260:300,420][Math.floor(i/3)]]
const routes=[
 [[0,1,2,5,4,3],[6,7,10,11,10,9]],
 [[0,1,4,7,6,3],[5,8,11,10,11,8]]
]
function wardStart(seed,branch){
 return {seed,branch,level:0,pos:9,turn:0,passes:0,supply:false,badge:false,done:0,seen:0,notice:'start'}
}
function wardPatrol(s,dt=0){
 return routes[s.level].map((r,i)=>{
  let origin=(Math.floor(s.seed/(i?6:1))+i*2+s.level)%r.length
  if(r[origin]===(s.level?4:9))origin=(origin+1)%r.length
  return r[(origin+s.turn+dt)%r.length]
 })
}
function connected(level,i,j){
 const a=Math.min(i,j),b=Math.max(i,j)
 if(a<0||b>=12)return false
 if(b-a===3)return !(level&&a===7)
 return b-a===1&&a%3!==2&&a!==7&&!(level&&a===3)
}
function wardMoves(s){
 if(s.done)return []
 const i=s.pos
 return [i,...[-3,1,3,-1].map(d=>i+d).filter(j=>connected(s.level,i,j))]
}
function wardRisk(s,j){
 const a=wardPatrol(s),b=wardPatrol(s,1)
 return b.includes(j)||a.some((p,i)=>j===p&&b[i]===s.pos)
}
function wardStep(s,j){
 if(!wardMoves(s).includes(j))return false
 const risk=wardRisk(s,j)
 s.notice=s.pos===j?'wait':'walk';s.turn++;s.passes++
 if(risk){
  s.seen++;s.notice='caught'
  if(s.seen===2)s.done=-1
  else {s.pos=s.level?4:9;s.turn=0}
 }else{
  s.pos=j
  if(!s.level){
   if(j===2&&!s.badge){s.badge=true;s.notice='badge'}
   if(j===4&&s.badge){s.level=1;s.turn=0;s.notice='stairs'}
  }else if(j===0&&!s.supply){s.supply=true;s.notice='supply'}
  else if(j===10){s.done=s.supply?2:1;s.notice='exit'}
 }
 return true
}
