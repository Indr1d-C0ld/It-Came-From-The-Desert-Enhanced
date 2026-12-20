function invasion(seed,region=seed%3,storm=false){
 let r=seed+region*4567
 const roll=n=>{r=(Math.imul(r,1664525)+1013904223)>>>0;return Math.floor(r*n/4294967296)}
 const sectors=[[5,6,7,8,19,21,34,36,37],[11,12,14,15,20,23,24,28,30],[2,3,4,13,16,25,26,38,39]]
 const s={seed,region,storm,sector:sectors[region][roll(9)],round:1,jets:2,hp:[25,25,25],lines:[],waves:[],log:[]}
 for(let i=0;i<3;i++)s.lines.push([1+roll(3),4+roll(2)])
 for(let i=0;i<7;i++){
  const j=roll(3)
  s.waves.push([j,(j+1+roll(2))%3])
 }
 return s
}
function orders(s){
 const a=[]
 if(s.done)return a
 s.lines.forEach((v,i)=>{
  if(s.hp[i]&&v.length){
   a.push(i)
   if(s.jets)a.push(3+i)
  }
 })
 return a
}
function command(s,id){
 if(!orders(s).includes(id))return false
 s.log.push(id)
 const lane=id%3
 if(id>=3){s.jets--;s.lines[lane]=[]}
 else s.lines[lane].shift()
 for(let i=0;i<3;i++){
  const v=s.lines[i]
  if(v[0]===1)s.hp[i]=Math.max(0,s.hp[i]-10)
  if(!s.hp[i]){s.lines[i]=[];continue}
  for(let j=0;j<v.length;j++)v[j]=Math.max(j+1,v[j]-1)
 }
 const lost=s.hp.filter(x=>!x).length
 if(s.round===8||lost>=2){s.done=80+lost;return true}
 for(const i of s.waves[s.round-1]){
  const v=s.lines[i]
  if(s.hp[i]&&v.length<5)v.push(Math.max(s.storm?3:4,(v.at(-1)||0)+1))
 }
 s.round++
 // No orders are needed if the remaining approaches are empty.
 if(!orders(s).length)s.done=80+lost
 return true
}
