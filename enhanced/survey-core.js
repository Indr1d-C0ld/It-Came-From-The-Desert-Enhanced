// The town's response reduces pressure on the colony's access shafts.
function surveyScore(s){
 const patrol=(s.patrols||[]).reduce((sum,p)=>{
  const groups=patrolRun(patrolPlan(s.seed,p.day),p.id-150).groups
  return sum+groups.reduce((a,g)=>a+(g.target?Math.floor(5/g.rate):0),0)
 },0)
 const aid=s.county.help*5+s.county.backups*3
 const watch=s.guards*2
 const total=patrol+aid+watch
 return {patrol,aid,watch,total,divisor:3+Math.floor(total/50)}
}
function surveySites(seed){
 const pools=[[1,2,3,4,5],[17,18,19]]
 let x=Math.imul(seed+193,0x9e3779b1)>>>0
 return pools.flatMap(list=>{
  for(let i=list.length-1;i>0;i--){
   x=(Math.imul(x,1664525)+1013904223)>>>0
   const j=Math.floor(x/4294967296*(i+1))
   ;[list[i],list[j]]=[list[j],list[i]]
  }
  return list.slice(1)
 })
}
function surveyAvailable(s){
 if(!valleyReady(s))return []
 const sites=surveySites(s.seed),out=[],q=s.kbug
 for(let i=0;i<6;i++){
  if(s.survey?.seen[i]||s.survey?.pending?.index===i)continue
  if(s.place===sites[i]&&valleyTime(s)<=4.5)out.push(580+i)
  if(!s.survey?.pending&&roadNow(s)<=960&&surveyScout(s)!=null)out.push(590+i)
 }
 return out
}
function surveyMove(s,id){
 if(!surveyAvailable(s).includes(id))return false
 const index=id%10,r=s.survey??={seen:[false,false,false,false,false,false]}
 s.log.push(id)
 if(id>=590){
  const who=surveyScout(s)
  s.trust[who]--;r.pending={index,who}
  event(s,'survey',index,who,0)
 }else{
  const until=roadNow(s)+30,v=valleyLedger(s)
  kbugTick(s,(until-1)/60);v.spent=(Math.round(v.spent*60)+30)/60
  r.seen[index]=true
  event(s,'survey',index,-1,1);kbugTick(s,until/60)
 }
 return true
}
function surveyScout(s){
 const q=s.kbug
 return s.trust.map((v,i)=>i).filter(i=>s.trust[i]>0&&i!==q.crew&&i!==q.relief&&(i!==q.watch?.who||q.watch.result===3)).sort((a,b)=>s.trust[b]-s.trust[a])[0]
}
function surveyNight(s){
 const {index,who}=s.survey.pending
 s.survey.seen[index]=true;delete s.survey.pending
 event(s,'survey',index,who,1)
}
function surveyEncounter(seed,index,divisor){
 let x=Math.imul(seed+31,0x9e3779b1)^Math.imul(index+1,0x85ebca6b)
 let count=index<4?3:5
 for(let j=count;j<8;j++){
  x=(Math.imul(x,1664525)+1013904223)>>>0
  if((x>>>16)<Math.ceil(65536/divisor))count++
 }
 return count
}
function surveyPlan(s,pair){
 const {divisor}=surveyScore(s)
 const route=[pair%4,4+Math.floor(pair/4)]
 return {pair,route,divisor,counts:route.map(i=>surveyEncounter(s.seed,i,divisor)),surveyed:route.map(i=>!!s.survey?.seen[i])}
}
