// Minutes since 21:00. Locations are the four fronts of the night panorama.
const blocks042=[35,33,29,28]
function minutes042(from,to){
 return journeyTable[blocks042[from]][blocks042[to]]
}
function plan042(s){
 const open=blocks042.flatMap((id,k)=>clear039(s,id)?[k]:[])
 const free=s.town.map((r,i)=>townWhere(s,i)&&r.energy>0&&!['stranded','shelter','watch','radio'].includes(r.purpose)&&
  !r.diary.some(v=>v.day===s.day&&['flight','visit037','leave037','guest037','loss040','lost035'].includes(v.what)))
 const pairs=[]
 const draw=(j,k)=>townRoll(s,j,1800+k)
 const candidates=s.town.map((r,i)=>[i,r.story.partner,1])
 candidates.sort((a,b)=>draw(a[0],1)-draw(b[0],1))
 const affair=circles037(s)[2][0]
 if(draw(0,7)%3!==0)candidates.unshift([...affair,0])
 for(const [a,b,kind] of candidates){
  if(open.length<2||pairs.length&&draw(0,12)%4===0)break
  if(!free[a]||!free[b])continue
  const from=open.splice(draw(a,2)%open.length,1)[0]
  const to=open.splice(draw(b,3)%open.length,1)[0]
  const depart=50+5*(draw(a,4)%6),arrive=depart+minutes042(from,to)
  pairs.push({a,b,kind,from,to,depart,arrive,until:arrive+45+5*(draw(b,5)%5)})
  free[a]=free[b]=false
 }
 return pairs
}
function guests042(p,n){
 if(p.warned)return []
 if(n<p.depart)return [[p.from,p.a],[p.to,p.b]]
 if(n<p.arrive)return [[p.to,p.b]]
 if(n<p.until)return [[p.to,p.a],[p.to,p.b]]
 return []
}
function start042(s,delay=0){
 const pairs=plan042(s)
 if(!s.out042){settle042(s,pairs);return finishNight037(s)}
 delete s.out042
 const at=blocks042.findIndex(p=>clear039(s,p))
 s.dark={time:delay,at:Math.max(0,at),pairs,extra:0,log:[],risk:townRoll(s,8,1920)%4}
 s.tank??=8
 return true
}
function settle042(s,pairs){
 for(const p of pairs){
  const r=s.town[p.a],b=s.town[p.b]
  if(p.exposed||p.warned)continue
  if(p.choice===1814){
   townBond(s,p.a,p.b,1);townBond(s,p.b,p.a,1)
  }else if(p.choice!==1815&&townLike(s,p.a,p.b)>0){
   b.mood=townLimit(b.mood+1)
  }
  if(p.heard)townRemember(s,p.a,'met042',p.b,blocks042[p.to])
  if(p.followed||p.heard)r.energy=Math.max(0,r.energy-1)
 }
}
function tired042(n){
 return Math.min(120,(n.time>=150?60:n.time>=100?30:0)+n.extra)
}
function wake042(s){
 const last=s.nights?.at(-1)
 if(last?.day!==s.day-1)return
 if(s.kbug.watch&&last.pairs.some(p=>p.choice===1815)){
  s.kbug.watch.power+=2
  last.tip=true
 }
 if(last.tired){
  const v=valleyLedger(s)
  v.spent+=last.tired/60
 }
}
function nightOrders042(s){
 const n=s.dark,list=[{id:1801,cost:0}]
 function add(id,cost,pair=null,fuel=0){
  if(n.time+cost<=180&&fuel<=s.tank)list.push({id,cost,pair,fuel})
 }
 for(let j=0;j<4;j++)if(j!==n.at&&clear039(s,blocks042[j])){
  const travel=minutes042(n.at,j)
  add(1802+j,travel,null,Math.ceil(travel/10))
  add(1806+j,travel*2+(weather041(s,21)>=2?10:0))
 }
 add(1810,10)
 if(!n.called&&n.pairs.some(p=>n.time+10<p.until))add(1811,10)
 for(const [j,p] of n.pairs.entries()){
  if(p.warned)continue
  if(n.called&&n.time+10<=p.depart)add(1817+j,10,j)
  if(n.at===p.from&&n.time<=p.depart&&!p.followed)add(1812,p.arrive-n.time,j,Math.ceil(minutes042(p.from,p.to)/10))
  if(n.at===p.to&&n.time>=p.arrive&&n.time+15<=p.until&&!p.heard&&!p.exposed)add(1813,15,j)
  if(p.heard&&!p.choice){
   add(1820+j,5,j)
   if(n.at===1&&clear039(s,33))add(1830+j,10,j)
  }
 }
 if(s.tank<8&&(s.fuelClub?.left||s.valley?.stock))add(1816,10)
 return list
}
function move042(s,id){
 if(id===1800&&!s.dark){
  if(s.phase||(!s.visit&&!valleyReady(s)))return false
  s.out042=!s.out042;s.log.push(id)
  return true
 }
 const n=s.dark,order=n&&nightOrders042(s).find(x=>x.id===id)
 if(!order)return false
 s.log.push(id)
 if(id===1801){
  settle042(s,n.pairs)
  s.nights??=[]
  s.nights.push({...n,day:s.day,tired:tired042(n)})
  delete s.dark
  return finishNight037(s)
 }
 const p=n.pairs[order.pair]
 n.time+=order.cost
 s.tank-=order.fuel
 const line={id,time:n.time,j:order.pair}
 if(id>=1802&&id<=1809){
  n.at=(id-1802)%4
  if(id>=1806&&n.at===n.risk&&!n.stung){
   n.stung=true;n.extra+=30;line.ants=true
  }
 }
 if(id===1811)n.called=true
 if(id===1817||id===1818){
  p.warned=true
  const r=s.town[p.a]
  r.rapport++;r.mind.stress=Math.max(0,r.mind.stress-1)
  townBond(s,p.b,p.a,-1)
  townRemember(s,p.a,'warn042',p.b,blocks042[p.from])
 }
 if(id===1812){p.followed=true;n.at=p.to}
 if(id===1813){
  const r=s.town[p.a]
  if(!p.followed&&townRoll(s,p.a,1981)%4===0){
   p.exposed=true;r.rapport=Math.max(0,r.rapport-1);r.mood=townLimit(r.mood-1)
   n.extra+=15;townRemember(s,p.a,'caught042',p.b,blocks042[p.to])
   source036(s,p.a,'snoop042',p.b,blocks042[p.to])
  }else p.heard=true
 }
 if(id===1816){
  if(s.fuelClub?.left){s.fuelClub.left--;s.tank=8}
  else{valleyLedger(s).stock--;s.tank=Math.min(8,s.tank+3)}
 }
 if(id>=1820){
  const r=s.town[p.a],b=s.town[p.b]
  if(id<1830){
   p.choice=1814;r.rapport++;r.mind.stress=Math.max(0,r.mind.stress-1)
   townRemember(s,p.a,'trust042',p.b,blocks042[p.to])
  }else{
   p.choice=1815;r.rapport=0;b.mood=-3
   townBond(s,p.a,p.b,-2);townBond(s,p.b,p.a,-1)
   source036(s,p.a,'press042',p.b,33)
   townRemember(s,p.a,'story042',p.b,33)
  }
 }
 n.log.push(line)
 return true
}
