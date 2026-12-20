// Affinity is mutual. A promise has a specific debtor and can be used once.
function tiesStart(s){
 const m=s.ties={pairs:[],notes:[],paid:0}
 for(let a=0;a<5;a++)for(let b=a+1;b<5;b++)m.pairs.push({a,b,value:0,help:0})
 const roll=Math.imul(s.seed+103,2654435761)>>>0
 m.pairs[roll%10].value=1
 m.pairs[(roll%10+1+(roll>>>8)%9)%10].value=-1
}
function tie(s,a,b){
 return s.ties.pairs.find(p=>p.a===Math.min(a,b)&&p.b===Math.max(a,b))
}
function tieRecord(s,who,to,what,place,hour){
 const p=tie(s,who,to)
 if(what==='lost')p.value=Math.max(-2,p.value-1)
 else if(what!=='swap')p.value=Math.min(2,p.value+1)
 if(what==='cover'||what==='paid')p.help++
 const entry={day:s.day,who,to,what,place}
 s.ties.notes.push(entry)
 s.events.push([s.day,hour,'ties',s.ties.notes.length-1])
}
function tieRelief(s,crew,defaultWho){
 const due=s.ties.pairs.find(p=>p.debtor!=null&&p.debtor!==crew&&(p.a===crew||p.b===crew))
 return due?.debtor??defaultWho
}
function tieCost(s,who=s.kbug.relief){
 const p=tie(s,who,s.kbug.crew)
 return p.debtor===who?0:Math.min(3,Math.max(1,2-p.value))
}
function tieOrders(s){
 const q=s.kbug,now=roadNow(s),left=Math.round(300-60*valleyTime(s))
 if(!valleyReady(s)||q.ended||q.sites.length!==2||q.done.some(x=>x==='player'))return []
 const ids=[]
 if(!q.swapped&&!q.talked&&left>=30&&now+30<=q.eta*60){
  for(let i=0;i<5;i++)if(i!==q.crew&&i!==q.relief&&i!==s.survey?.pending?.who&&(i!==q.watch.who||q.watch.result===3))ids.push(650+i)
 }
 const p=tie(s,q.crew,q.relief)
 if(!q.talked&&p.value<2&&p.talk!==chapter(s)&&left>=60&&now+60<=q.deadline*60)ids.push(655)
 return ids
}
function tieMove(s,id){
 if(!tieOrders(s).includes(id))return false
 const q=s.kbug,v=valleyLedger(s),end=roadNow(s)+(id===655?60:30)
 kbugTick(s,(end-1)/60)
 v.spent=(end-60*s.hour)/60
 s.log.push(id)
 if(id===655){
  q.talked=true
  tie(s,q.crew,q.relief).talk=chapter(s)
 }else{q.swapped=true;q.relief=id-650}
 tieRecord(s,q.relief,q.crew,id===655?'talk':'swap',0,end/60)
 kbugTick(s,end/60)
 return true
}
function tieResolve(s){
 const q=s.kbug,a=q.crew,b=q.relief
 const index=q.done.findIndex(v=>v==='relief'||v==='lost')
 if(index>=0){
  let what=q.done[index]==='lost'?'lost':'cover'
  if(what==='cover'&&q.paid){
   what='paid';s.ties.paid++
   delete tie(s,a,b).debtor
  }
  tieRecord(s,b,a,what,q.sites[index],q.deadline)
 }else if(q.sites.length===2&&q.done.includes('player')){
  tieRecord(s,b,a,'player',q.sites[q.done.indexOf('player')],q.deadline)
 }
 // Yesterday's watch saw someone come back for them at the breached site.
 const prev=s.watches.find(w=>w.day===s.day-1&&w.result===2)
 if(!prev||prev.place!==q.sites[0])return
 const rescuer=q.done[0]==='crew'?a:q.done[0]==='relief'?b:null
 if(rescuer==null||rescuer===prev.who)return
 if((prev.who===b&&q.done.includes('relief'))||(prev.who===a&&q.done.includes('crew')))return
 const p=tie(s,rescuer,prev.who)
 if(p.debtor!=null)return
 p.debtor=prev.who
 tieRecord(s,prev.who,rescuer,'owe',prev.place,q.deadline)
}
function tieNote(e){
 const a=namesCast[e.who],b=namesCast[e.to]
 const text={
  lost:T(a+' e '+b+' non si sono coordinati. La chiamata è rimasta senza risposta.',a+' and '+b+' failed to coordinate. The call went unanswered.'),
  cover:T(a+' ha coperto il secondo intervento per '+b+'.',a+' took the extra call for '+b+'.'),
  paid:T(a+' ha restituito il favore a '+b+'.',a+' repaid a favor to '+b+'.'),
  talk:T('Hai messo in contatto '+a+' e '+b+'. Intesa +1.','You put '+a+' and '+b+' on the line. Rapport +1.'),
  swap:T(a+' prende il turno di riserva per '+b+'.',a+' takes the backup shift for '+b+'.'),
  player:T('Il tuo intervento ha dato respiro a '+a+' e '+b+'.','Your rescue gave '+a+' and '+b+' a break.'),
  owe:T(a+' ricorda la ritirata. '+b+' ha risposto alla chiamata. «La prossima volta ci penso io.»',a+' remembers the retreat. '+b+' went back. “Next time it’s on me.”')
 }
 return (e.day+1)+' • '+(e.place?site(e.place)+' • ':'')+text[e.what]
}
function tieStatus(s,i=s.kbug.relief){
 const n=tieCost(s,i)
 return namesCast[i]+(n?T(' • fiducia ',' • trust ')+s.trust[i]+'/'+n+(s.trust[i]>=n?' ✓':' ×')+' (−1)':T(' • restituisce un favore',' • owes a favor'))
}
function tiesPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La seconda chiamata','The Second Call')
 const q=s.kbug
 if(!aiming&&(valleyReady(s)||s.phase===3)){
  button(T('Legami e favori','Bonds and favors'),q.ended?T('Registro KBUG','KBUG log'):tieStatus(s),openTies,true)
  $('nav').prepend($('nav').lastChild)
 }
 if(s.phase===3){
  const best=s.ties.pairs.slice().sort((x,y)=>y.help-x.help||y.value-x.value)[0]
  const p=document.createElement('p')
  p.textContent=best.help?namesCast[best.a]+T(' e ',' and ')+namesCast[best.b]+T(' hanno tenuto aperta la seconda linea. Interventi insieme • ',' kept the second line open. Joint rescues • ')+best.help:T('Il secondo microfono è rimasto muto.','The second microphone stayed silent.')
  p.textContent+=T(' • Favori restituiti ',' • Favors repaid ')+s.ties.paid
  $('#line').append(p)
 }
}
function openTies(){
 if(portal.open||aiming||(!valleyReady(state)&&state.phase!==3))return
 const s=state,q=s.kbug,m=s.ties
 const page=document.createElement('section')
 page.style.cssText='max-width:880px;margin:auto;padding:14px;color:#ffe1a5;font:15px/1.45 monospace'
 function add(parent,tag,txt,fn){
  const el=document.createElement(tag);el.textContent=txt
  if(fn)el.onclick=fn
  parent.append(el);return el
 }
 function close(){portal.close();portal.replaceChildren()}
 function order(id){close();act(id);openTies()}
 const head=add(page,'header','')
 add(head,'strong',T('KBUG / SECONDA LINEA • ','KBUG / SECOND LINE • ')+(s.day+1)+' / 15   '+roadClock(roadNow(s)/60))
 add(head,'button',T('Chiudi','Close'),close)
 const grid=add(page,'div','')
 grid.style.cssText='display:flex;flex-wrap:wrap;gap:14px;margin:12px 0'
 const left=add(grid,'div',''),right=add(grid,'div','')
 left.style.cssText=right.style.cssText='flex:1 1 300px;min-width:0'
 const card=add(left,'div','')
 card.style.cssText='background:#221922;border:1px solid #99583f;padding:12px'
 const faces=add(card,'div','')
 faces.style.cssText='display:flex;gap:8px;align-items:center;justify-content:space-evenly'
 for(const i of [q.crew,q.relief]){
  const face=add(faces,'div','')
  face.style.cssText='text-align:center;flex:1;min-width:0;color:#8ee4cc'
  const c=add(face,'canvas','');portrait(c,people[i])
  c.style.cssText='display:block;width:100%;height:100px;object-fit:contain;image-rendering:pixelated;margin:auto'
  add(face,'strong',namesCast[i])
  add(face,'div',i===q.crew?T('Squadra','Crew'):T('Riserva','Backup'))
  if(i===q.crew)add(faces,'strong','◀ ─ ▶')
 }
 const pair=tie(s,q.crew,q.relief)
 const quote=pair.debtor===q.relief?T('«Mi hai tirato fuori dai guai. Stavolta vado io.»','“You got me out of a jam. This one’s mine.”'):pair.value<0?T('«Prima voglio sapere chi mi copre la via di ritorno.»','“First tell me who’s covering my way back.”'):pair.value>0?T('«Conosco quella voce anche in mezzo alle scariche.»','“I’d know that voice through any amount of static.”'):T('«Prova, uno, due. Mi ricevi?»','“Testing, one, two. Do you read me?”')
 const voices=T([
  '«Tengo il microfono aperto. Se senti due colpi, parti.»',
  '«Vedo la pista dal parabrezza. Dimmi solo dove devo atterrare.»',
  '«Ho segnato la strada sulla carta dello sceriffo. Ci vediamo al bivio.»',
  '«Il motore perde olio, ma scommetto che arrivo prima di te.»',
  '«Ho messo via i campioni. Oggi mi porto la borsa del pronto soccorso.»'
 ],[
  '“I’ll leave the mic open. Two taps and you go.”',
  '“I can see the strip through the windshield. Just tell me where to land.”',
  '“I marked the road on the sheriff’s map. Meet you at the fork.”',
  '“She’s leaking oil, but I bet I still beat you there.”',
  '“I put the samples away. Today I’m packing a first aid kit.”'
 ])
 const last=m.notes.findLast(n=>n.place&&tie(s,n.who,n.to)===pair)
 add(card,'p',namesCast[q.relief]+' • '+(q.talked?voices[q.relief]:quote))
 if(last)add(card,'small',T('Ultimo ricordo • ','Last memory • ')+tieNote(last))
 add(card,'strong',q.ended?T('Turno concluso','Shift over'):tieStatus(s))
 const ids=tieOrders(s)
 if(ids.includes(655))add(card,'button',T('Falli parlare • +1 intesa • 1 h','Talk it out • +1 rapport • 1 h'),()=>order(655))
 if(!q.ended){
  add(left,'p',T('Due emergenze? La riserva interviene se raggiunge la fiducia richiesta e spende 1 punto. Un favore copre un intervento gratis.','Two calls? Backup needs enough trust and spends 1 point. A favor covers one rescue for free.'))
  if(ids.some(i=>i<655)){
   add(left,'strong',T('Cambia riserva • 30 min','Change backup • 30 min'))
   for(const i of ids.filter(v=>v<655))add(left,'button',tieStatus(s,i-650),()=>order(i))
  }
  add(left,'button',T('Ascolta KBUG','Listen to KBUG'),()=>{close();openKbug()})
 }
 add(right,'strong',T('INTESA  /  FAVORI IN SOSPESO','RAPPORT  /  FAVORS OWED'))
 for(const p of m.pairs){
  const row=add(right,'div','')
  row.style.cssText='display:flex;justify-content:space-between;align-items:center;gap:4px;padding:6px;border-bottom:1px solid #573741;flex-wrap:wrap'
  if(p===pair)row.style.background='#433038'
  const other=p.debtor===p.a?p.b:p.a
  add(row,'span',p.debtor!=null?namesCast[p.debtor]+' → '+namesCast[other]:namesCast[p.a]+' · '+namesCast[p.b])
  const label=add(row,'strong',(p.value>0?'+':'')+p.value+'  '+T(['Rottura','Attrito','Neutrale','Intesa','Complicità'],['Rift','Friction','Neutral','Rapport','Close'])[p.value+2])
  label.style.color=p.value<0?'#ff8b76':p.value?'#80e2c6':'#bdac9c'
 }
 add(right,'p',T('→ deve un favore. Puoi riunire ogni coppia una volta per atto, nei turni con due chiamate.','→ owes a favor. Bring each pair together once per act on double-call shifts.'))
 add(page,'strong',T('REGISTRO DELLA SECONDA LINEA','SECOND LINE LOG'))
 if(!m.notes.length)add(page,'p',T('Un soccorso sul luogo di una ritirata può creare un debito fra due abitanti.','A rescue at the site of a retreat may leave one resident owing another.'))
 for(const n of m.notes.slice().reverse())add(page,'p',tieNote(n))
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
