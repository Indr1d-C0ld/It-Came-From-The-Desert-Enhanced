// Three independent threads per reel. A promise matures two days later.
const enhancedEdition=true
function plan(s){
 let pool=[0,1,2,3,4],z=s.seed+103
 s.threads=[]
 for(let a=0;a<3;a++){
  for(let j=0;j<4;j++)z=(Math.imul(z,1664525)+1013904223)>>>0
  const who=pool.splice(z%pool.length,1)[0]
  const day=a*5,index=s.days.findIndex((d,i)=>i>=day&&i<day+5&&d.contact===who)
  s.days[index].contact=s.days[day].contact;s.days[day].contact=who
  s.threads.push({who,path:null,answer:null,helped:false})
 }
 s.place=24
}
function active(s){
 if(s.phase||s.hour!==9)return null
 const q=s.threads[chapter(s)]
 if(s.day%5===0&&q.path===null)return q
 if(s.day%5===2&&q.answer===null)return q
 return null
}
function meeting(s,q,id){
 const a=chapter(s),d=shift(s),who=q.who
 if(id<32){
  q.path=id-30
  if(q.path===0){
   // The convoy draws tomorrow's raid away from its scheduled district.
   const tomorrow=s.days[s.day+1]
   tomorrow.region=(tomorrow.region+1)%3
   tomorrow.damage=1
  }else{
   s.ammo=Math.min(4,s.ammo+1)
   s.days[s.day+1].damage=2
  }
  event(s,'pact',a,q.path)
 }else{
  q.answer=id-32
  if(q.answer===0){
   if(!q.helped)s.ammo--
   s.trust[who]++
   d.damage=1
  }else{
   const j=s.blocks.indexOf(Math.min(...s.blocks))
   s.blocks[j]=Math.min(4,s.blocks[j]+1)
   if(!s.intel[a].includes(d.clue))s.intel[a].push(d.clue)
   s.trust[who]=Math.max(0,s.trust[who]-1)
   if(!q.path)s.days[s.day+1].region=d.region
   else s.days[s.day+1].damage=2+(s.days[s.day+1].delta||0)
  }
  event(s,'reply',a,q.answer)
 }
 s.place=[28,21,32,24,26][who]
}
