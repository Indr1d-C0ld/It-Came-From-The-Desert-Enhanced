// Choose an off-duty resident and a threatened site before computing road times.
function watchDay(s){
 const q=s.kbug, history=s.watches??=[]
 const sites=typeof colonyDay==="function"?colonyDay(s):patrolData.days[s.day].filter(([p,n])=>n<100&&p!==q.closed&&!q.sites.includes(p)&&placeTable[p]?.rect[2])
 if(!sites.length)return
 const people=[0,1,2,3,4].filter(i=>![q.crew,q.relief,shift(s).contact].includes(i))
 const wins=i=>history.filter(w=>w.who===i&&w.result===1).length
 const rank=i=>s.trust[i]+wins(i)-(history.at(-1)?.who===i?5:0)
 const r=Math.imul(s.seed+73*s.day+1,2654435761)>>>0
 const who=people.sort((a,b)=>rank(b)-rank(a)||((r+a)%5)-((r+b)%5))[0]
 const route=q.routes[who]
 const [place,level]=sites.sort((a,b)=>journeyTable[route[0]][a[0]]-journeyTable[route[0]][b[0]]||b[1]-a[1])[0]
 const threshold=s.day<5?Math.floor(level/2):s.day<10?Math.floor(level/3):0
 const power=4+((r>>>9)%6)+2*s.trust[who]+Math.min(6,wins(who)*2)
 q.watch={day:s.day,who,place,level,need:level-threshold,power,original:route[1],result:0}
 history.push(q.watch)
 route[1]=place
}
function watchOrders(s){
 const w=s.kbug.watch
 if(!w||w.result||!valleyReady(s)||roadNow(s)>=1080)return []
 const ids=[]
 if(!w.charge&&s.ammo&&w.power<w.need)ids.push(575)
 if(!w.wall&&w.power<w.need&&s.place===w.place&&valleyTime(s)<=4&&roadNow(s)<=1020)ids.push(576)
 const leg=s.roads.legs[w.who]
 if(!w.support&&!w.charge&&!w.wall&&leg.from!==leg.to&&roadNow(s)<leg.start)ids.push(577)
 return ids
}
function watchMove(s,id){
 if(!watchOrders(s).includes(id))return false
 const w=s.kbug.watch
 s.log.push(id)
 if(id===575){s.ammo--;w.charge=true;w.power+=15}
 if(id===576){
  const v=valleyLedger(s),end=roadNow(s)+60
  kbugTick(s,(end-1)/60)
  v.spent=(Math.round(v.spent*60)+60)/60
  w.wall=true;w.power+=20
 }
 if(id===577){
  const leg=s.roads.legs[w.who]
  leg.to=s.kbug.routes[w.who][1]=w.original
  leg.end=leg.start+roadCost(s,leg.from,leg.to)
  w.result=3
 }
 event(s,'watch',w.who,w.place,id)
 kbugTick(s,roadNow(s)/60)
 return true
}
function watchResolve(s){
 const w=s.kbug.watch
 if(w.result)return
 const ready=s.roads.legs[w.who].end<=1080
 w.result=(ready?w.power:w.wall?20:0)>=w.need?1:2
 s.events.push([s.day,18,'watch',w.who,w.place,w.result])
}
function watchLog(who,p,id){
 const msg={
  1:T('Sciame respinto. Danni notturni −1.','Swarm repelled. Night damage −1.'),
  2:T('La ronda si ritira. La colonia ha aperto una breccia.','The watch retreats. The colony broke through.'),
  575:T('Carica assegnata.','Charge allocated.'),576:T('Barricata pronta.','Barricade ready.'),577:T('Ronda annullata.','Watch cancelled.')
 }
 return namesCast[who]+' • '+site(p)+' • '+msg[id]
}
function watchActions(s,add,move){
 const w=s.kbug.watch
 if(!w)return
 const l=s.roads.legs[w.who]
 if(w.result){add('p',watchLog(w.who,w.place,w.result===3?577:w.result));return}
 add('strong',T('Ronda delle 18 • ','18:00 watch • ')+namesCast[w.who]+' → '+site(w.place))
 add('p',T('Arrivo ','Arrival ')+roadClock(l.end/60)+T(' • Forza ',' • Strength ')+w.power+'/'+w.need+
 T('. Se la ronda tiene, danni notturni −1.','. Holding the line cuts night damage by 1.')+
 (s.day<14?T(' Se cede, domani KBUG riceverà una chiamata da qui.',' If it falls, KBUG gets a call from here tomorrow.'):'')+
 T(' Puoi costruire una barricata sul posto entro le 18 (+20, 1 h).',' Build a barricade here by 18:00 (+20, 1 h).'))
 for(const id of watchOrders(s)){
  add('button',[T('Assegna una carica • +15','Assign a charge • +15'),T('Alza la barricata • 1 h','Build barricade • 1 h'),T('Annulla la ronda','Cancel watch')][id-575],()=>move(id))
 }
}
function watchPanel(s){
 if(!secret(s))document.title=$('h1').textContent=T('La ronda delle sei','The Six O’Clock Watch')
 const w=s.kbug.watch
 if(w&&valleyReady(s))$('#brief').textContent+=' • '+(w.result?watchLog(w.who,w.place,w.result===3?577:w.result):'KBUG 18:00 • '+namesCast[w.who]+' → '+site(w.place)+' '+w.power+'/'+w.need)
 if(s.phase===3)$('#line').append(document.createTextNode(T(' Ronde riuscite • ',' Successful watches • ')+s.watches.filter(x=>x.result===1).length))
}
function watchRadio(s,root,add,close){
 const w=s.kbug.watch
 const yesterday=s.watches.find(x=>x.day===s.day-1&&x.result===2)
 if(yesterday)add('p',T('Sulla linea di ieri • ','Yesterday’s breach • ')+site(yesterday.place)+T('. Dopo la ritirata di ','. After the retreat of ')+namesCast[yesterday.who]+T(' è arrivata la prima chiamata di oggi.',' we received today’s first call.'))
 if(w){
  const box=add('section','')
  box.style.cssText='clear:both;border:1px solid #875336;background:#211722;padding:8px;margin:12px 0'
  const inside=(tag,txt,fn)=>{
   const e=add(tag,txt,fn);box.append(e);return e
  }
  watchActions(s,inside,id=>{close();act(id);openKbug()})
  if(!w.result){
   const meter=inside('div','')
   const pct=Math.min(100,100*w.power/w.need)
   meter.style.cssText='height:9px;background:repeating-linear-gradient(90deg,transparent 0 9px,#211722 9px 11px),linear-gradient(90deg,'+(pct===100?'#6adeb8':'#fa905e')+' '+pct+'%,#554351 '+pct+'%)'
   box.firstChild.after(meter)
   if(w.support)inside('p',T('Pattuglie sul posto • +25','Patrols on site • +25'))
   else if(canPatrol(s)&&patrolPlan(s.seed,s.day).sites.some(x=>x.id===w.place))inside('p',T('Raggiungi la quota sul posto con le pattuglie prima delle 18 per +25.','Meet the local patrol quota before 18:00 for +25.'))
   inside('button',T('Vai alla mappa • ','Show map • ')+site(w.place),()=>{close();showMap.click();selectPlace(w.place)})
  }
  root.querySelector('canvas').after(box)
 }
 const prev=s.watches.filter(x=>x.day<s.day)
 if(prev.length){
  const list=add('details','')
  list.append(add('summary',T('Registro delle ronde','Watch log')))
  for(const x of prev.reverse())list.append(add('p',(x.day+1)+' • '+watchLog(x.who,x.place,x.result===3?577:x.result)))
 }
}
