// The expedition maps, KBUG and the colony all use the same place IDs.
function colonyDay(s){
 const q=s.kbug,c=s.colony??={home:surveySites(s.seed)[s.seed%4],held:[],safe:{},history:[],bait:0}
 const origins=[c.home,...c.held]
 const agenda=(s.seed+Math.floor(s.day/3)+c.held.length)%3
 const aims=[[1,2,3,4,5,12,16,20,22],[6,7,8,13,14,15,25],[21,26,28,30,31,32,35,36,37,38]]
 const candidates=[]
 for(const p of Object.keys(placeTable).map(Number).filter(i=>placeTable[i].rect[2])){
  if(origins.includes(p)||q.closed===p||q.sites.includes(p)||c.safe[p]>s.day)continue
  const from=origins.reduce((a,b)=>journeyTable[a][p]<=journeyTable[b][p]?a:b)
  const minutes=journeyTable[from][p]
  const bias=patrolData.days[s.day].find(([id])=>id===p)?.[1]||0
  const noise=(Math.imul(s.seed+17*s.day+103*p,0x9e3779b1)>>>24)%46
  const score=noise-minutes+(bias?65:0)+(aims[agenda].includes(p)?55:0)+(from!==c.home?25:0)
  candidates.push({from,p,minutes,score,bias})
 }
 const top=candidates.sort((a,b)=>b.score-a.score)
 const bait=top.find(t=>t.p===c.bait)
 const {from,p,minutes,bias}=bait||top[0]
 const level=Math.min(40,(bias||10+chapter(s)*5)+Math.min(15,5*c.held.length))
 c.wave={day:s.day,from,p,minutes,level,agenda,bait:!!bait,missed:!!c.bait&&!bait,result:0}
 c.bait=0
 c.history.push(c.wave)
 return [[p,level]]
}
function colonyResolve(s){
 const c=s.colony,w=c.wave
 if(w.result)return
 w.result=s.kbug.watch.result===1?1:2
 if(w.result===1)c.safe[w.p]=s.day+3
 else c.held.push(w.p)
 s.events.push([s.day,18,'colony',w.p,w.result])
}
function colonyOrders(s){
 if(!valleyReady(s))return []
 const c=s.colony,p=s.place,free=300-Math.round(60*valleyTime(s))
 if(c.held.includes(p))return free>=120?[578]:[]
 if(s.day===14||free<30||c.bait||p===c.home||p===c.wave.p||s.kbug.sites.includes(p)||c.safe[p]>s.day+1||!visibleSites.includes(p))return []
 return [579]
}
function colonyMove(s,id){
 if(!colonyOrders(s).includes(id))return false
 const v=valleyLedger(s),c=s.colony,p=s.place,end=roadNow(s)+(id===578?120:30)
 kbugTick(s,(end-1)/60)
 v.spent=(end-s.hour*60)/60
 if(id===578){
  c.held.splice(c.held.indexOf(p),1)
  c.safe[p]=s.day+3
  if(p===c.wave.from&&!c.wave.result){
   c.wave.cut=true
   s.kbug.watch.need=Math.max(1,s.kbug.watch.need-5)
  }
 }else c.bait=p
 s.log.push(id)
 event(s,'colony',p,id)
 kbugTick(s,end/60)
 return true
}
function colonyLog(p,id){
 return site(p)+' • '+({
  1:T('Colonna respinta','Column repelled'),2:T('Occupazione. Lavori sospesi.','Overrun. Local work suspended.'),
  578:T('Gallerie sigillate. Zona liberata.','Tunnels sealed. Area liberated.'),
  579:T('Esca acustica pronta per domani.','Sound lure set for tomorrow.')
 })[id]
}
function colonyMap(s,id,line,e){
 const c=s.colony
 if(c.held.includes(id))line('output',T('Occupato • Sigilla le gallerie sul posto in 2 h.','Overrun • Seal the tunnels here in 2 h.'))
 else if(c.safe[id]>s.day)line('small',T('Protetto fino al giorno ','Protected through day ')+Math.min(15,c.safe[id]))
 if(c.held.includes(id)&&id===c.wave.from&&!c.wave.result)line('strong',T('Libera la base entro le 18 per ridurre di 5 la forza richiesta alla ronda.','Liberate this base by 18:00 to reduce required watch strength by 5.'))
 if(c.bait===id)line('strong',colonyLog(id,579))
 if(id!==s.place)return
 for(const code of colonyOrders(s)){
  const b=document.createElement('button')
  b.dataset.action=code
  b.textContent=code===578?T('Libera la zona • 2 h','Liberate area • 2 h'):T('Attira qui la colonna di domani • 30 min','Lure tomorrow’s column here • 30 min')
  b.onclick=()=>{if(decide(s,code)){play('click');draw();selectPlace(id)}}
  e.append(b)
 }
}
function colonyPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La lunga marcia','The Long March')
 if(!aiming&&valleyReady(s)){
  button(T('Segui la colonia','Track the colony'),site(s.colony.wave.p)+' • '+s.colony.held.length+T(' occupati',' occupied'),openColony,true)
  $('nav').prepend($('nav').lastChild)
 }
}
function openColony(){
 if(portal.open||aiming||!valleyReady(state))return
 const s=state,c=s.colony,w=c.wave
 const page=document.createElement('section')
 page.style.cssText='max-width:980px;padding:14px;color:#ffe1a5;font:15px/1.45 monospace'
 function add(parent,tag,txt,fn){
  const el=document.createElement(tag);el.textContent=txt
  if(fn)el.onclick=fn
  parent.append(el);return el
 }
 const head=add(page,'header','')
 add(head,'strong',T('SERVIZIO GEOLOGICO  /  GIORNO ','GEOLOGICAL SURVEY  /  DAY ')+(s.day+1)+'   •   '+roadClock(roadNow(s)/60))
 function close(){portal.close();portal.replaceChildren()}
 add(head,'button',T('Chiudi','Close'),close)
 const grid=add(page,'div','')
 grid.style.cssText='display:flex;flex-wrap:wrap;gap:14px;margin:12px auto;align-items:start'
 const map=add(grid,'canvas','')
 map.width=640;map.height=400
 map.style.cssText='width:100%;max-width:100%;flex:2 1 420px;min-width:0;height:auto;image-rendering:pixelated;cursor:crosshair'
 const g=map.getContext('2d')
 const panel=add(grid,'div','')
 panel.style.cssText='flex:1 1 228px;min-width:0'
 const h=add(panel,'strong',site(w.from)+' → '+site(w.p))
 h.style.color='#81efcc'
 const aim=T(['Miniere ed esplosivi','Acqua e bestiame','Vie di comunicazione'],['Mines and explosives','Water and livestock','Communications'])[w.agenda]
 add(panel,'p',w.bait?T('La colonna ha seguito il richiamo.','The column followed the lure.'):T('Priorità • ','Priority • ')+aim)
 if(w.missed)add(panel,'p',T('Esca coperta da una chiamata KBUG.','A KBUG call drowned out the lure.'))
 const a=s.kbug.watch
 add(panel,'p',w.result?colonyLog(w.p,w.result):'18:00 • '+(a.result===3?T('Nessuna ronda','No watch'):namesCast[a.who]+' • '+a.power+'/'+a.need))
 function go(p){close();showMap.click();selectPlace(p)}
 if(w.cut)add(panel,'p',T('Rifornimenti interrotti • soglia ridotta','Supply line cut • reduced threshold'))
 else if(!w.result&&c.held.includes(w.from)){
  add(panel,'p',T('Libera A entro le 18 per ridurre di 5 la forza richiesta a B.','Clear A by 18:00 to lower the requirement at B by 5.'))
  add(panel,'button',T('Intercetta alla base','Intercept at source'),()=>go(w.from))
 }
 add(panel,'button',T('Vai al bersaglio','View target'),()=>go(w.p))
 add(panel,'button',T('Radio KBUG','KBUG radio'),()=>{close();openKbug()})
 add(panel,'p',T('Occupati • ','Occupied • ')+c.held.length).style.color='#ff9478'
 for(const p of c.held)add(panel,'button',site(p),()=>go(p))
 add(panel,'p',T('Verde • protetti   /   Rosso • occupati   /   Giallo • bersaglio','Green • protected   /   Red • occupied   /   Gold • target'))
 if(c.bait)add(page,'strong',colonyLog(c.bait,579))
 add(page,'p',T('Seleziona un luogo. Sul posto puoi liberarlo in 2 h o piazzare un’esca in 30 min. Le emergenze KBUG hanno la precedenza sull’esca. Senza ronda il bersaglio cade alle 18.','Select a site. Once there, clear it in 2 h or set a lure in 30 min. KBUG emergencies take priority over lures. Unguarded targets fall at 18:00.'))
 const log=add(page,'details','')
 add(log,'summary',T('Tracce dei giorni precedenti','Previous trails'))
 for(const x of c.history.slice(0,-1).reverse())add(log,'p',(x.day+1)+' • '+site(x.from)+' → '+colonyLog(x.p,x.result))
 const [x,y]=centre(w.from),[u,v]=centre(w.p)
 const len=Math.hypot(u-x,v-y)||1
 map.onclick=e=>{
  const r=map.getBoundingClientRect()
  const dist=p=>{const [a,b]=centre(p);return Math.hypot(a-(e.clientX-r.left)*640/r.width,b-(e.clientY-r.top)*400/r.height)}
  const p=visibleSites.slice().sort((i,j)=>dist(i)-dist(j))[0]
  if(dist(p)<27)go(p)
 }
 function paint(t){
  if(!page.isConnected||!portal.open)return
  g.putImageData(topo,0,0)
  function marker(p,color,r){
   const [a,b]=centre(p)
   g.fillStyle='#130d20';g.fillRect(a-r-2,b-r-2,2*r+5,2*r+5)
   g.fillStyle=color;g.fillRect(a-r,b-r,2*r+1,2*r+1)
   if(r>4){g.fillStyle='#1a1121';g.fillRect(a-3,b-3,7,7)}
  }
  for(const p of visibleSites)marker(p,c.safe[p]>s.day?'#55ffc4':'#f1ba79',c.safe[p]>s.day?7:2)
  for(const p of c.held)marker(p,'#ff553b',8)
  marker(c.home,'#e392ff',8)
  if(c.bait)marker(c.bait,'#85dbff',7)
  const n=Math.floor(t/110)
  g.save();g.translate(x,y);g.rotate(Math.atan2(v-y,u-x))
  g.fillStyle='#211423';g.fillRect(0,-3,len,7)
  const count=Math.max(1,Math.min(w.cut?5:10,Math.floor((len-24)/15)))
  for(let i=0;i<count;i++){
   const k=Math.round(12+(len-24)*((i+(n%10)/10)/count)),step=(i+n)%2
   g.fillStyle='#ffe2a0'
   for(let j=-1;j<=1;j++){
    g.fillRect(k+j*3,-5+step,1,9)
    g.fillRect(k+j*3,step+3,1,2)
   }
   g.fillStyle='#200e1e';g.fillRect(k-6,-3,13,7)
   g.fillStyle='#fe6942';g.fillRect(k-5,-2,4,5);g.fillRect(k,-1,2,3);g.fillRect(k+3,-2,3,4)
  }
  g.restore()
  marker(w.p,w.result===1?'#55ffc4':w.result===2?'#ff553b':'#ffe34c',10)
  g.font='bold 15px monospace'
  for(const [p,sign] of [[w.from,'A'],[w.p,'B']]){
   const [a,b]=centre(p)
   g.fillStyle='#180f21';g.fillRect(a-8,b<38?b+13:b-33,17,18)
   g.fillStyle='#ffe097';g.fillText(sign,a-4,b<38?b+27:b-19)
  }
  if(moving&&!w.result)setTimeout(()=>requestAnimationFrame(paint),95)
 }
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0;paint(0)
}
