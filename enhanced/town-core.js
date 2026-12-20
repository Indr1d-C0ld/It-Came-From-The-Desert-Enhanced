// Character schedules and relationships use numeric IDs in both languages.
function townRoll(s,i,k){
 let n=(s.seed+Math.imul(i+31,15731)+s.day*7919+k*1579)>>>0
 n=Math.imul(n^(n>>>16),0x7feb352d);n=Math.imul(n^(n>>>15),0x846ca68b)
 return (n^(n>>>16))>>>0
}
function townLimit(n){return Math.max(-3,Math.min(3,n))}
function townLike(s,i,j){
 const r=s.town[i]
 return townLimit((r.bonds[j]||0)+(i<5&&j<5?tie(s,i,j).value:0))
}
function townBond(s,i,j,delta){
 const r=s.town[i]
 r.bonds[j]=townLimit((r.bonds[j]||0)+delta)
}
function townRemember(s,i,what,who,place){
 const r=s.town[i]
 r.diary.push({day:s.day,what,who,place})
}
function townDay(s){
 const q=s.kbug
 if(!s.town)s.town=residents.map(({friend,rival},i)=>({
  bonds:{[friend]:2,[rival]:-2},diary:[],mood:townRoll(s,i,0)%3-1,
  energy:3+townRoll(s,i,1)%3,progress:0,goal:8+townRoll(s,i,2)%5,rapport:0
 }))
 if(typeof cast034==="function"&&!s.town[0].story)cast034(s)
 const danger=p=>s.colony.held.includes(p)||q.closed===p
 const base=residents.map((r,i)=>{
  if(i<5)return q.routes[i][0]
  if(i===11&&s.day===8&&!s.elmer)return 18
  if(i===5&&s.day===6&&!s.neptune?.found)return 20
  const allowed=r.sites.filter(p=>!danger(p))
  if(!allowed.length)return 30
  return allowed[townRoll(s,i,3)%5===0?allowed.length-1:0]
 })
 for(const [i,r] of s.town.entries()){
  const a=residents[i],from=base[i],n=townRoll(s,i,4)
  const options=Object.keys(r.bonds).map(Number)
  const friend=options.sort((x,y)=>townLike(s,i,y)-townLike(s,i,x))[0]
  const rival=options.at(-1)
  const job=a.sites[1+n%2]
  if(r.mood>0)r.mood--
  else if(r.mood<0)r.mood++
  let purpose='work',to=job
  if(r.energy<=1){purpose='rest';to=from}
  else if(danger(from)||danger(to)){purpose='shelter';to=danger(base[friend])?30:base[friend]}
  else if(townLike(s,i,rival)<0&&!danger(base[rival])&&n%11<(r.story?.nerve??a.nerve)&&r.mood<2){
   purpose='confront';to=base[rival]
  }
  else if(townLike(s,i,friend)>0&&(r.mood<0||r.done!=null||n%7<(r.story?.social??a.social))){
   purpose='visit';to=base[friend]
  }else if(townLike(s,i,rival)<0&&to===base[rival]){purpose='avoid';to=from}
  if(i<5){
   // Respect active dispatches and keep the original road and carpool model.
   if(i!==q.watch.who&&i!==q.crew&&i!==q.relief&&!q.sites.includes(to)&&to!==q.closed&&purpose!=='work'){
    q.routes[i][1]=to
    const l=s.roads.legs[i];l.to=to;l.end=l.start+roadCost(s,l.from,to)
   }else purpose=i===q.watch.who?'watch':i===q.crew||i===q.relief?'radio':'work'
  }
  if(i===11&&s.day===8){purpose='stranded';to=18}
  if(i===5&&s.day===6&&!s.neptune?.found){purpose='shelter';to=20}
  const start=720+5*((n>>>10)%37)
  r.leg=i<5?s.roads.legs[i]:{from,to,start,end:start+roadCost(s,from,to)}
  r.purpose=purpose;r.friend=friend;r.rival=rival
 }
 // Decide where to meet from the same snapshot, independent of array order.
 if(s.town[0].story)s.town.forEach((_,i)=>plot034(s,i))
 const planned=s.town.map(r=>r.leg.to)
 s.town.forEach((r,i)=>{
  if(i<5||!['visit','confront'].includes(r.purpose))return
  const j=r.purpose==='visit'?r.friend:r.rival
  const to=planned[j]
  if(danger(to)||to===18&&s.day===8)return
  r.leg.to=to;r.leg.end=r.leg.start+roadCost(s,r.leg.from,to)
 })
}
function townWhere(s,i){
 if(i<5)return kbugWhere(s,i)
 if(i===11&&s.day===8&&s.elmer)return 31
 if(i===5&&s.day===6&&s.neptune?.found)return 24
 const l=s.town[i].leg,h=roadNow(s)
 return h<l.start?l.from:h>=l.end?l.to:0
}
function townHelper(s,place){
 const q=s.kbug
 const list=[]
 for(let i=5;i<s.town.length;i++){
  const r=s.town[i]
  const destination=i===5&&s.day===6&&s.neptune?.found?24:r.leg.to
  if(destination!==place||r.leg.end>q.deadline*60||r.energy<2||r.purpose==='stranded')continue
  if(r.mood+r.rapport+residents[i].nerve+townLike(s,i,q.crew)+(r.done!=null?1:0)>=4)list.push(i)
 }
 return list.length?list[townRoll(s,place,9)%list.length]:null
}
function townNight(s){
 const q=s.kbug
 const places=s.town.map((r,i)=>townWhere(s,i))
 const peers=places.map((p,i)=>places.flatMap((x,j)=>p&&x===p&&i!==j?[j]:[]))
 const actions=s.town.map((r,i)=>{
  const others=peers[i],a=residents[i],place=places[i]
  const j=others.includes(r.rival)&&(r.purpose==='confront'||r.mood<0)?r.rival:
   others.includes(r.friend)&&r.purpose==='visit'?r.friend:others[townRoll(s,i,5)%others.length]
  if(q.local===i)return ['rescue',q.crew]
  if(s.colony.held.includes(place)||place===q.lost)return ['flight',null]
  if(r.energy<=1||r.purpose==='rest')return ['rest',null]
  if(i<5&&(q.crew===i||q.watch.who===i&&q.watch.result!==3||s.survey?.pending?.who===i))return ['duty',null]
  if(j!=null){
   const like=townLike(s,i,j)
   if(like<0)return r.mood<=0||r.purpose==='confront'?['clash',j]:['avoid',j]
   if(s.town[j].done==null&&(like>0||townRoll(s,i,6)%9<a.social))return ['help',j]
  }
  return [r.done!=null?'rest':'work',null]
 })
 for(const [i,[what,j]] of actions.entries()){
  const r=s.town[i],place=places[i]
  townRemember(s,i,what,j,place)
  if(what==='help'){
   townBond(s,i,j,1);townBond(s,j,i,1)
   s.town[j].progress++;s.town[j].mood=townLimit(s.town[j].mood+1)
   townRemember(s,j,'received',i,place)
  }
  if(what==='clash'){
   townBond(s,i,j,-1);townBond(s,j,i,-1)
   s.town[j].mood=townLimit(s.town[j].mood-1)
   townRemember(s,j,'argued',i,place)
  }
  if(what==='rescue')townBond(s,i,j,1)
  if(what==='work')r.progress+=place===residents[i].sites[0]?2:1
  const rest=what==='rest'
  r.energy=rest?5:Math.max(0,r.energy-(what==='rescue'?2:1))
  r.mood=townLimit(r.mood+(['clash','flight'].includes(what)?-2:rest||what==='help'||what==='rescue'?1:0))
 }
 if(s.town[0].story)settle034(s,places)
 for(const [i,r] of s.town.entries()){
  if(r.shared!=null&&!r.betrayed&&r.kept==null&&(s.day>r.shared||s.day===14)){
   r.kept=s.day;r.mood=3;r.rapport++
   const v=valleyLedger(s)
   r.gift=Number(v.stock<6);v.stock+=r.gift
   townRemember(s,i,'protect',null,places[i])
   event(s,'town',i,r.diary.length-1)
  }
  if(r.progress>=r.goal&&r.done==null){
   r.done=s.day;r.mood=3
   townRemember(s,i,'done',null,places[i])
   if(i<5)s.trust[i]=Math.min(4,s.trust[i]+1)
  }
 }
}
function townCanMeet(s,i,cost){
 const r=s.town[i],l=r.leg,now=roadNow(s),q=s.kbug
 if(!valleyReady(s)||!s.place||townWhere(s,i)!==s.place||s.survey?.pending?.who===i)return false
 if(Math.round(valleyTime(s)*60)+cost>300)return false
 if(l.from!==l.to&&now<l.start&&now+cost>l.start)return false
 if(i===q.crew&&!q.arrived&&now+cost>q.eta*60)return false
 if(i===q.relief&&!q.ended&&now+cost>q.deadline*60)return false
 return true
}
function townOrders(s,i){
 const r=s.town[i],ids=[]
 if(r.betrayed||!townCanMeet(s,i,30))return ids
 const available=townCanMeet(s,i,60)?60:30
 if(available>=30&&r.chat!==s.day)ids.push(800+i)
 if(available>=60&&r.done==null&&r.aid!==s.day)ids.push(850+i)
 if(r.rapport>=2&&r.shared==null&&available>=30)ids.push(900+i)
 return ids
}
function townDecide(s,id){
 const i=id%50,r=s.town[i]
 if(!r)return false
 if(id>=950){
  if(!valleyReady(s)||r.shared==null||r.kept!=null||r.betrayed||!townCanMeet(s,r.conflict,30))return false
 }else if(!townOrders(s,i).includes(id))return false
 const v=valleyLedger(s),end=roadNow(s)+(id>=850&&id<900?60:30)
 kbugTick(s,(end-1)/60)
 s.log.push(id);v.spent=(end-60*s.hour)/60
 let what='listen'
 if(id<850){r.chat=s.day;r.letter??=s.day;r.rapport++;r.mood=townLimit(r.mood+1)}
 else if(id<900){r.aid=s.day;r.progress+=2;r.rapport++;what='aid'}
 else if(id<950){
  r.shared=s.day;r.conflict=residents[i].rival;what='secret'
  if(i<5)s.trust[i]=Math.min(4,s.trust[i]+1)
 }else{
  const j=r.conflict
  r.betrayed=true;r.rapport=0;r.mood=-3
  townBond(s,i,j,-3);townBond(s,j,i,-2)
  s.town[j].rapport+=2
  if(i<5)s.trust[i]=Math.max(0,s.trust[i]-1)
  if(j<5)s.trust[j]=Math.min(4,s.trust[j]+1)
  townRemember(s,j,'gossip',i,s.place)
  what='betrayed'
 }
 townRemember(s,i,what,id>=950?r.conflict:null,s.place)
 event(s,'town',i,r.diary.length-1)
 kbugTick(s,end/60)
 return true
}
function townLettersHere(s,j){
 return s.town.flatMap((r,i)=>residents[i].rival===j&&r.letter!=null&&!r.betrayed&&r.delivered==null&&s.day<=r.letter+2?[i]:[])
}
function townLetter(s,i){
 const r=s.town[i]
 if(!r)return false
 const j=residents[i].rival
 if(!townLettersHere(s,j).includes(i)||!townCanMeet(s,j,30))return false
 const end=roadNow(s)+30,v=valleyLedger(s)
 kbugTick(s,(end-1)/60)
 v.spent=(end-60*s.hour)/60
 s.log.push(1000+i)
 r.delivered=s.day
 townBond(s,i,j,3);townBond(s,j,i,2)
 r.mood=townLimit(r.mood+1);s.town[j].mood=townLimit(s.town[j].mood+1)
 r.progress++;s.town[j].progress++
 if(i<5&&j<5){const p=tie(s,i,j);p.value=Math.min(2,p.value+1)}
 townRemember(s,i,'sent',j,s.place)
 townRemember(s,j,'letter',i,s.place)
 event(s,'town',j,s.town[j].diary.length-1)
 kbugTick(s,end/60)
 return true
}
