// One group of five of each type. Zero means the group stays in reserve.
function patrolPlan(seed,day){
 let z=(Math.imul(seed+31,2654435761)+Math.imul(day,2246822519))>>>0
 function roll(n){z=(Math.imul(z,1664525)+1013904223)>>>0;return Math.floor(z*n/4294967296)}
 const rows=patrolData.days[day],floor=day===14?30:5
 const sites=patrolData.exposed[day].map(id=>({id,level:rows.find(r=>r[0]===id)[1],need:0}))
 // Build attainable quotas from the available hourly contributions.
 const points=patrolData.rates.map(v=>Math.floor(5/v))
 for(let i=sites.length-1;i>0;i--){
  const j=roll(i+1);[sites[i],sites[j]]=[sites[j],sites[i]]
 }
 sites.forEach((s,i)=>s.need=points[i])
 for(let i=sites.length;i<4;i++){
  const choices=sites.filter(s=>s.level-floor>=s.need+points[i])
  if(choices.length&&roll(4)!==0)choices[roll(choices.length)].need+=points[i]
 }
 return {sites,floor}
}
function patrolRun(plan,code,hours=6){
 const groups=patrolData.rates.map((rate,i)=>({rate,target:(code>>(i*2))&3,left:5}))
 if(!code||groups.some(g=>g.target>plan.sites.length))return null
 const scores=plan.sites.map(()=>0)
 for(let h=0;h<hours;h++)for(const g of groups){
  if(!g.target||!g.left)continue
  const i=g.target-1
  if(g.left>=g.rate&&plan.sites[i].level-scores[i]>plan.floor)scores[i]++
  g.left=Math.max(0,g.left-g.rate)
 }
 const held=scores.filter((v,i)=>v>=plan.sites[i].need).length
 const all=held===scores.length
 return {scores,held,groups,block:all?2:held?1:0,supply:all&&groups.some(g=>!g.target)}
}
