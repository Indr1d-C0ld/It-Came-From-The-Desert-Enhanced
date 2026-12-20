function clock042(t){return roadClock(21+t/60)}
function name042(k){return k===0?T('Pensione','Hotel'):['','Star',T('Pub','Pub'),'KBUG'][k]}
function info042(s,p){
 const a=residents[p.a].name,b=residents[p.b].name
 const story=s.town[p.a].story
 const quote=p.kind?'«'+T(...threads034[story.kind].slice(0,2))+' '+plotSecret034(story,p.a)+'»':T('«Alla fiera non guardarmi. Lascia la chiave sotto il terzo gradino, come sempre.»','“Don’t look at me at the fair. Leave the key under the third step, as always.”')
 return a+' / '+b+' · '+name042(p.to)+' — '+quote
}
function line042(s,n,line){
 const {id,j,ants}=line,p=n.pairs[j]
 if(ants)return T('Formiche nel vicolo. La fuga ti costerà 30 minuti di riposo.','Ants in the alley. Escaping costs you 30 minutes of rest.')
 if(id<=1809)return (id<=1805?T('In auto','By car'):T('A piedi','On foot'))+' · '+name042((id-1802)%4)
 if(id===1810)return T('Passano dieci minuti.','Ten minutes pass.')
 if(id===1811)return T('Il centralino ti ha dato gli orari.','The operator gave you the times.')
 if(id===1817||id===1818)return residents[p.a].name+T(' al telefono «Ricevuto, Doc. Spengo la luce. Stasera non esco».',' on the phone “Understood, Doc. Lights out. I’m staying in.”')
 if(id===1812)return T('Hai seguito ','You followed ')+residents[p.a].name+' → '+name042(p.to)
 if(id===1813)return p.exposed?residents[p.a].name+T(' ti ha visto. La voce circolerà.',' spotted you. Word will spread.'):info042(s,p)
 if(id===1816)return T('Rifornimento completato.','Refueled.')
 return (id<1830?T('Segreto custodito','Secret kept'):T('Consegnato allo Star','Sent to the Star'))+' · '+residents[p.a].name
}
function lights042(c,n,s){
 const g=c.getContext('2d'),img=g.createImageData(480,270),raw=atob(street042.data)
 for(let j=0;j<raw.length;j++)img.data.set([...street042.palette[raw.charCodeAt(j)],255],4*j)
 const people=n.pairs.flatMap(p=>guests042(p,n.time))
 const windows=[[32,83],[154,203],[272,328],[394,440]]
 const rect=(x,y,w,h,tint)=>{g.fillStyle=tint;g.fillRect(x,y,w,h)}
 let t=0
 function paint(){
  if(!c.isConnected)return
  g.putImageData(img,0,0)
  const used=[0,0,0,0]
  for(const [k,i] of people){
   const x=windows[k][used[k]++],h=k===2?20:23
   rect(x,103,17,h,'#dc8143')
   rect(x+1,103,15,h-2,'#ffcb71')
   rect(x+3,104,10,9,'#ffedaa')
   rect(x,103,3,h,'#8e4438');rect(x+14,103,3,h,'#8e4438')
   const u=x+6+Math.round(2*Math.sin(t*.13+i))
   rect(u,110,5,6,'#442736');rect(u-2,116,9,h-13,'#442736')
   rect(x,112,17,1,'#482834');rect(x+8,103,1,h,'#482834')
   rect(x-1,127,19,1,'#ffbf6a')
  }
  if(t%24<11){rect(411,6,3,3,'#ff6149');rect(412,7,1,1,'#fffdb7')}
  if(t%71===20)rect(259,164,29,4,'#391827bb')
  skyPaint041(g,weather041(s,21),t,0,0,480,270,21)
  const x=[68,187,309,422][n.at]
  for(let y=0;y<6;y++)rect(x-y,229+y,1+2*y,1,'#9bffdb')
  t++
  if(moving)setTimeout(()=>requestAnimationFrame(paint),95)
 }
 requestAnimationFrame(paint)
}
function button042(s,button){
 if(aiming||s.visit)return
 if(valleyReady(s)){
  button(s.out042?T('✓ Uscita prenotata','✓ Night outing planned'):T('Dopo il coprifuoco','After curfew'),
   s.out042?T('Annulla uscita','Cancel outing'):T('Esci alle 21','Go out at 9 PM'),()=>act(1800),true)
  $('nav').prepend($('nav').lastChild)
 }
 if(s.nights?.length)button(T('Taccuino notturno','Night notebook'),String(s.nights.length),()=>show042(true),true)
}
function show042(archive=false){
 const s=state,n=s.dark
 if(portal.open||!archive&&!n)return
 const page=document.createElement('section')
 page.id='street042'
 function add(target,tag,text='',click){
  const node=document.createElement(tag);node.textContent=text;target.append(node)
  if(click)node.onclick=click
  return node
 }
 function close(){portal.close();portal.replaceChildren()}
 function run(id){if(decide(s,id)){close();play('click');draw()}}
 function notes(parent,night){
  for(const line of night.log.slice().reverse())add(parent,'p',clock042(line.time)+' · '+line042(s,night,line))
 }
 add(page,'style',`
 #street042{min-height:100%;padding:clamp(10px,2vw,24px);background:#121427;color:#ffe1b4;font:16px/1.42 monospace}
 #street042 header,#street042 .actions{display:flex;align-items:center;gap:7px;flex-wrap:wrap}
 #street042 h2{color:#ffb578;font:italic bold clamp(25px,4vw,44px) Georgia;margin:0 auto 0 0}
 #street042 header{padding-bottom:10px;border-bottom:2px solid #aa5a55}
 #street042 h3{margin:8px 0;color:#9bebd9;font-size:18px}
 #street042 button{font:inherit;text-align:left;white-space:normal;color:#ffe2bc;background:#30243c;border:1px solid #945850;padding:7px;cursor:pointer}
 #street042 button:hover,#street042 .here{background:#713834}
 #street042 .go{color:#adffe4;border-color:#509680}
 #street042 .layout{display:grid;grid-template-columns: minmax(0,2fr) minmax(0,1fr);gap:14px}
 #street042 canvas{width:100%;height:auto;max-height:none;image-rendering:pixelated}
 #street042 .row042{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:5px;margin:6px 0}
 #street042 .block{padding:7px;background:#26273c;overflow-wrap:anywhere}
 #street042 .block button{margin:3px 0;width:100%;font-size:14px}
 #street042 aside{background:#242038;padding:12px;border-top:3px solid #eb975b}
 #street042 p{margin:8px 0}#street042 small{display:block;color:#a8bfd1;font-size:14px}
 @media(max-width:780px){#street042 .layout{display:block}#street042 .row042{grid-template-columns:1fr 1fr}}
 `)
 const head=add(page,'header')
 add(head,'h2',archive?T('Taccuino notturno','Night notebook'):T('Dopo il coprifuoco','After curfew'))
 if(archive){
  add(head,'button',T('Chiudi','Close'),close)
  for(const v of s.nights.slice().reverse()){
   add(page,'h3',T('Notte ','Night ')+(v.day+1)+' · '+clock042(v.time)+T(' • Fatica ',' • Fatigue ')+v.tired+' min')
   if(v.tip)add(page,'small',T('Lo Star ha allertato la ronda • +2','The Star alerted the watch • +2'))
   notes(page,v)
  }
 }else{
  add(head,'button',T('Lingua • EN','Language • IT'),()=>{it=!it;close();show042()})
  add(head,'button',T('Salva','Save'),()=>{
   try{localStorage.setItem(storageKey,JSON.stringify({seed:s.seed,version:2,log:s.log}));notice.textContent=T('Salvataggio riuscito.','Saved.')}
   catch{notice.textContent=T('Salvataggio non disponibile.','Could not save.')}
  }).id='nightSave042'
  add(head,'button',T('Rientra','Go home'),()=>run(1801)).dataset.after=1801
  const notice=add(page,'small')
  add(page,'h3',clock042(n.time)+' / 24:00 · '+name042(n.at)+' · '+sky041(weather041(s,21))+T(' · Benzina ',' · Fuel ')+s.tank+'/8'+T(' · Fatica ',' · Fatigue ')+tired042(n)+' min')
  const layout=add(page,'div');layout.className='layout'
  const left=add(layout,'div'),right=add(layout,'aside')
  const c=add(left,'canvas');c.width=480;c.height=270;lights042(c,n,s)
  const choices=nightOrders042(s)
  function action(parent,id,label){
   const o=choices.find(x=>x.id===id)
   if(!o)return
   const b=add(parent,'button',label+' · '+o.cost+' min'+(o.fuel?' ⛽−'+o.fuel:''),()=>run(id))
   b.dataset.after=id
   if(id>=1811)b.className='go'
  }
  const row=add(left,'div');row.className='row042'
  for(let j=0;j<4;j++){
   const box=add(row,'div');box.className='block'+(n.at===j?' here':'')
   add(box,'b',name042(j))
   const people=n.pairs.flatMap(p=>guests042(p,n.time)).filter(([k])=>k===j)
   add(box,'small',clear039(s,blocks042[j])?(people.length?people.map(([,i])=>residents[i].name).join(' / '):T('Buio','Dark')):T('Inaccessibile','Blocked'))
   if(n.at===j)add(box,'small',T('Sei qui','You’re here'))
   else{
    action(box,1802+j,T('Auto','Drive'))
    action(box,1806+j,T('A piedi','Walk'))
    if(n.risk===j&&!n.stung&&clear039(s,blocks042[j]))add(box,'small',T('⚠ Formiche a piedi','⚠ Ants on foot'))
   }
  }
  add(right,'h3',T('Appostamento','Stakeout'))
  const buttons=add(right,'div');buttons.className='actions'
  action(buttons,1811,T('Telefona al centralino','Call the operator'))
  action(buttons,1810,T('Aspetta','Wait'))
  action(buttons,1816,s.fuelClub?.left?T('Usa tanica • pieno','Use can • fill tank'):T('Scambia 1 ricambio • +3','Trade 1 part • +3'))
  if(n.called)for(const p of n.pairs)if(!p.warned&&!p.heard&&!p.exposed&&n.time<p.until)add(right,'p',residents[p.a].name+' · '+name042(p.from)+' '+clock042(p.depart)+' → '+name042(p.to)+' '+clock042(p.arrive)+'–'+clock042(p.until))
  for(const [j,p] of n.pairs.entries()){
   if(p.warned)continue
   action(right,1817+j,T('Avvisa e annulla • ','Call off meeting • ')+residents[p.a].name)
   if(n.at===p.from)action(right,1812,T('Pedina ','Follow ')+residents[p.a].name)
   if(n.at===p.to&&n.time>=p.arrive&&n.time<p.until){
    action(right,1813,p.followed?T('Origlia al sicuro','Listen unnoticed'):T('Origlia • rischio 25%','Listen • 25% risk'))
   }
   if(p.heard&&!p.choice){
    add(right,'p',info042(s,p))
    action(right,1820+j,T('Custodisci il segreto','Keep the secret'))
    action(right,1830+j,T('Consegna allo Star','Tell the Star'))
    if(s.day<14)add(right,'small',T('Tacere rafforza la fiducia. Pubblicare allo Star la azzera e avvisa la ronda di domani (+2 una volta).','Silence builds trust. Publishing at the Star breaks it and alerts tomorrow’s watch (+2 once).'))
    if(!clear039(s,33))add(right,'small',T('Lo Star è inaccessibile.','The Star is blocked.'))
   }
  }
  if(!n.pairs.some(p=>!p.warned&&!p.heard&&!p.exposed&&n.time<p.until))add(right,'p',T('Nessun altro incontro previsto.','No further meetings tonight.'))
  if(n.log.at(-1)?.ants||[1817,1818].includes(n.log.at(-1)?.id)||n.log.at(-1)?.id===1813&&n.pairs[n.log.at(-1).j].exposed)add(right,'p',line042(s,n,n.log.at(-1)))
  if(choices.some(o=>o.id===1817||o.id===1818))add(right,'small',T('Avvertire chi sta per uscire annulla il suo incontro. Chi aspetta perderà fiducia.','Warning someone cancels the meeting. The person left waiting will lose trust.'))
  if(n.time>=180)add(right,'b',T('Mezzanotte. Rientra per chiudere la notte.','Midnight. Go home to end the night.'))
  if(s.day===14)add(right,'small',T('Ultima notte. Non ci sarà una ronda domani.','Final night. There will be no watch tomorrow.'))
  add(left,'small',T('Segui una persona prima che parta oppure raggiungi la finestra mentre si incontrano. La fatica riduce il tempo libero di domattina. Rientra quando vuoi, al più tardi alle 24.','Follow before departure or reach a window during a meeting. Fatigue cuts tomorrow morning’s free time. Go home by midnight.'))
  add(left,'h3',T('Taccuino','Notebook'));notes(left,n)
  if(s.day<14)add(left,'small',T('Dalle 22:40 perdi 30 minuti domattina, dalle 23:30 ne perdi 60. Un vicolo infestato costa altri 30 minuti e una scoperta 15.','Staying until 10:40 PM costs 30 minutes tomorrow, and 11:30 PM costs 60. An infested alley costs another 30 minutes and being spotted 15.'))
 }
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
