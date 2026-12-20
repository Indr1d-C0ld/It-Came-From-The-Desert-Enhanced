function raceStart(seed,round){
 const phase=(seed*173+round*53)%360*Math.PI/180
 return {seed,round,phase,tick:0,speed:0,x:seed%2?54:326,stage:17,outcome:0,after:0,limit:250-12*round}
}
function raceStep(r,steering,brake=false){
 if(r.outcome){r.after=Math.min(34,r.after+1);return}
 if(brake&&r.stage>=3){r.outcome=2;return}
 const progress=++r.tick/r.limit
 const gust=Math.sin(r.tick*.051+r.phase)+.48*Math.sin(r.tick*.109+3*r.phase)
 const pull=(r.seed%2?-1:1)*(.18+.05*r.round)
 r.speed=Math.max(-5,Math.min(5,r.speed*.69+steering*1.35+gust*(.32+r.round*.05)+pull))
 r.x=Math.max(0,Math.min(363,r.x+r.speed))
 r.stage=Math.max(1,17-Math.floor(progress*16))
 if(r.stage===1){
  const [lo,hi]=iceData.bounds[r.round]
  r.outcome=r.x>lo&&r.x<hi?1:3
 }
}
