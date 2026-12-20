function townPhoto(canvas,i,where){
 const a=residents[i],ctx=canvas.getContext('2d',{alpha:false}),scene=placeTable[where&&!townActors[a.actor]?where:a.sites[0]].bg
 const actors=townActors[a.actor]?[townActors[a.actor]]:[]
 let layerKey=1,t=0
 /*ACTORS*/
 const bg=backs[scene],raw=atob(bg.data),img=ctx.createImageData(320,200)
 for(let j=0;j<64000;j++){
  const off=raw.charCodeAt(j)*3
  for(let k=0;k<3;k++)img.data[4*j+k]=bg.palette[off+k]
  img.data[4*j+3]=255
 }
 return ()=>{
  ctx.putImageData(img,0,0)
  if(actors.length)animateActor(0)
  t++
 }
}
function townText(i,n){return residents[i].text[2*n+(it?0:1)]}
function townLine(i,n){
 const name=residents[n.who]?.name
 return ({
  rescue:T('Ha risposto alla chiamata rimasta scoperta.','Answered an unattended emergency.'),
  flight:T('Ha abbandonato il lavoro per sfuggire alla colonia.','Fled the colony and left work behind.'),
  duty:T('Ha rinunciato ai propri piani per il servizio.','Set personal plans aside for duty.'),
  rest:T('Ha staccato il telefono per riposare.','Unplugged the phone to get some rest.'),
  work:T('Ha trovato tempo per il progetto personale.','Made time for a personal project.'),
  salvaged:T('Ha salvato gli appunti con ','Saved lab notes with ')+name,
  soot:T('Una notte a spalare cenere con ','Spent the night clearing ashes with ')+name,
  relay:T('Ha ricevuto una pista da ','Received a lead from ')+name,
  pact:T('Patto con ','Made a pact with ')+name,rift:T('Rottura con ','Fell out with ')+name,miss:T('Appuntamento mancato con ','Missed a meeting with ')+name,
  help:T('Ha dato una mano a ','Helped ')+name+' • '+(name?townText(n.who,0):''),
  received:T('Ha ricevuto aiuto da ','Got help from ')+name+'.',
  avoid:T('Ha cambiato strada per evitare ','Crossed the street to avoid ')+name+'.',
  clash:T('Ha cercato lo scontro con ','Picked a fight with ')+name+'.',
  argued:T('Discussione con ','Argument with ')+name+'.',
  done:townText(i,3),listen:T('Avete parlato a quattr’occhi.','You talked in private.'),
  secret:T('Ti ha confidato un segreto.','Shared a secret with you.'),
  betrayed:T('Hai tradito la sua fiducia parlando con ','You broke confidence by telling ')+name+'.',
  gossip:T('Hai riferito il segreto di ','You passed on a secret about ')+name+'.',
  aid:T('Hai lavorato al suo fianco.','You worked together.'),
  protect:T('Hai mantenuto la parola.','You kept your word.'),
  sent:T('Messaggio consegnato a ','Message delivered to ')+name+'.',
  letter:T('Ha letto il messaggio di ','Read the message from ')+name+'.',

 })[n.what]
}
function townNow(s,i){
 const r=s.town[i],l=r.leg,where=townWhere(s,i)
 if(!where)return T('In viaggio → ','Traveling → ')+site(l.to)+' • '+roadClock(l.end/60)
 return site(where)+(where===l.from&&l.to!==where&&roadNow(s)<l.start?' → '+site(l.to)+' • '+roadClock(l.start/60):'')
}
function townPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Le finestre di Lizard Breath','The Windows of Lizard Breath')
 if(!aiming){
  if(s.day||s.phase){
   button('Lizard Breath Star',T('Cronaca locale','Local news'),()=>townPaper(),true)
   $('nav').prepend($('nav').lastChild)
  }
  const n=s.town.filter((r,i)=>townWhere(s,i)===s.place).length
  button(T('Gente del posto','Townsfolk'),n+T(' qui • 38 abitanti',' here • 38 residents'),()=>openTown(),true)
  $('nav').prepend($('nav').lastChild)
 }
 if(typeof medals034==='function')medals034(s,button)
 if(s.phase===3){
  const p=document.createElement('p')
  p.textContent=T('Progetti portati a termine • ','Personal projects completed • ')+s.town.filter(r=>r.done!=null).length+'/38'
  $('#line').append(p)
 }
}
function townMap(s,id,line,e){
 const here=s.town.flatMap((r,i)=>townWhere(s,i)===id?[i]:[])
 for(const [i,r] of s.town.entries())if(r.done!=null&&residents[i].sites[0]===id)line('small',residents[i].name+' • '+townText(i,3))
 if(!here.length)return
 line('strong',T('Chi c’è adesso • ','Here now • '))
 for(const i of here){
  const b=document.createElement('button');b.textContent=residents[i].name
  b.onclick=()=>{chart.close();openTown(i)};e.append(b)
 }
}
function townMood(r){
 return T(['A pezzi','Inquietudine','Di malumore','Tranquillità','Di buon umore','Fiducia','Al settimo cielo'],['Shaken','Uneasy','Irritable','Calm','Cheerful','Hopeful','Elated'])[r.mood+3]
}
function townPurpose(s,i){
 const r=s.town[i],q=s.kbug
 if(i<5&&s.survey?.pending?.who===i)return T('In ricognizione','On survey duty')
 if(i===q.crew||i===q.relief)return T('In servizio con KBUG','On KBUG duty')
 if(i===q.watch.who&&q.watch.result!==3)return T('Ronda delle 18','Evening watch')
 if(i===5&&s.day===6&&s.neptune?.found)return T('Al sicuro','Safe')
 if(i===11&&s.day===8&&s.elmer)return T('Al sicuro','Safe')
 return ({work:townText(i,0),rest:T('Riprendere fiato','Catch a breath'), confront:T('Chiedere spiegazioni a ','Confront ')+residents[r.rival].name,visit:T('Cercare ','Look for ')+residents[r.friend].name,avoid:T('Evitare ','Avoid ')+residents[r.rival].name,shelter:T('Trovare riparo','Find shelter'),stranded:T('In attesa di soccorso','Waiting for rescue')})[r.purpose]||townText(i,0)
}
function openTown(id){
 if(portal.open||aiming)return
 const s=state
 let chosen=id??s.town.findIndex((r,i)=>townWhere(s,i)===s.place)
 if(chosen<0)chosen=0
 const page=document.createElement('section')
 page.id='town-book'
 function add(parent,tag,txt,fn){
  const el=document.createElement(tag);el.textContent=txt
  if(fn)el.onclick=fn
  parent.append(el);return el
 }
 add(page,'style',`
 #town-book{width:min(980px,90vw);padding:12px;margin:auto;color:#ffdead;font:15px/1.45 monospace}
 #town-book header,#town-book .tools{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
 #town-book header{border-bottom:2px solid #e57945;padding:0 0 8px;margin-bottom:12px}
 #town-book header strong{margin-right:auto;letter-spacing:1px}
 #town-book button{font:inherit;padding:5px 8px;margin:2px;text-align:left;overflow-wrap:anywhere}
 #town-book .columns{display:grid;grid-template-columns:23% 1fr 30%;gap:12px}
 #town-book .columns>div{min-width:0}
 #town-book .directory{max-height:62svh;overflow:auto;scrollbar-color:#ad6844 #211824}
 #town-book .directory button{display:block;width:96%;margin:1px 0;border:0;border-bottom:1px solid #49303a;border-radius:0;background:#211824}
 #town-book .directory button:hover,#town-book button.on{background:#713832;color:#fff4bb}
 #town-book input{width:96%;padding:7px;box-sizing:border-box;font:inherit;background:#160f1d;color:#ffdead;border:1px solid #93624e}
 #town-book h3{margin:0;color:#ffce85;font:bold 22px monospace}
 #town-book canvas{display:block;width:100%;height:auto;max-height:33svh;object-fit:contain;image-rendering:pixelated;background:#100b13;margin:6px 0}
 #town-book p{margin:6px 0}
 #town-book small{display:block;font:13px/1.35 monospace;color:#d9af96}
 #town-book .tag{color:#8fe2c9;font-weight:bold}
 #town-book blockquote{margin:8px 0;padding:8px 12px;border-left:3px solid #ff9854;background:#30202a;color:#fff2c5}
 #town-book .history{max-height:28svh;overflow:auto}
 #town-book .history p{border-top:1px solid #633c3e;padding:5px 0}
 #town-book .tools button{background:#27514c;color:#ffe4b2}
 @media(max-width:760px){#town-book{width:auto;padding:8px}#town-book .columns{display:flex;flex-direction:column}#town-book .directory{display:flex;max-height:90px;overflow:auto}#town-book .directory button{min-width:145px}#town-book .history{max-height:none}#town-book header strong{font-size:13px}}
 `)
 function close(){portal.close();portal.replaceChildren()}
 const head=add(page,'header','')
 add(head,'strong',T('LIZARD BREATH   /   GIORNO ','LIZARD BREATH   /   DAY ')+(s.day+1)+'   •   '+roadClock(roadNow(s)/60))
 if(s.day||s.phase)add(head,'button','Star',()=>{close();townPaper()})
 const nearby=add(head,'button',T('Qui vicino','Nearby'),()=>{local=!local;renderList()})
 add(head,'button',T('Chiudi','Close'),close)
 const cols=add(page,'div','');cols.className='columns'
 const side=add(cols,'div',''),main=add(cols,'div',''),info=add(cols,'div','')
 const input=add(side,'input','')
 input.placeholder=T('Cerca un nome','Search names');input.setAttribute('aria-label',input.placeholder)
 const list=add(side,'div','');list.className='directory'
 let local=false
 input.oninput=()=>{local=false;renderList()}
 function renderList(){
  const scroll=list.scrollTop
  list.replaceChildren();nearby.classList.toggle('on',local)
  const indices=residents.map((_,i)=>i).filter(i=>(!local||townWhere(s,i)===s.place)&&residents[i].name.toLowerCase().includes(input.value.toLowerCase()))
  for(const i of indices){
   const b=add(list,'button',(townLettersHere(s,i).length?'✉ ':'')+residents[i].name,()=>show(i))
   b.dataset.resident=i;b.classList.toggle('on',chosen===i)
   const p=townWhere(s,i)
   add(b,'small',(p===s.place?'◆ ':'')+(p?site(p):T('In viaggio','Traveling')))
  }
  if(!indices.length)add(list,'p',T('Nessuno qui.','Nobody here.'))
  list.scrollTop=scroll
 }
 function show(i){
  chosen=i;renderList();main.replaceChildren();info.replaceChildren()
  const a=residents[i],r=s.town[i],p=townWhere(s,i),here=s.place===p
  add(main,'h3',a.name)
  add(main,'div',townNow(s,i)).className='tag'
  const c=add(main,'canvas','');c.width=320;c.height=200
  const paint=townPhoto(c,i)
  function frame(){if(!c.isConnected||!portal.open)return;paint();if(moving&&townActors[a.actor])setTimeout(()=>requestAnimationFrame(frame),75)}
  frame()
  add(main,'small',T('Luogo abituale • ','Usual haunt • ')+site(a.sites[0]))
  const quote=r.betrayed?T('È inutile che bussi. Lo so con chi hai parlato.','Don’t bother knocking. I know who you told.'):townText(i,r.aid!=null?4:1)
  add(main,'blockquote','«'+quote+'»')
  for(const [from,owner] of s.town.entries()){
   if(owner.conflict===i&&owner.shared!=null&&!owner.betrayed&&owner.kept==null&&townCanMeet(s,i,30))command(950+from,T('Rivela il segreto di ','Reveal the secret of ')+residents[from].name+' • 30 min')
  }
  const memory=r.diary.findLast(e=>e.day===s.day-1&&['clash','received','rescue','flight','letter'].includes(e.what))
  if(memory&&!r.betrayed){
   const person=residents[memory.who]?.name
   const line={
    clash:T('Ieri '+person+' ha capito benissimo cosa volevo dire.','If you see '+person+', they heard me just fine yesterday.'),
    received:T('Ieri '+person+' ha lasciato tutto per darmi una mano. Me lo ricorderò.',person+' dropped everything for me yesterday. I won’t forget that.'),
    rescue:T('Ieri la radio continuava a chiamare. Quanto dovevo aspettare prima di muovermi?','The radio kept calling yesterday. How long was I supposed to wait?'),
    flight:T('A '+site(memory.place)+' ho lasciato tutto. Stanotte ho dormito con le scarpe.','I left everything at '+site(memory.place)+'. Slept in my shoes last night.'),
    letter:T('Ho riletto tre volte il biglietto di '+person+'. Forse è ora che ci parliamo.','I read that note from '+person+' three times. Maybe we should talk.')
   }
   add(main,'p','«'+line[memory.what]+'»')
  }
  if(r.shared!=null)add(main,'p',T('Confidenza • ','In confidence • ')+townText(i,2))
  if(r.kept!=null)add(main,'small',T('Parola mantenuta • ricambi +','Confidence kept • parts +')+r.gift)
  else if(r.shared!=null&&!r.betrayed)add(main,'small',T('Mantieni il segreto fino alle 21 del giorno ','Keep quiet until 21:00 on day ')+Math.min(15,r.shared+2)+T(' per ricevere un ricambio se hai spazio.',' for a spare part if you have room.'))
  const tools=add(main,'div','');tools.className='tools'
  function command(code,label){
   const b=add(tools,'button',label,()=>{if(decide(s,code)){play('click');draw();show(i)}})
   b.dataset.town=code
  }
  if(valleyReady(s)){
   if(!here)add(tools,'button',T('Sulla mappa','Show on map'),()=>{close();showMap.click();selectPlace(p||r.leg.to)})
   for(const code of townOrders(s,i))command(code,code<850?T('Ascolta • 30 min','Listen • 30 min'):code<900?T('Aiuta • 1 h','Help • 1 h'):T('Chiedi cosa nasconde • 30 min','Ask about a secret • 30 min'))
   if(r.shared!=null&&!r.betrayed&&r.kept==null){
    const j=r.conflict
    if(townCanMeet(s,j,30))command(950+i,T('Tradisci la confidenza con ','Tell the secret to ')+residents[j].name+' • 30 min')
    else add(main,'small',T('Puoi tenere il segreto o riferirlo a ','Keep the secret or tell ')+residents[j].name+T(' sul posto, perdendo la fiducia di ',' in person, losing the trust of ')+a.name+'.')
   }
   if(here&&!r.betrayed&&!townOrders(s,i).length)add(main,'small',T('Ripassa più tardi. Gli impegni e le partenze limitano il tempo insieme.','Try again later. Duties and departures limit time together.'))
  }
  if(r.letter!=null){
   const j=a.rival
   add(main,'div',T('Biglietto per ','Note for ')+residents[j].name).className='tag'
   add(main,'blockquote',townText(i,5))
   if(r.delivered!=null)add(main,'small',T('Consegnato il giorno ','Delivered on day ')+(r.delivered+1))
   else if(!townLettersHere(s,j).includes(i)||s.phase===3)add(main,'small',T('Non consegnato','Undelivered'))
   else{
    add(main,'small',T('Consegna di persona entro il giorno ','Deliver in person by day ')+Math.min(15,r.letter+3)+T(' per riavvicinarli.',' to help them reconcile.'))
    add(main,'button',T('Cerca ','Find ')+residents[j].name,()=>{local=false;input.value='';show(j)})
   }
  }
  for(const from of townLettersHere(s,i))if(townCanMeet(s,i,30))command(1000+from,T('Consegna il biglietto di ','Deliver note from ')+residents[from].name+' • 30 min')
  function tag(txt){add(info,'div',txt).className='tag'}
  tag(townMood(r)+' • '+T('Energia ','Energy ')+r.energy+'/5')
  add(info,'p',T('Oggi • ','Today • ')+townPurpose(s,i))
  if(r.story){
   const f=r.story
   tag(T('PISTA PERSONALE','PERSONAL LEAD')+' • '+T('Giorni ','Days ')+(f.day+1)+'–'+(f.day+3))
   add(info,'p',plotLine034(f,i))
   add(info,'small',T('Audacia ','Nerve ')+f.nerve+'/6 · '+T('Socievolezza ','Sociability ')+f.social+'/5')
   const traced=traced034(s,f)
   if(!f.outcome)add(info,'p',(traced?T('Indizio raccolto • ','Lead found • '):T('Vai a cercare indizi • ','Look for evidence • '))+site(f.clue))
   if(r.shared!=null)add(main,'blockquote','«'+plotSecret034(f,i)+'»')
   if(r.shared!=null||f.outcome||traced)add(info,'button',residents[f.partner].name,()=>{local=false;input.value='';show(f.partner)})
  }
  tag(T('PROGETTO','PROJECT')+'  '+Math.min(r.progress,r.goal)+'/'+r.goal)
  add(info,'p',townText(i,0))
  if(r.done!=null)add(info,'p',townText(i,3))
  tag(T('LEGAMI','BONDS'))
  const others=Object.keys(r.bonds).map(Number).sort((a,b)=>townLike(s,i,b)-townLike(s,i,a))
  for(const j of [others[0],others.at(-1)]){
   const v=townLike(s,i,j)
   add(info,'button',residents[j].name+' '+(v>0?'+':'')+v,()=>{local=false;input.value='';show(j)})
  }
  add(info,'small',T('Con te • ','With you • ')+(r.betrayed?T('Fiducia tradita','Betrayed'):r.shared!=null?T('Confidenza','Confidant'):Math.min(2,r.rapport)+'/2'))
  tag(T('RICORDI','MEMORIES'))
  const history=add(info,'div','');history.className='history'
  if(!r.diary.length)add(history,'p',T('Raggiungi il luogo. Due gesti di attenzione aprono la strada a una confidenza.','Meet in person. Two friendly gestures can earn a confidence.'))
  for(const n of r.diary.slice().reverse()){
   const row=add(history,'p','')
   add(row,'small',(n.day+1)+' • '+site(n.place))
   row.append(townLine(i,n))
  }
 }
 portal.replaceChildren(page);portal.showModal();show(chosen);portal.scrollTop=0
}
function townNews(s,day){
 const items=[],used=new Set()
 for(const what of ['rescue','done','clash','help','flight','work']){
  for(let offset=0;offset<residents.length;offset++){
   const i=(offset+day*11+s.seed)%residents.length
   if(used.has(i))continue
   const n=s.town[i].diary.find(n=>n.day===day&&n.what===what)
   if(!n||used.has(n.who))continue
   items.push({i,n});used.add(i)
   if(n.who!=null)used.add(n.who)
   break
  }
 }
 return items
}
function townPaper(day){
 if(portal.open||!state.town)return
 const s=state,last=(s.phase? s.day:s.day-1)
 const page=document.createElement('section')
 page.style.cssText='max-width:950px;padding:14px;color:#31202a;background:#f1d29d;font:16px/1.35 Georgia,serif'
 function add(parent,tag,txt,fn){
  const el=document.createElement(tag);el.textContent=txt;if(fn)el.onclick=fn
  parent.append(el);return el
 }
 const close=()=>{portal.close();portal.replaceChildren()}
 function edition(d){
  page.replaceChildren()
  const bar=add(page,'div','')
  bar.style.cssText='display:flex;align-items:center;justify-content:space-between;gap:6px;flex-wrap:wrap;font:14px monospace'
  add(bar,'button','◀',()=>edition(d-1)).disabled=d<=0
  add(bar,'span',T('CRONACA LOCALE   /   GIORNO ','LOCAL NEWS   /   DAY ')+(d+1))
  add(bar,'button','▶',()=>edition(d+1)).disabled=d>=last
  add(bar,'button',T('Abitanti','Residents'),()=>{close();openTown()})
  add(bar,'button',T('Chiudi','Close'),close)
  add(page,'div','Lizard Breath Star').style.cssText='font:bold clamp(28px,6vw,58px) Georgia,serif;text-align:center;border-top:4px double;border-bottom:4px double;margin:10px 0'
  const grid=add(page,'div','')
  grid.style.cssText='display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,240px),1fr));gap:16px'
  for(const {i,n} of townNews(s,d)){
   const box=add(grid,'div','')
   const c=add(box,'canvas','');c.width=320;c.height=200
   c.style.cssText='width:100%;image-rendering:pixelated;filter:grayscale(1) sepia(.5) contrast(1.15);mix-blend-mode:multiply'
   const draw=townPhoto(c,i,n.place);for(let t=0;t<4;t++)draw()
   add(box,'div',site(n.place).toUpperCase()).style.cssText='font:bold 12px monospace;border-bottom:1px solid;padding:4px 0'
   add(box,'div',residents[i].name).style.cssText='font:bold 23px Georgia,serif'
   if(n.what==='work')add(box,'div',T('Il progetto di oggi • ','Today’s project • ')+townText(i,0)+'.')
   else if(n.what==='help')add(box,'div',T('Ha dato una mano a ','Helped ')+residents[n.who].name+'. '+T('Il progetto • ','The project • ')+townText(n.who,0)+'.')
   else add(box,'div',townLine(i,n))
   add(box,'button',T('Segui ','Follow ')+residents[i].name,()=>{close();openTown(i)}).style.cssText='font:13px monospace;padding:5px;margin:6px 0'
  }
  portal.scrollTop=0
 }
 portal.replaceChildren(page);portal.showModal();edition(day??last)
}
