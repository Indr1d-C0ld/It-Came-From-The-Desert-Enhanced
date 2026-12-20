// The clock inside a shift is separate from the script's 09:00 and 15:00 appointments.
const valleyJobs={
 1:['Puntella il pozzo','Brace the shaft',0],2:['Apri il deposito','Open the magazine',3],3:['Ispeziona le impronte','Inspect the tracks',4],
 4:['Recupera dinamite','Recover dynamite',3],5:['Controlla i sismografi','Check seismographs',4],
 6:['Raduna i cavalli','Round up horses',0],7:['Recinta il pascolo','Fence the pasture',0],8:['Organizza i trasporti','Organize deliveries',0],
 12:['Ricarica i detonatori','Prime detonators',3],13:['Ripara la condotta','Patch the pipeline',2],14:['Riavvia i motori','Restart engines',2],15:['Spurga le valvole','Flush the valves',2],
 16:['Ascolta le rotaie','Listen to the rails',4],17:['Sonda il terreno','Probe the soil',4],18:['Analizza la cenere','Test ash',4],19:['Misura le vibrazioni','Measure tremors',4],
 20:['Recupera esplosivi','Recover explosives',3],21:['Aiuta Louie in pista','Help Louie on the runway',6],22:['Preleva una carica','Draw a charge',3],
 23:['Interpreta le carte','Read the cards',4],24:['Ospita Biff','Put Biff up',8],25:['Filtra le sorgenti','Filter spring water',2],26:['Assisti Wells','Assist Wells',9],27:['Organizza una ronda','Organize a watch',1],
 28:['Ripara il microfono di Dusty','Fix Dusty’s microphone',5],29:['Raccogli voci al banco','Listen for rumours',4],
 30:['Prepara un ricovero','Set up a shelter',1],31:['Tratta con Elmer','Trade with Elmer',3],32:['Aiuta Ken di pattuglia','Join Ken on patrol',7],33:['Spulcia gli archivi','Search the archives',4],34:['Distribuisci viveri','Distribute rations',1],
 35:['Rinforza le vetrine','Board up windows',1],36:['Evacua le famiglie','Evacuate families',1],37:['Sbarra il vicolo','Block the alley',1],38:['Riapri il dispensario','Reopen the clinic',1],39:['Esamina la pellicola','Examine the film',4]
}
function valleyTime(s){return s.valley?.slot===s.day*24+s.hour?s.valley.spent:0}
function valleyOpen(id,h){
 const {start,end}=placeTable[id]
 return start>end?h>=start||h<end:h>=start&&h<end
}
function valleyDistance(a,b,s){
 if(s?.roads)return roadCost(s,a,b)/60
 if(a===b)return 0
 const [x,y]=centre(a),[u,v]=centre(b)
 return Math.min(3,1+Math.floor(Math.hypot(x-u,y-v)/186))
}
function valleySpots(s){
 const x=Math.imul(s.seed+71*(chapter(s)+1),0x9e3779b1)>>>0
 return [0,1,2].map(j=>visibleSites[j*12+((x>>>(j*8))&255)%12])
}
function valleyReady(s){return !s.phase&&!admitted(s)&&!interruption(s)}
function valleyActs(s){
 if(!valleyReady(s))return []
 const place=s.place,v=s.valley,h=s.hour+valleyTime(s),left=5-valleyTime(s)
 if(left<=0)return []
 const ids=visibleSites.filter(i=>i!==place&&valleyDistance(place,i,s)<=left+1e-8).map(i=>500+i)
 if(left<1)return ids.concat(s.kbug?kbugChoices(s).filter(id=>id===550):[])
 const a=chapter(s),stock=v?.stock||0
 if(!s.colony?.held.includes(place)&&(!s.roads||place!==31||elmerOpen(s))&&s.kbug?.closed!==place&&valleyOpen(place,h)&&!v?.used.includes(a*100+place)){
  const kind=valleyJobs[place][2]
  if(left>=2&&(kind<3?s.blocks[kind]<4:kind===3?s.ammo<4:kind===4?!s.intel[a].includes(shift(s).clue):s.trust[kind-5]<4))ids.push(540)
  if(stock<6)ids.push(541)
 }
 if(stock>=2){
  if(v.base!==place)ids.push(542)
  if(s.ammo<4)ids.push(543)
  for(let i=0;i<3;i++)if(s.blocks[i]<4)ids.push(544+i)
 }
 if(s.kbug)ids.push(...kbugChoices(s))
 ids.push(547)
 return ids
}
function valleyLedger(s){
 const v=s.valley??={stock:0,base:0,used:[],seen:[s.place]},slot=s.day*24+s.hour
 if(v.slot!==slot){v.slot=slot;v.spent=0}
 return v
}
function valleyMove(s,id){
 if(id===548||id===549){
  if(admitted(s)||s.phase)return false
  if(id===548){
   const q=active(s)
   if(!q)return false
   if(q.path===null)q.path=2
   q.answer=2
   event(s,'valley',id,q.who)
  }else{
   if(!interruption(s))return false
   s.cuts.push({id:reelIndex(s),choice:2})
   s.days[chapter(s)*5+3].delta=0
   event(s,'valley',id)
  }
  s.log.push(id)
  return true
 }
 if(!valleyActs(s).includes(id))return false
 if(id===550){s.kbug.priority=1;s.log.push(id);event(s,'kbug',0,s.kbug.sites[1],s.kbug.crew);return true}
 const v=valleyLedger(s)
 const a=chapter(s),i=s.place
 let n=0,cost=1
 if(id<540)cost=valleyDistance(i,id-500,s)
 if(id===540)cost=2
 if(s.kbug)kbugTick(s,s.hour+v.spent+cost-(s.roads?1/60:1))
 if(id<540){
  s.place=id-500
  if(!v.seen.includes(s.place))v.seen.push(s.place)
 }else if(id===540||id===541){
  v.used.push(a*100+i)
  if(id===541){
   n=Math.min(6-v.stock,valleySpots(s).includes(i)?2:1);v.stock+=n
  }else{
   const k=valleyJobs[i][2]
   if(k<3)s.blocks[k]++
   else if(k===3)s.ammo++
   else if(k===4){n=shift(s).clue;s.intel[a].push(n)}
   else s.trust[k-5]++
  }
 }else if(id>=542&&id<=546){
  v.stock-=2
  if(id===542)v.base=i
  else if(id===543)s.ammo++
  else s.blocks[id-544]++
 }
 v.spent=s.roads?Math.round((v.spent+cost)*60)/60:v.spent+cost;s.log.push(id)
 if(id>=553&&id<=557){
  const who=id-553;s.kbug.met=who;s.trust[who]++
  event(s,'kbug',6,i,who);kbugTick(s,s.hour+v.spent);return true
 }
 if(id===551){kbugHelp(s);kbugTick(s,s.hour+v.spent);return true}
 s.events.push([s.day,s.hour+v.spent,'valley',id,s.place,n,a])
 if(s.kbug)kbugTick(s,s.hour+v.spent)
 return true
}
function valleyEffect(i){
 const k=valleyJobs[i][2]
 return k<3?area(k)+' +1':k===3?T('Cariche +1','Charges +1'):k===4?T('Pista di oggi','Today’s lead'):namesCast[k-5]+' +1'
}
function valleyLog(id,i,n,a){
 if(id===548)return namesCast[i]+T(' • Chiamata rifiutata.',' • Call declined.')
 if(id===549)return T('Radio spenta. Nessun nastro.','Radio off. No tape.')
 if(id<540)return T('Arrivo • ','Arrived • ')+site(i)
 if(id===540)return valleyJobs[i][it?0:1]+' • '+(valleyJobs[i][2]===4?T('Escluso ','Excluded ')+candidate(a,n):valleyEffect(i))
 if(id===541)return site(i)+T(' • Ricambi +',' • Parts +')+n
 if(id===542)return T('Nuova base • ','New base • ')+site(i)
 if(id===547)return T('Aspetti un’ora a ','You wait an hour at ')+site(i)
 return id===543?T('Cariche +1','Charges +1'):area(id-544)+' +1'
}
function valleyPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Valle libera','Open Valley')
 if(s.phase===3&&s.valley){
  const p=document.createElement('p')
  p.textContent=T('Sul taccuino restano ','The notebook records ')+s.valley.seen.length+T(' luoghi visitati su 36.',' places visited out of 36.')
  $('#line').append(p)
 }
 if(!aiming&&!admitted(s)&&!s.phase){
  if(active(s))button(T('Riaggancia','Hang up'),T('Rinuncia al favore','Forfeit the favour'),()=>act(548))
  if(interruption(s))button(T('Spegni la radio','Switch off the radio'),T('Nessun nastro • raid invariato','No tape • raid unchanged'),()=>act(549))
 }
 if(!valleyReady(s)||aiming)return
 const h=s.hour+valleyTime(s)
 if(s.roads&&s.day===8&&!s.elmer&&h<=17){
  button(T('Cerca Elmer','Find Elmer'),T('Cono sudoccidentale • entro le 18','SW cone • by 18:00'),()=>{showMap.click();selectPlace(18)},true)
 }
 $('#limit').textContent=(s.roads?roadClock(h):String(h).padStart(2,'0')+':00')+' • '+T('ATTO ','ACT ')+(chapter(s)+1)
 $('#hint').textContent+=T(' • Esplora prima di chiudere il turno. Puoi usare fino a 5 ore per turno. L’azione principale occupa il tempo rimasto.',' • Explore before ending your shift. You have up to 5 hours per shift. The main action takes the remaining time.')
 button(T('Esplora la valle','Explore the valley'),(s.roads?roadDuration(Math.round((5-valleyTime(s))*60)):(5-valleyTime(s))+' h')+T(' libere • Ricambi ',' free • Parts ')+(s.valley?.stock||0),()=>showMap.click(),true)
 $('nav').prepend($('nav').lastChild)
}
function valleyMap(id){
 if(state.roads)roadFrame++
 const s=state
 if($('#field')){$('#field').hidden=!valleyReady(s);$('#vista').hidden=!valleyReady(s)}
 if(!valleyReady(s))return
 if(!$('#field')){
  const e=document.createElement('section');e.id='field'
  $('#chart select').after(e)
  const strip=document.createElement('div')
  strip.id='valley-strip';mapCanvas.before(strip);strip.append(mapCanvas)
  const preview=document.createElement('canvas')
  preview.id='vista';preview.width=320;preview.height=200;strip.append(preview)
  const style=document.createElement('style')
  style.textContent='#chart{width:min(97vw,900px)}#chart canvas{max-height:40svh;width:min(100%,64svh);height:auto;image-rendering:pixelated}#field{padding:10px 0;color:#ffdd9e}#field button{font-size:14px;padding:7px;margin:3px 4px 2px 0;border-color:#a67555}#field strong{color:#92e9ce}#field small{display:block;letter-spacing:0;margin:4px 0}#field button.trip{background:#71352d;color:#ffe9bb}#field button:disabled{opacity:.6}#chart select{max-width:100%;min-width:0}#chart .row{flex-wrap:wrap}#chart p{margin:4px 0}#field output{display:block;color:#ffb879}#chart h2{font-size:18px}'
  style.textContent+='#valley-strip{display:grid;grid-template-columns:1fr 1fr;gap:12px;align-items:center;margin:10px auto}#valley-strip canvas{width:100%;margin:0;height:auto;max-height:none}#valley-strip #vista{cursor:default;border:1px solid #8e5745}@media(max-width:680px){#valley-strip{display:block}#valley-strip #vista{display:none}}'
  document.head.append(style)
 }
 const e=$('#field'),allowed=valleyActs(s).concat(s.cases?caseOrders(s):[]),v=s.valley,stock=v?.stock||0,h=s.hour+valleyTime(s),left=5-valleyTime(s)
 const vista=$('#vista'),g=vista.getContext('2d'),img=g.createImageData(320,200)
 const bg=backs[placeTable[id].bg],raw=atob(bg.data)
 for(let i=0;i<64000;i++){
  const off=raw.charCodeAt(i)*3
  for(let c=0;c<3;c++)img.data[4*i+c]=bg.palette[off+c]
  img.data[4*i+3]=255
 }
 g.putImageData(img,0,0);vista.setAttribute('aria-label',site(id))
 const cost=valleyDistance(s.place,id,s),here=id===s.place,spots=valleySpots(s),used=v?.used.includes(chapter(s)*100+id)
 const open=valleyOpen(id,h+cost),j=valleyJobs[id]
 const [x,y]=centre(s.place),[u,w]=centre(id)
 pen.save()
 pen.strokeStyle='#fff4a8';pen.lineWidth=2;pen.setLineDash([6,5]);pen.beginPath();pen.moveTo(x,y);pen.lineTo(u,w);pen.stroke()
 for(const i of visibleSites){
  const [a,b]=centre(i)
  pen.fillStyle='#160f20';pen.fillRect(a-3,b-3,7,7)
  pen.fillStyle=spots.includes(i)?'#ffcd46':v?.seen.includes(i)?'#7bdaba':'#fbdfb7';pen.fillRect(a-2,b-2,5,5)
 }
 pen.fillStyle='#0d1324';pen.fillRect(x-6,y-6,13,13);pen.fillStyle='#51ffc9';pen.fillRect(x-4,y-4,9,9)
 pen.restore()
 $('#chart h2').textContent=T('Giorno ','Day ')+(s.day+1)+' • '+(s.roads?roadClock(h):h+':00')+' • '+site(s.place)
 e.replaceChildren()
 function line(tag,txt){const el=document.createElement(tag);el.textContent=txt;e.append(el)}
 function action(code,txt){
  const b=document.createElement('button');b.textContent=txt;b.dataset.action=code
  b.disabled=!allowed.includes(code)&&!(s.roads&&(code>=601?roadRoute(s,id).minutes<=Math.round(left*60):roadExtra(s).includes(code)));if(!b.disabled&&code<=541)b.className='trip'
  b.onclick=()=>{
   const from=s.place,via=code>=601&&code<=639?roadRoute(s,id).via:0
   if(!decide(s,code))return
   play('click');draw();selectPlace(s.place)
   if(s.roads)roadAnimate(s,from,via)
  }
  e.append(b)
 }
 line('strong',(s.roads?roadDuration(Math.round(left*60)):left+' h')+T(' libere',' free')+T(' • Ricambi ',' • Parts ')+stock+'/6 • '+(v?.seen.length||1)+'/36'+(v?.base?T(' • Base a ',' • Base at ')+site(v.base):''))
 line('small',T('Una sola scelta per luogo e per atto. Ultima ora riservata al turno principale.','One job or search per site per act. Last hour reserved for the main turn.'))
 if(s.town)townMap(s,id,line,e)
 if(typeof echoMap==="function")echoMap(s,id,line,e)
 if(s.cases&&s.cases.at(-1).place===id){
  const f=s.cases.at(-1)
  line('strong',caseStory(f)[0])
  if(caseOrders(s).includes(660))action(660,T('Cerca la prova • 1 h','Find evidence • 1 h'))
  if(f.proof)line('small',caseStory(f)[4][f.truth])
  const reel=document.createElement('button')
  reel.textContent=T('Apri il nastro','Open tape')
  reel.onclick=()=>{chart.close();openCase()}
  e.append(reel)
 }
 if(s.colony)colonyMap(s,id,line,e)
 if(s.kbug)kbugMap(s,id,line,action,e)
 if(typeof surveyMap==='function')surveyMap(s,id,line,e)
 if(s.roads)roadMap(s,id,line,action,e)
 else if(!here)action(500+id,T('Vai • ','Travel • ')+cost+' h')
 if(s.colony?.held.includes(id))line("small",T("Lavori locali sospesi.","Local work suspended."))
 else if(s.roads&&id===31&&!elmerOpen(s))line('small',T('Officina mobile ancora disponibile.','Mobile workshop still available.'))
 else if(s.kbug?.closed===id)line('output',T('Chiuso oggi per i danni di ieri.','Closed today due to yesterday’s damage.'))
 else if(used)line('small',T('Luogo già sfruttato in questo atto.','Already used this act.'))
 else{
  const job=j[it?0:1]+' • '+valleyEffect(id)+' • 2 h',parts=T('Cerca ricambi +','Find parts +')+Math.min(6-stock,spots.includes(id)?2:1)+' • 1 h'
  if(!open)line('output',T('Chiuso all’ora di arrivo.','Closed at arrival time.'))
  if(here){action(540,job);action(541,parts)}
  else line('small',job+T(' oppure ',' or ')+parts)
 }
 if(here){
  action(547,T('Aspetta 1 h','Wait 1 h'))
  if(stock>=2){
   line('small',T('Officina mobile • 2 ricambi e 1 h per intervento','Mobile workshop • 2 parts and 1 h each'))
   action(542,T('Stabilisci la base qui','Make this your base'))
   action(543,T('Prepara una carica','Build a charge'))
   for(let i=0;i<3;i++)action(544+i,area(i)+' +1')
  }
 }
 if(!left)line('output',T('Chiudi la mappa e scegli l’azione principale.','Close the map and take your main action.'))
 const last=s.events.at(-1)
 if(['valley','road','kbug'].includes(last?.[2]))line('output',lineOf(last))
 line('small',T('Scorte doppie in giallo • Seleziona un deposito','Double supplies in yellow • Select a cache'))
 for(const i of spots){
  const b=document.createElement('button');b.textContent=site(i)+(v?.used.includes(chapter(s)*100+i)?' ✓':'');b.onclick=()=>selectPlace(i);e.append(b)
 }
 $('#chart p').textContent=site(id)+' • '+(placeTable[id].end>=25?T('Sempre aperto','Always open'):placeTable[id].start+':00 – '+placeTable[id].end+':00')
 if($('#go').children.length)$('#chart p').textContent+=T(' • Azioni del copione',' • Story actions')
 $('#chart select').setAttribute('aria-label',T('Scegli una destinazione','Choose a destination'))
}
