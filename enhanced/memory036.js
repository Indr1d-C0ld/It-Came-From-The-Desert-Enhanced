// Facts never change. Every version points to the person who passed it on.
const reports036={
 aid:[1,'Il Doc ha dato una mano a @.','Doc helped @.','Il Doc ha lasciato @ nei guai.','Doc left @ in trouble.'],
 protect:[1,'Il Doc ha mantenuto la parola data a @.','Doc kept a promise to @.','Il Doc ha spifferato tutto su @.','Doc told everyone about @.'],
 betrayed:[-1,'Il Doc ha tradito la fiducia di @.','Doc betrayed the trust of @.','Il Doc ha coperto @.','Doc covered for @.'],
 sent:[1,'Il Doc ha portato il biglietto di @ a %.','Doc took a note from @ to %.','Il Doc ha strappato il biglietto di @.','Doc tore up a note from @.'],
 save035:[1,'Il Doc ha salvato il posto di lavoro di @.','Doc saved the workplace of @.','Il Doc si è preso il merito al posto di @.','Doc took the credit away from @.'],
 lost035:[0,'Dopo il rogo @ deve ripulire tutto.','@ has to clean up after the fire.','È stato il Doc a provocare il rogo da @.','Doc started the fire at the workplace of @.'],
 local035:[0,'% ha domato le fiamme per @.','% put out the fire for @.','Il Doc ha intralciato i soccorsi da @.','Doc got in the way of the crew helping @.'],
 rescue:[0,'@ ha risposto a una chiamata di KBUG.','@ answered a KBUG call.','Il Doc ha ignorato la richiesta di @.','Doc ignored a plea from @.'],
 clash:[0,'@ ha litigato con %.','@ had a fight with %.','Il Doc ha messo @ contro %.','Doc turned @ against %.'],
 pact:[0,'@ e % hanno stretto un patto.','@ and % made a pact.','Il Doc ha pagato @ per comprare il silenzio di %.','Doc paid @ to keep % quiet.'],
 missing:[0,'@ non ha dato notizie.','Nobody has heard from @.','Il Doc sa dove si trova @ e tace.','Doc knows where @ is and won’t say.'],
 safe:[1,'Il Doc ha ritrovato @.','Doc found @.','Il Doc ha abbandonato @.','Doc abandoned @.']
}
function press036(s){
 s.wire??=[]
 for(const r of s.town)if(!r.news)Object.assign(r,{news:[],debt:0,jealous:false})
}
function opinion036(s,i){
 const r=s.town[i]
 return townLimit(r.news.reduce((sum,v)=>{
  const f=s.wire[v.key],sign=reports036[f.kind][0]
  if(v.mode===1||(!v.checked&&s.day-f.day>4))return sum
  const score=v.mode===2?(sign<0?1:-1):sign
  return sum+score
 },0))
}
function source036(s,i,kind,other,place){
 const key=s.wire.length
 s.wire.push({day:s.day,who:i,kind,other,place})
 s.town[i].news.push({key,via:-1,day:s.day,mode:0,checked:true})
}
function close036(s){
 // At most one ambient story per night. Player decisions are always recorded.
 const casual=[]
 for(const [i,r] of s.town.entries()){
  for(const n of r.diary){
   if(n.day!==s.day||!Object.hasOwn(reports036,n.what))continue
   if(['pact','clash','rescue'].includes(n.what))casual.push([i,n.what,n.who,n.place])
   else source036(s,i,n.what,n.who,n.place)
  }
 }
 if(casual.length)source036(s,...casual[townRoll(s,18,206)%casual.length])
 if(s.day===6||s.day===8){
  const jackie=s.day===6,i=jackie?5:11
  const rescued=jackie?!!s.neptune?.found:!!s.elmer
  if(rescued)source036(s,i,'safe',null,townWhere(s,i))
  else if(!jackie||needsSearch(s)){
   const friend=residents[i].friend
   source036(s,friend,'missing',i,jackie?20:18)
   for(const [j,r] of s.town.entries())if(j!==i&&townLike(s,j,i)>0){
    r.mood=townLimit(r.mood-2);townRemember(s,j,'worry036',i,townWhere(s,j))
   }
  }
 }
 const places=s.town.map((_,i)=>townWhere(s,i)),moves=[]
 for(const [i,r] of s.town.entries()){
  const place=places[i]
  if(!place||s.colony.held.includes(place))continue
  const candidates=[]
  for(const [j,from] of s.town.entries()){
   if(j===i||places[j]!==place)continue
   const trust=townLike(s,i,j)
   if(trust<0)continue
   for(const v of from.news){
    const f=s.wire[v.key]
    if(f.broadcast!=null||s.day-f.day>4||r.news.some(x=>x.key===v.key))continue
    // Spare a friend by omitting the quarrel or the name of a person in trouble.
    const roll=townRoll(s,i,240+j+43*v.key)
    const cover=f.who!==j&&townLike(s,j,f.who)>0&&['clash','lost035','betrayed'].includes(f.kind)
    const twist=!v.checked&&(townLike(s,j,f.who)<0||from.jealous)
    const mode=cover?1:twist?2:v.mode!==0?v.mode:roll%13===0?2:roll%8===0?1:0
    const weight=trust*12+(f.day===s.day?6:0)+from.story.social+roll%6
    candidates.push({weight,key:v.key,day:s.day,via:j,mode,cover,twist:!cover&&twist})
   }
  }
  if(candidates.length){
   const {weight,...version}=candidates.sort((a,b)=>b.weight-a.weight)[0]
   moves.push([i,version])
  }
 }
 for(const [i,v] of moves){
  const r=s.town[i],f=s.wire[v.key]
  r.news.push(v)
  if(f.kind==='aid'&&townLike(s,i,f.who)<0&&!v.mode){
   r.jealous=true;r.mood=townLimit(r.mood-1)
   townRemember(s,i,'envy036',f.who,places[i])
  }
  if(!v.mode&&f.kind==='betrayed'&&townLike(s,i,f.who)>0)r.mood=townLimit(r.mood-1)
 }
}
function wording036(f,v){
 const spec=reports036[f.kind],person=residents[f.kind==='missing'?f.other:f.who].name
 if(v.mode===1)return T('Si dice che ci sia di mezzo ','They say it involves ')+person+T('. Il resto è meglio tacerlo.','. Best leave it at that.')
 return T(...spec.slice(v.mode===2?3:1)).replace('@',person).replace('%',residents[f.other]?.name||'')
}
function correction036(s,f,key,who){
 const v=s.town[who].news.find(x=>x.key===key)
 if(v.mode!==0&&v.via>=0){
  townBond(s,who,v.via,-1)
  townRemember(s,who,'rethink036',v.via,s.place)
 }
 v.old=v.mode;v.mode=0;v.checked=true
}
function pressReady036(s){
 return valleyReady(s)&&!active(s)&&Math.round(valleyTime(s)*60)<=270
}
// Action codes carry the exact story and recipient, so loading never re-selects a headline.
function pressAllowed036(s,id){
 if(!pressReady036(s))return false
 const key=Math.floor((id-2000)/100),op=(id-2000)%100,f=s.wire[key]
 if(!f||f.broadcast!=null)return false
 if(op===80)return f.verified==null&&s.place===f.place
 if(op===81)return f.verified!=null&&s.place===28&&!closure035(s,28)&&s.kbug.closed!==28&&!s.colony.held.includes(28)
 const i=op%40,r=s.town[i],v=r?.news.find(n=>n.key===key)
 if(!v||op>=80||!townCanMeet(s,i,30))return false
 return op<40?v.asked==null:f.verified!=null&&!v.checked&&v.mode!==0
}
function pressMove036(s,id){
 if(!pressAllowed036(s,id))return false
 const key=Math.floor((id-2000)/100),op=(id-2000)%100,f=s.wire[key]
 const end=roadNow(s)+30
 kbugTick(s,(end-1)/60);valleyLedger(s).spent=(end-s.hour*60)/60;s.log.push(id)
 if(op===80)f.verified=s.day
 else if(op===81){
  f.broadcast=s.day
  s.town.forEach((r,j)=>{
   const v=r.news.find(x=>x.key===key)
   if(v){if(!v.checked)correction036(s,f,key,j)}
   else r.news.push({key,via:-2,day:s.day,mode:0,checked:true})
  })
  townRemember(s,0,'air036',f.who,28)
 }else{
  const i=op%40,r=s.town[i],v=r.news.find(x=>x.key===key)
  if(op<40){
   v.asked=s.day
   if(v.via===-1)f.verified=s.day
   townRemember(s,i,'asked036',v.via>=0?v.via:null,s.place)
  }else{
   correction036(s,f,key,i)
   r.rapport++;r.jealous=false
   townRemember(s,i,'clear036',f.who,s.place)
  }
 }
 kbugTick(s,end/60)
 return true
}
function debt036(s,i,spend=false){
 const r=s.town[i]
 if(!r?.debt||r.betrayed||r.energy<2||!pressReady036(s)||!townCanMeet(s,i,30)||(s.valley?.stock??0)>=6)return false
 if(!spend)return true
 const end=roadNow(s)+30
 kbugTick(s,(end-1)/60)
 const v=valleyLedger(s);v.spent=(end-60*s.hour)/60;v.stock++
 s.log.push(1500+i);r.debt--;r.energy--
 townRemember(s,i,'debt036',null,s.place)
 kbugTick(s,end/60)
 return true
}
function boardButton036(s,button){
 if(aiming)return
 button(T('Passaparola','Grapevine'),s.wire.length+' '+T('notizie','stories'),()=>board036(),true)
 $('nav').prepend($('nav').lastChild)
}
function board036(key=state.wire.length-1,focus=null){
 if(portal.open)return
 const s=state,page=document.createElement('section')
 page.id='wire036'
 function add(parent,tag,text,fn){
  const n=document.createElement(tag);n.textContent=text;parent.append(n)
  if(fn)n.onclick=fn
  return n
 }
 function close(){portal.close();portal.replaceChildren()}
 function locate(p){close();showMap.click();selectPlace(p)}
 function next(k,j){close();board036(k,j)}
 function action(box,id,txt){
  if(pressAllowed036(s,id))add(box,'button',txt+' · 30 min',()=>{if(pressMove036(s,id)){play('click');draw();next(key,focus)}}).className='go'
 }
 add(page,'style',`
 #wire036{background:#17131e;color:#ffe5c0;font:16px/1.45 monospace;min-height:100%;padding:clamp(10px,2vw,24px)}
 #wire036 header{display:flex;align-items:center;gap:12px;border-block:2px solid #995645;padding:7px 0;flex-wrap:wrap}
 #wire036 h2{color:#ffb164;font:italic bold clamp(28px,4vw,47px) Georgia;margin:0 auto 0 0}
 #wire036 b{color:#88dac8}#wire036 p{margin:9px 0}#wire036 small{display:block;color:#ffbb77;font:14px/1.45 monospace}
 #wire036 button{font:inherit;text-align:left;background:#322331;color:#ffe2b0;border:1px solid #925646;padding:7px 10px;margin:3px;white-space:normal}
 #wire036 button:hover,#wire036 button.selected{border-color:#ffbe70;background:#773b38}
 #wire036 .go{color:#a7ffdb;border-color:#509e8d}
 #wire036 .layout{display:grid;grid-template-columns:26% minmax(0,1fr) 29%;gap:16px;margin:16px 0}
 #wire036 .column{max-height:68svh;overflow:auto;scrollbar-color:#b96445 #211620}
 #wire036 .column button{display:block;width:96%}
 #wire036 .card{background:#2c1e28;padding:14px;border-top:3px solid #cf7651}
 #wire036 canvas{display:block;width:100%;max-height:none;image-rendering:pixelated;margin-bottom:10px}
 #wire036 blockquote{margin:12px 0;font:italic 20px/1.32 Georgia;color:#ffe7bd}
 @media(max-width:740px){#wire036 .layout{display:flex;flex-direction:column}#wire036 .column{display:flex;max-height:unset;overflow-x:auto}#wire036 .column button{flex:0 0 165px}#wire036 .card{order:2}}
 `)
 const head=add(page,'header','')
 add(head,'h2',T('Passaparola','Grapevine'))
 add(head,'b','KBUG / '+T('GIORNO ','DAY ')+(s.day+1)+' · '+roadClock(roadNow(s)/60))
 add(head,'button',T('Chiudi','Close'),close)
 if(!s.wire.length)add(page,'p',T('Ancora silenzio. Aiuta un abitante, consegna una lettera o aspetta la sera. Le voci viaggiano solo fra persone che si incontrano.','Quiet so far. Help a resident, deliver a note or wait until night. Word travels only between people who meet.'))
 else{
  const f=s.wire[key],base=2000+100*key,row=add(page,'div','');row.className='layout'
  const list=add(row,'div',''),card=add(row,'div',''),others=add(row,'div','')
  list.className=others.className='column';card.className='card'
  for(let k=s.wire.length-1;k>=0;k--){
   const fact=s.wire[k]
   const b=add(list,'button',T('Giorno ','Day ')+(fact.day+1)+' • '+site(fact.place),()=>next(k,null))
   add(b,'small',fact.broadcast!=null?T('In onda','On air'):fact.verified!=null?T('Verificata','Verified'):T('Da verificare','Unconfirmed'))
   if(k===key)b.className='selected'
  }
  const people=s.town.flatMap((r,i)=>r.news.some(v=>v.key===key)?[i]:[])
  const here=i=>townWhere(s,i)===s.place
  people.sort((x,y)=>Number(here(y))-Number(here(x)))
  const i=people.includes(focus)?focus:people.find(j=>j!==f.who)??people[0]
  focus=i
  for(const j of people){
   const b=add(others,'button',residents[j].name,()=>next(key,j))
   add(b,'small',here(j)?T('Qui vicino','Nearby'):townNow(s,j))
   if(j===i)b.className='selected'
  }
  const r=s.town[i],v=r.news.find(x=>x.key===key),c=add(card,'canvas','');c.width=320;c.height=200
  const paint=townPhoto(c,i)
  function frame(){if(!c.isConnected||!portal.open)return;paint();if(moving)setTimeout(()=>requestAnimationFrame(frame),95)}
  requestAnimationFrame(frame)
  add(card,'b',residents[i].name+' • '+T('Opinione del Doc ','Opinion of Doc ')+opinion036(s,i))
  add(card,'blockquote','«'+wording036(f,v)+'»')
  if(v.old)add(card,'small',T('Prima diceva «','Earlier account “')+wording036(f,{mode:v.old})+T('»','”'))
  if(v.asked!=null){
   if(v.via>=0)add(card,'button',T('Me l’ha detto ','I heard it from ')+residents[v.via].name,()=>next(key,v.via))
   else add(card,'p',T('Testimonianza diretta','Firsthand account'))
   if(v.cover)add(card,'p',T('Mi ha chiesto di non fare nomi.','I was asked to keep names out of this.'))
  }
  if(f.verified!=null){
   add(card,'small',T('Riscontro • ','Verified • ')+wording036(f,{mode:0}))
   if(v.twist)add(card,'p',T('La versione è stata alterata di proposito.','The account was deliberately altered.'))
  }
  if(f.broadcast!=null)add(card,'b',T('Comunicato KBUG • Giorno ','KBUG bulletin • Day ')+(f.broadcast+1))
  else{
   action(card,base+i,T('Chiedi la fonte','Ask for source'))
   action(card,base+40+i,T('Chiarisci in privato','Correct privately'))
   if(!here(i))add(card,'button',T('Raggiungi ','Locate ')+residents[i].name,()=>locate(townWhere(s,i)||r.leg.to))
   const dest=f.verified!=null?28:f.place
   if(dest!==s.place)add(card,'button',(f.verified!=null?T('Trasmetti da ','Broadcast from '):T('Cerca riscontri • ','Check at '))+site(dest),()=>locate(dest))
   else if(f.verified==null)action(card,base+80,T('Verifica sul posto','Check the scene'))
   else if(pressAllowed036(s,base+81))action(card,base+81,T('Informa tutto il paese','Tell the whole town'))
   else if(pressReady036(s))add(card,'small',T('KBUG è fuori servizio.','KBUG is offline.'))
   if(!pressReady036(s))add(card,'p',T('Serve mezz’ora libera fuori dalle scene obbligatorie.','You need half an hour outside scripted scenes.'))
  }
  add(card,'button',T('Apri scheda','Open profile'),()=>{close();openTown(i)})
 }
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
