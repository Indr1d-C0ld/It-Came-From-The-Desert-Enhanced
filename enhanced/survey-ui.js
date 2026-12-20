function surveyLog(s,index,who,ready){
 return site(surveySites(s.seed)[index])+' • '+(who<0?T('Rilievo sul posto','Field survey'):namesCast[who]+(ready?T(' ha trasmesso il rilievo',' sent the survey'):T(' in ricognizione • fiducia −1',' scouting • trust −1')))
}
function surveyMap(s,id,line,e){
 const i=surveySites(s.seed).indexOf(id)
 if(i<0)return
 const ready=s.survey?.seen[i],pending=s.survey?.pending
 line('strong',T('Rilievo • ','Survey • ')+(i<4?T('Ingresso','Entrance'):T('Camera della regina','Queen’s chamber')))
 if(ready){line('small',T('Tracciato acquisito • radar esteso','Route surveyed • wide radar'));return}
 if(pending?.index===i){line('small',namesCast[pending.who]+T(' • rapporto alle 21',' • report at 21:00'));return}
 const options=surveyAvailable(s)
 for(const code of [580+i,590+i])if(options.includes(code)){
  const b=document.createElement('button')
  b.dataset.action=code
  b.textContent=code<590?T('Rileva • 30 min','Survey • 30 min'):T('Invia ','Send ')+namesCast[surveyScout(s)]+T(' • fiducia −1',' • trust −1')
  b.onclick=()=>{if(decide(s,code)){play('click');draw();selectPlace(id)}}
  e.append(b)
 }
}
function surveyPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Le bocche del deserto','Mouths of the Desert')
 if(s.phase===3&&s.finalRoute!=null){
  const sites=surveySites(s.seed),p=document.createElement('p')
  p.textContent=T('Percorso sotterraneo • ','Underground route • ')+surveyPlan(s,s.finalRoute).route.map(i=>site(sites[i])).join(' → ')
  $('#line').append(p)
 }
 if(s.phase===2)$('#brief').textContent+=T(' Scegli un ingresso e una camera. I rilievi estendono il radar.',' Pick an entrance and a chamber. Surveys extend radar coverage.')
 if(!aiming&&valleyReady(s))button(T('Esplora il sottosuolo','Survey the tunnels'),(s.survey?.seen.filter(Boolean).length||0)+T('/6 rilievi','/6 surveys'),openSurvey,true)
}
function surveyChart(canvas,i,seen,signal){
 const g=canvas.getContext('2d',{alpha:false}),m=shaftMaps[i]
 const raw=atob(m.nav),buf=g.createImageData(400,250)
 const c=['180f22','23162a','402033','764035','af6244','d99966','194552','256372','47958d','78c8a9'].map(h=>h.match(/../g).map(s=>parseInt(s,16)))
 function open(k){return raw.charCodeAt(k>>3)>>(7-(k&7))&1}
 for(let y=0;y<250;y++)for(let x=0;x<400;x++){
  const n=Math.floor(y*4/3)*400+x,v=open(n),noise=(x*71+y*39+(x^y)*11)%7
  const rim=open(n-1)!==v||open(n-400)!==v
  const j=v?(rim?9:noise<2?7:6):rim?4:noise<2?1:0
  buf.data.set([...c[j],255],(y*400+x)*4)
 }
 g.putImageData(buf,0,0)
 const point=(k,r,color)=>{g.fillStyle=color;g.fillRect(k%400-r,Math.floor(k/400*.75)-r,2*r+1,2*r+1)}
 if(seen)for(const k of m.trail)point(k,1,'#ffb560')
 const start=m.points[0],goal=m.points[1]
 point(start,5,'#0e0b17');point(start,3,'#9bffe6')
 point(goal,5,'#0e0b17');point(goal,3,'#ff9b46')
 if(seen){point(signal,5,'#291227');point(signal,3,'#ff83b6')}
 const still=g.getImageData(0,0,400,250)
 return time=>{
  g.putImageData(still,0,0)
  const k=seen?m.trail[Math.floor(time/8)%m.trail.length]:start
  point(k,2,'#fffada')
  const r=6+Math.floor(time/115)%9
  g.strokeStyle='#acdca0';g.strokeRect(k%400-r+.5,Math.floor(k/400*.75)-r+.5,2*r,2*r)
 }
}
function openSurvey(){
 const s=state,final=s.phase===2
 if(portal.open||aiming||!final&&!valleyReady(s))return
 const sites=surveySites(s.seed),score=surveyScore(s)
 const choice=[s.seed%4,4+Math.floor(s.seed/4)%2]
 const root=document.createElement('div')
 root.id='survey'
 root.innerHTML='<style>#survey{max-width:970px;margin:auto;padding:10px;color:#ffe1a5;font:15px/1.35 monospace}#survey header,#survey footer{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap}#survey h2{color:#8ae3cc;font:700 16px monospace;margin:5px 0}#survey .grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}#survey .slot{min-width:0;background:#23182a;border:1px solid #815046;padding:6px}#survey .slot.picked{border-color:#80ffcd;box-shadow:inset 0 0 0 1px #80ffcd}#survey canvas{display:block;width:100%;max-height:16svh;object-fit:contain;height:auto;image-rendering:pixelated;margin-bottom:6px}#survey .slot button{display:block;width:100%;margin-top:5px;padding:6px;font-size:14px}#survey small{display:block;letter-spacing:0;line-height:1.4;margin-top:3px}#survey #goBelow{background:#ffbf78;color:#1c1020}#survey footer{margin-top:6px;background:#110d18;padding:4px 0}#survey .wide{grid-column:span 2;align-self:center}#survey p{margin:8px 0}@media(max-width:680px){#survey .grid{grid-template-columns:repeat(2,minmax(0,1fr))}#survey{padding:10px;font-size:14px}#survey header{position:sticky;top:0;background:#110d18;z-index:2}}</style>'
 function add(parent,tag,txt,cls){
  const e=document.createElement(tag);if(txt)e.textContent=txt;if(cls)e.className=cls;parent.append(e);return e
 }
 function btn(parent,id,txt,fn){
  const b=add(parent,'button',txt);b.id=id;b.onclick=fn;return b
 }
 function close(){portal.close();portal.replaceChildren()}
 const header=add(root,'header')
 add(header,'strong',T('SERVIZIO GEOLOGICO • LIZARD BREATH','GEOLOGICAL SURVEY • LIZARD BREATH'))
 btn(header,'closeSurvey',T('Chiudi','Close'),close)
 add(root,'p',final?T('Scegli un ingresso e una camera. Il radar delle gallerie esplorate mostra tutte le formiche.','Choose an entrance and a chamber. Surveyed tunnels show every ant on radar.'):T('Tutte le vie restano accessibili. Rileva sul posto in 30 minuti o invia un contatto entro le 16. Un incarico al giorno costa 1 fiducia. Rapporto alle 21.','All routes stay open. Survey on site in 30 minutes or send a contact by 16:00. One assignment per day costs 1 trust. Report at 21:00.'))
 const slots=[],frames=[]
 for(let floor=0;floor<2;floor++){
  add(root,'h2',floor?T('02 / Camera della regina','02 / Queen’s chamber'):T('01 / Ingresso','01 / Entrance'))
  const row=add(root,'div','','grid')
  for(let i=floor?4:0;i<(floor?6:4);i++){
   const m=shaftMaps[i],seen=!!s.survey?.seen[i],pending=s.survey?.pending
   const slot=add(row,'div','','slot');slots.push(slot)
   const canvas=add(slot,'canvas');canvas.width=400;canvas.height=250
   const support=s.threads?s.threads.filter(t=>t.helped).length:0
   const detour=m.sites[(Math.floor(s.seed/8)+support)%m.sites.length]
   frames.push(surveyChart(canvas,i,seen,detour.pos))
   add(slot,'strong',site(sites[i]))
   const n=surveyEncounter(s.seed,i,score.divisor)
   add(slot,'small',seen?m.trail.length+T(' passi • ',' steps • ')+n+T(' formiche',' ants'):pending?.index===i?namesCast[pending.who]+T(' • ore 21',' • 21:00'):T('Rilievo mancante','Unsurveyed'))
   if(seen)add(slot,'small',(floor?T('Radio','Radio'):T('Minatore','Miner'))+' +'+detour.cost+T(' passi',' steps')).style.color='#ff9ec3'
   if(final)btn(slot,'shaft'+i,T('Scegli','Choose'),()=>{choice[floor]=i;mark()})
   else{
    btn(slot,'locate'+i,T('Sulla mappa','Show on map'),()=>{close();showMap.click();selectPlace(sites[i])})
    if(surveyAvailable(s).includes(590+i)){
     btn(slot,'send'+i,T('Invia ','Send ')+namesCast[surveyScout(s)],()=>{if(decide(s,590+i)){close();draw();openSurvey()}})
    }
   }
  }
  if(floor){
   const info=add(row,'div','','wide')
   add(info,'h2',T('Difesa della valle • ','Valley defence • ')+score.total)
   add(info,'p',T('Pattuglie ','Patrols ')+score.patrol+T(' • Soccorsi ',' • Rescues ')+score.aid+T(' • Notti protette ',' • Safe nights ')+score.watch)
   add(info,'p',T('Probabilità di rinforzo per punto libero • 1 su ','Reinforcement chance per open slot • 1 in ')+score.divisor)
   add(info,'small',T('Ogni 50 punti riducono la probabilità. I conteggi iniziali possono cambiare fino alla discesa.','Every 50 points reduce the odds. Initial counts can change until the descent.'))
  }
 }
 const footer=add(root,'footer'),label=add(footer,'strong')
 function mark(){
  slots.forEach((slot,i)=>{
   const selected=choice.includes(i)
   slot.classList.toggle('picked',selected)
   slot.querySelector('button').setAttribute('aria-pressed',String(selected))
  })
  label.textContent=choice.map(i=>site(sites[i])).join(' → ')
 }
 if(final){
  mark()
  btn(footer,'goBelow',T('Scendi nel nido','Enter the nest'),()=>{close();launchExpedition(surveyPlan(s,choice[0]+4*(choice[1]-4)))})
 }else add(footer,'small',T('Il radar esteso segue i bersagli anche oltre la tua visuale.','Wide radar tracks targets beyond your line of sight.'))
 portal.replaceChildren(root);portal.showModal();portal.scrollTop=0
 let last=-100
 function loop(time){
  if(!root.isConnected)return
  if(time-last>=80){frames.forEach(f=>f(time));last=time}
  if(moving)requestAnimationFrame(loop)
 }
 loop(0)
}
