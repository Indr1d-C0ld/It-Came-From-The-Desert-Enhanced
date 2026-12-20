// One dispatch per day. Yesterday's crew and losses change the next draw.
function kbugDay(s){
 const old=s.kbug
 const world=s.county??={runs:[0,0,0,0,0],help:0,lost:0,backups:0,history:[]}
 const closed=old?.lost||0
 let x=(s.seed+1+Math.imul(s.day+17,2654435761)+world.help*311+world.lost*619)>>>0
 // Diffuse nearby reel numbers before choosing the first crew.
 x=Math.imul(x^(x>>>16),0x7feb352d)>>>0
 x=Math.imul(x^(x>>>15),0x846ca68b)>>>0
 x=(x^(x>>>16))>>>0
 function pick(list){
  x=(Math.imul(x,1664525)+1013904223)>>>0
  return list[Math.floor(x/4294967296*list.length)]
 }
 const roster=[0,1,2,3,4].filter(i=>i!==old?.crew)
 const crew=pick(roster.flatMap(i=>Array(Math.max(1,6-world.runs[i])).fill(i)))
 let relief=pick([0,1,2,3,4].filter(i=>i!==crew))
 if(s.ties)relief=tieRelief(s,crew,relief)
 const crisis={3:[1,12,16,20],7:[13,14,15,17,18,19],9:[7,22],11:[21,12,8]}[s.day]
 const pool=(crisis||[1,2,3,4,5,6,7,8,12,13,14,15,16,17,18,19,20,21,22,25,27,28,30,31,32,35,36,37,38,39]).filter(i=>i!==closed)
 const breach=old?.watch?.result===2?old.watch.place:0
 const sites=[breach||pick(pool)]
 if(pool.length>1&&(crisis||pick([0,1,1])))sites.push(pick(pool.filter(i=>i!==sites[0])))
 const echo=typeof echoDispatch==="function"?echoDispatch(s,sites,closed):null
 const eta=pick([16,17,18]),deadline=pick([19,20])
 const stories=[],recent=world.history.flatMap(day=>day.stories)
 for(const i of sites){
  const pool=i<=5||[12,16,20].includes(i)?[0,1,2,13,14,15,16,17]:i<=8?[3,4,5,18,19,20,21,22]:i>=13&&i<=19||i===25?[6,7,8,23,24,25,26,27]:[9,10,11,12,28,29,30,31,32,33,34,35]
  const available=pool.filter(n=>!stories.includes(n))
  const oldest=Math.min(...available.map(n=>recent.lastIndexOf(n)))
  stories.push(pick(available.filter(n=>recent.lastIndexOf(n)===oldest)))
 }
 const routes=[]
 for(const [who,stops] of [[28,33,32,35,26],[21,12,31,20,22],[32,22,35,36,37,38],[24,27,6,7,8],[26,30,13,14,15]].entries()){
  const available=stops.filter(i=>i!==closed&&!sites.includes(i))
  const next=available.filter(i=>i!==old?.routes[who][1])
  const morning=pick(next.length?next:available)
  const afternoon=available.length===1?morning:pick(available.filter(i=>i!==morning))
  routes.push([morning,afternoon])
 }
 const district=sites.map(i=>[6,7,8,17,18,19,20].includes(i)?0:[13,14,15,25].includes(i)?2:1)
 s.kbug={routes,crew,relief,closed,sites,stories,district,eta,deadline,priority:0,crisis:!!crisis,done:[],arrived:false,ended:false}
 if(echo!=null)s.kbug.echo=echo
 if(typeof watchDay==="function")watchDay(s)
 if(typeof roadDay==='function')roadDay(s)
 if(typeof townDay==='function')townDay(s)
 if(typeof caseDay==='function')caseDay(s)
 if(typeof echoSpend==='function')s.cases.forEach((f,i)=>{if(f.echo)echoSpend(s,i,9)})
}
function kbugChoices(s){
 const q=s.kbug,h=s.hour+valleyTime(s),ids=[]
 if(!valleyReady(s))return ids
 if(q.met==null&&valleyTime(s)<5)for(let i=0;i<5;i++){
  if(s.survey?.pending?.who!==i&&s.place===kbugWhere(s,i)&&s.trust[i]<4&&valleyOpen(s.place,h))ids.push(553+i)
 }
 if(q.ended)return ids
 if(!q.arrived&&!q.priority&&q.sites.length===2&&!q.done.some(Boolean)&&h<q.eta)ids.push(550)
 const i=q.sites.indexOf(s.place)
 const first=q.done[q.priority]?1-q.priority:q.priority
 if(i>=0&&!q.done[i]&&h+1<=q.deadline&&(q.arrived||first!==i||h+1<=q.eta))ids.push(551)
 return ids
}
function kbugHelp(s){
 const q=s.kbug,i=q.sites.indexOf(s.place)
 q.done[i]='player';s.county.help++
 const gain=s.trust[q.crew]<4?1:0
 s.trust[q.crew]+=gain
 event(s,'kbug',1,s.place,q.crew,gain)
 if(q.echo!=null)echoTick(s,roadNow(s)/60)
}
function kbugTick(s,h){
 const q=s.kbug,c=s.county
 if(q.ended)return
 const post=(hour,...args)=>s.events.push([s.day,hour,'kbug',...args])
 if(h>=q.eta&&!q.arrived){
  q.arrived=true
  const i=q.done[q.priority]?q.sites.findIndex((_,j)=>!q.done[j]):q.priority
  if(i>=0){
   q.done[i]='crew';c.runs[q.crew]++
   post(q.eta,2,q.sites[i],q.crew)
  }else post(q.eta,5,0,q.crew)
 }
 if(q.echo!=null&&q.arrived)echoTick(s,q.eta)
 if(q.watch&&h>=18){watchResolve(s);if(s.colony)colonyResolve(s)}
 if(h<q.deadline)return
 q.ended=true
 q.sites.forEach((place,i)=>{
  if(q.done[i])return
  const cost=s.ties?tieCost(s):2
  if(s.trust[q.relief]>=cost){
   q.done[i]='relief';c.backups++
   if(cost)s.trust[q.relief]--
   else q.paid=true
   if(cost)post(q.deadline,3,place,q.relief)
  }else if(s.town&&(q.local=townHelper(s,place))!=null){
   q.done[i]='local';c.backups++
   s.events.push([s.day,q.deadline,'neighbor',q.local,place])
  }else{
   q.done[i]='lost';q.lost=place;c.lost++
   const d=q.district[i],hit=q.crisis&&s.blocks[d]>0?1:0
   s.blocks[d]-=hit;post(q.deadline,4,place,d,hit)
  }
 })
 if(q.echo!=null)echoTick(s,q.deadline)
 if(s.ties)tieResolve(s)
 c.history.push({sites:q.sites,done:q.done,crew:q.crew,stories:q.stories,relief:q.relief,deadline:q.deadline,eta:q.eta})
}

function kbugWhere(s,who){
 if(s.survey?.pending?.who===who)return surveySites(s.seed)[s.survey.pending.index]
 const q=s.kbug
 if(q.arrived){
  const idx=q.done.findIndex(task=>who===q.crew&&task==='crew'||who===q.relief&&task==='relief')
  if(idx>=0)return q.sites[idx]
 }
 if(s.roads)return roadPosition(s,who)
 return q.routes[who][s.hour===9?0:1]
}
