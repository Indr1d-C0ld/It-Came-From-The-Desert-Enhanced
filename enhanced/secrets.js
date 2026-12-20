// One disputed account per act. No localized strings enter the replay.
function caseDay(s){
 const files=s.cases??=[],act=chapter(s)
 if(s.day%5===0){
  const n=Math.imul(s.seed+211*act+83,2654435761)>>>0
  const kind=act===1?1:((s.seed%2)^(act===2?1:0))*2
  const a=[1,0,4][kind]
  const choices=s.ties.pairs.filter(p=>p.a===a||p.b===a)
  const p=choices.sort((x,y)=>x.value-y.value||((x.a+x.b+n)%5)-((y.a+y.b+n)%5))[0]
  const b=p.a===a?p.b:p.a
  const place=[[21,31,12],[20,27,24],[13,14,15]][kind][(n>>>10)%3]
  files.push({kind,a,b,place,truth:kind===1?null:(n>>>22)%2,deadline:s.day+3})
 }
 if(s.day===6){
  const x=Math.imul(s.seed+191,0x9e3779b1)>>>16
  files[1].truth=x%5000<2500?0:1
 }
}
function caseOrders(s){
 const f=s.cases.at(-1)
 if(!valleyReady(s)||f.end||f.truth==null)return []
 const ids=[],minutes=300-Math.round(60*valleyTime(s))
 if(minutes>=30){
  ids.push(661,662)
  if(!f.proof&&f.kind===1&&s.neptune?.found)ids.push(664)
 }
 if(minutes>=60){
  if(f.proof)ids.push(663)
  else if(s.place===f.place)ids.push(660)
 }
 return ids
}
function caseFinish(s,f,mode,choice){
 const p=tie(s,f.a,f.b),ok=choice===f.truth
 const publicCall=mode===661||mode===662
 const change=publicCall||!ok?-1:1
 const prev=p.value
 p.value=Math.max(-2,Math.min(2,p.value+change))
 if(publicCall){
  const ally=choice?f.b:f.a
  s.trust[ally]=Math.min(4,s.trust[ally]+1)
 }
 const before=[s.ammo,s.valley?.stock||0,s.blocks[2]][f.kind]
 if(ok){
  if(f.kind===0)s.ammo=Math.min(4,s.ammo+1)
  if(f.kind===1){const v=valleyLedger(s);v.stock=Math.min(6,v.stock+2)}
  if(f.kind===2)s.blocks[2]=Math.min(4,s.blocks[2]+1)
 }
 const gain=[s.ammo,s.valley?.stock||0,s.blocks[2]][f.kind]-before
 f.end={mode,choice,ok,day:s.day,gain,delta:p.value-prev}
 event(s,'case',chapter(s),mode)
}
function caseMove(s,id){
 if(!caseOrders(s).includes(id))return false
 const f=s.cases.at(-1),v=valleyLedger(s),until=roadNow(s)+([660,663].includes(id)?60:30)
 kbugTick(s,(until-1)/60)
 v.spent=(until-s.hour*60)/60
 s.log.push(id)
 if(id===660||id===664){
  f.proof=id
  event(s,'case',chapter(s),id)
 }else caseFinish(s,f,id,id===663?f.truth:id-661)
 kbugTick(s,until/60)
 return true
}
function caseNight(s){
 const f=s.cases.at(-1)
 if(f.end||f.truth==null)return
 const p=tie(s,f.a,f.b)
 if(s.day===f.deadline-1&&!f.proof&&p.value>0&&!s.colony.held.includes(f.place)){
  f.proof=665
  event(s,'case',chapter(s),665)
 }
 if(s.day!==f.deadline)return
 const score=i=>s.trust[i]+s.watches.filter(w=>w.who===i&&w.result===1).length
 const choice=f.proof?f.truth:Number(score(f.b)>score(f.a))
 caseFinish(s,f,666,choice)
}
function caseStory(f){
 return [
  [
   T('Volo senza luci','Flight without lights'),
   T('Un motore ha sorvolato il deserto a fari spenti. Dal deposito manca una cassa di detonatori.','An engine passed over the desert in the dark. A crate of detonators is missing.'),
   T('«Ho riconosciuto il motore. Cercate sotto la pista.»','“I know that engine. Look under the runway.”'),
   T('«Quel rumore veniva da un camion. Fermate il convoglio.»','“That was a truck. Stop the convoy.”'),
   [T('Una foto mostra una cassa col paracadute fra i paletti della pista.','A photo shows a crate and parachute among the runway markers.'),T('Nella copia del manifesto di carico compare la targa del camion.','The duplicate cargo manifest lists the truck’s plate.')],
   [T('I detonatori sono sotto la passerella della pista.','The detonators are under the runway walkway.'),T('Il camion nasconde la cassa sotto un telo.','The crate is under a tarp on the truck.')],
   T('Al tramonto resta solo polvere. I detonatori sono spariti.','Only dust remains at sunset. The detonators are gone.')
  ],[
   T('Il messaggio di Jackie','Jackie’s message'),
   T('Due versioni dello stesso messaggio arrivano a KBUG. Qualcuno ha tagliato il nastro. Dove sono i ricambi nascosti da Jackie?','KBUG receives two versions of the same message. Someone spliced the tape. Where did Jackie hide the spare parts?'),
   T('«Sento il vecchio argano. La cassetta è alla cava.»','“I hear the old winch. The box is at the quarry.”'),
   T('«È la carrucola del sipario. Guardate dietro il palco di Nettuno.»','“It’s the curtain pulley. Look behind the Neptune stage.”'),
   [T('Sul nastro originale Jackie conta i vagoncini carichi di pietra.','On the uncut tape Jackie counts the loaded stone carts.'),T('In fondo al nastro si sente il pubblico chiedere il bis.','At the end of the tape the audience calls for an encore.')],
   [T('La cassetta riappare fra i vagoncini della cava.','The box turns up among the quarry carts.'),T('Dietro il sipario c’è una cassetta con le iniziali di Jackie.','A box with Jackie’s initials lies behind the curtain.')],
   T('Quando arriva la squadra, della cassetta resta il lucchetto.','When the crew arrives, only the padlock remains.')
  ],[
   T('Il pozzo di mezzanotte','The midnight well'),
   T('Ogni notte la pressione cala. Qualcuno ha cancellato una riga dal registro delle pompe.','Water pressure drops every night. Someone erased a line from the pump log.'),
   T('«Una crepa nel collettore. Chiudete la valvola est.»','“A cracked main. Shut the east valve.”'),
   T('«È una derivazione abusiva. Staccate il tubo a ovest.»','“An illegal tap. Disconnect the west pipe.”'),
   [T('Il colorante riemerge dal terreno a est del collettore.','The dye seeps up east of the main.'),T('Il contatore a ovest gira anche con la pompa spenta.','The west meter spins even with the pump off.')],
   [T('La squadra salda la crepa prima che ceda il collettore.','The crew welds the crack before the main bursts.'),T('Tagliata la derivazione, le cisterne tornano a riempirsi.','With the tap cut off, the tanks start filling again.')],
   T('La squadra perde la notte sul lato sbagliato della condotta.','The crew wastes the night on the wrong side of the pipeline.')
  ]
 ][f.kind]
}
function caseLog(s,index,id){
 const f=s.cases[index],t=caseStory(f)
 if([660,664,665].includes(id))return t[0]+' • '+t[4][f.truth]
 return t[0]+' • '+(f.end.ok?t[5][f.truth]:t[6])
}
function casePanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Voci nella polvere','Voices in the Dust')
 const f=s.cases.at(-1)
 if(!aiming&&(valleyReady(s)||s.phase)){
  button(T('Voci nella polvere','Voices in the Dust'),f.end?T('Archivio KBUG','KBUG archive'):caseStory(f)[0],()=>openCase(),true)
  if(!f.end)$('nav').prepend($('nav').lastChild)
 }
 if(s.phase===3){
  const n=s.cases.filter(f=>f.end.ok).length
  const p=document.createElement('p')
  p.textContent=T('Nastri KBUG • ','KBUG tapes • ')+n+T('/3 piste confermate. ','/3 leads confirmed. ')+s.cases.map(f=>caseStory(f)[0]+(f.end.ok?' ✓':' ×')).join(' • ')
  $('#line').append(p)
 }
}
function caseTape(c,f){
 c.width=320;c.height=124
 const g=c.getContext('2d'),bg=backs[placeTable[f.place].bg],raw=atob(bg.data)
 const buf=g.createImageData(320,96)
 for(let i=0;i<320*96;i++){
  const n=3*raw.charCodeAt(320*47+i)
  buf.data.set([bg.palette[n],bg.palette[n+1],bg.palette[n+2],255],4*i)
 }
 g.putImageData(buf,0,0)
 const box=(x,y,w,h,ink)=>{g.fillStyle=ink;g.fillRect(x,y,w,h)}
 const ink='#170f1d',rim='#d69b60',light='#ffdf98'
 box(0,96,320,28,ink);box(0,96,320,1,rim)
 g.font='bold 8px monospace'
 g.fillStyle=light;g.fillText('KBUG   570 AM',9,113)
 const spin=ms=>{
  if(!c.isConnected)return
  const t=Math.floor(ms/100)
  for(const [x,sign] of [[90,1],[230,1]]){
   for(let y=-10;y<=10;y++)for(let u=-10;u<=10;u++){
    const d=Math.hypot(u,y),a=Math.atan2(y,u)+sign*t*.11
    if(d<=10)box(x+u,110+y,1,1,d>9?rim:d<2?light:d>3&&d<8&&Math.cos(a*3)>.15?ink:'#945841')
   }
  }
  for(let i=0;i<38;i++){
   const h=Math.round(3+5*Math.abs(Math.sin(.3*t+i*.25)*Math.sin(i*.72+t*.36)))
   box(104+i*3,101,2,20,ink)
   box(104+i*3,111-h,2,h*2,i>31?'#ed804e':'#8cede0')
  }
  box(248,105,6,6,t%10<7?'#fc5b36':'#823334')
  g.fillStyle=light;g.fillText('ARCHIVE',260,112)
  if(moving&&!f.end)setTimeout(()=>requestAnimationFrame(spin),92)
 }
 spin(0)
}
function openCase(index=state.cases.length-1){
 if(aiming||portal.open)return
 const s=state,f=s.cases[index],t=caseStory(f),ids=f.end||index!==s.cases.length-1?[]:caseOrders(s)
 const page=document.createElement('section')
 page.style.cssText='max-width:950px;padding:14px;margin:auto;color:#ffe1a5;font:15px/1.45 monospace'
 function add(parent,tag,txt,fn){
  const el=document.createElement(tag);el.textContent=txt
  if(fn)el.onclick=fn
  parent.append(el);return el
 }
 const close=()=>{portal.close();portal.replaceChildren()}
 const order=id=>{close();act(id);openCase(index)}
 const head=add(page,'header','')
 add(head,'strong','KBUG   /   '+T('NASTRO ','TAPE ')+(index+1)+'   •   '+t[0])
 add(head,'button',T('Chiudi','Close'),close)
 const grid=add(page,'div','')
 grid.style.cssText='display:flex;flex-wrap:wrap;gap:14px;margin:12px 0'
 const left=add(grid,'div',''),right=add(grid,'div','')
 left.style.cssText=right.style.cssText='flex:1 1 320px;min-width:0'
 const tape=add(left,'canvas','')
 tape.style.cssText='width:100%;height:auto;image-rendering:pixelated'
 add(left,'strong',T('Luogo della prova • ','Evidence site • ')+site(f.place))
 add(left,'p',t[1])
 if(f.proof){
  add(left,'strong',f.proof===667?T('Prova dal nastro precedente','Evidence from previous tape'):f.proof===665?T('Indagine congiunta','Joint investigation'):f.proof===664?T('Jackie conferma','Jackie confirms'):T('Prova raccolta','Evidence found')).style.color='#8ce7c7'
  if(f.proof===667)add(left,'p',echoLink(s,index-1))
  add(left,'p',t[4][f.truth])
 }
 if(f.truth==null)add(right,'p',T('Il secondo nastro arriverà all’alba del giorno 7.','The second tape will arrive at dawn on day 7.'))
 else for(const [i,who] of [f.a,f.b].entries()){
  const row=add(right,'div','')
  row.style.cssText='display:flex;gap:12px;align-items:center;background:#291c25;border:1px solid #845139;padding:9px;margin-bottom:9px'
  const c=add(row,'canvas','');portrait(c,people[who])
  c.style.cssText='width:65px;height:80px;object-fit:contain;image-rendering:pixelated'
  const text=add(row,'div','')
  add(text,'strong',namesCast[who]).style.color='#8ce7c7'
  add(text,'div',t[2+i])
  if(ids.includes(661+i))add(text,'button',T('Dai ragione a ','Back ')+namesCast[who]+T(' • 30 min',' • 30 min'),()=>order(661+i))
 }
 if(f.end){
  const r=f.end
  add(right,'strong',T('Giorno ','Day ')+(r.day+1)+' • '+(r.mode===666?T('Decisione autonoma','Independent decision'):r.mode===663?T('Accordo privato','Private agreement'):T('In onda','On air')))
  if(!r.ok)add(right,'p',t[4][f.truth])
  add(right,'p',T('Pista seguita • ','Lead followed • ')+namesCast[r.choice?f.b:f.a]+' • '+(r.ok?t[5][f.truth]:t[6]))
  add(right,'p',T('Intesa ','Rapport ')+(r.delta>0?'+':'')+r.delta+' • '+T(['Cariche','Ricambi','Acquedotto'],['Charges','Parts','Waterworks'])[f.kind]+' +'+r.gain)
 }else if(f.truth!=null){
  const bond=tie(s,f.a,f.b).value
  add(right,'strong',T('Intesa attuale • ','Current rapport • ')+(bond>0?'+':'')+bond)
  add(right,'p',T('In onda • fiducia +1 al testimone, intesa −1 fra i due. In privato • intesa +1 con la prova.','On air • witness trust +1, pair rapport −1. In private • rapport +1 with evidence.'))
  if(!f.proof&&valleyReady(s))add(left,'button',T('Sulla mappa','Show on map')+' • '+roadDuration(roadRoute(s,f.place).minutes)+T(' + 1 h di ricerca',' + 1 h search'),()=>{close();showMap.click();selectPlace(f.place)})
  for(const [id,label] of [[660,T('Cerca la prova • 1 h','Find evidence • 1 h')],[664,T('Chiedi a Jackie • 30 min','Ask Jackie • 30 min')],[663,T('Riuniscili in privato • 1 h','Meet in private • 1 h')]])if(ids.includes(id))add(left,'button',label,()=>order(id))
  if(!f.proof&&s.colony.held.includes(f.place))add(left,'p',T('Occupato. Puoi ancora verificare di persona.','Occupied. You can still investigate in person.'))
  add(page,'p',T('Se aspetti, decidono loro alle 21 del giorno ','If you wait, they decide at 21:00 on day ')+(f.deadline+1)+T('. Con intesa positiva possono cercare la prova la sera prima, se la zona è libera.','. With positive rapport they can search the night before if the area is free.'))
 }
 if(typeof openEcho==="function"&&f.end)add(page,"button",T("Segui le conseguenze","Follow the trail"),()=>{close();openEcho()})
 if(s.cases.length>1)s.cases.forEach((v,j)=>{if(j!==index)add(page,'button',caseStory(v)[0]+(v.end?T(' • archivio',' • archive'):T(' • in corso',' • active')),()=>{close();openCase(j)})})
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0;caseTape(tape,f)
}
