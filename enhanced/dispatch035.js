// Each graph follows a different set of furnishings. The first zone has cap 5.
const rooms035=[
 {place:28,owner:0,x:[196,65,112,222,141,42,172,209],y:[150,123,136,172,156,163,165,113],
  edges:['367','25','14','06','256','14','034','0'],title:['La spia resta accesa','Still on air'],
  call:['Il mixer è muto. Sul nastro gira ancora una voce.','The mixer is dead. There’s still a voice on the tape.']},
 {place:33,owner:7,x:[108,249,49,195,91,144,230,273],y:[166,114,142,163,113,139,145,158],
  edges:['245','67','04','56','025','034','137','16'],title:['Ultima edizione','Late edition'],
  call:['La rotativa si è fermata a metà del titolo. Le risme hanno preso fuoco.','The press stopped halfway through the headline. Reams of paper are burning.']},
 {place:26,owner:4,x:[164,251,73,239,124,48,199,278],y:[143,107,153,167,119,122,151,154],
  edges:['46','67','45','67','025','24','013','13'],title:['Vetro fuso','Molten glass'],
  call:['Si è spaccata la teca dei campioni. Il fuoco corre sul banco.','The specimen case shattered. Fire is running along the bench.']}
]
function schedule035(s){
 if(s.alarms)return
 const pool=[0,1,2]
 s.alarms=Array.from({length:3},(_,k)=>{
  const room=pool.splice(townRoll(s,k,140)%pool.length,1)[0]
  return {room,day:k*5+townRoll(s,k,141)%3,level:2+townRoll(s,k,142)%3}
 })
}
function active035(s){return s.alarms.find(a=>a.day===s.day&&!a.result)}
function available035(s,a){
 if(!a||!valleyReady(s))return []
 const left=300-Math.round(60*valleyTime(s)),here=s.place===rooms035[a.room].place
 const ids=[]
 if(left>=60&&here)ids.push(1100,1101)
 if(left>=30&&!a.warned)ids.push(1102)
 if(left>=30&&here&&!a.breaker)ids.push(1103)
 return ids
}
function resolve035(s,a,result,helper=null){
 const {place,owner}=rooms035[a.room],r=s.town[owner]
 a.result=result;a.helper=helper
 const ok=result==='local035'||result==='save035'
 r.mood=townLimit(r.mood+(ok?2:-2))
 if(r.done==null)r.progress=Math.max(0,r.progress+(ok?1:-2))
 if(helper!=null){
  townBond(s,owner,helper,2);townBond(s,helper,owner,1)
  s.town[helper].energy=Math.max(0,s.town[helper].energy-1)
  townRemember(s,helper,'crew035',owner,place)
 }
 if(result==='save035')r.rapport++
 if(!ok){
  a.closed=s.day+1
  const next=s.alarms.find(x=>x.day>s.day)
  if(next)next.level=Math.min(5,next.level+1)
 }
 townRemember(s,owner,result,helper,place)
 event(s,'town',owner,r.diary.length-1)
}
function incident035(s,id){
 const a=active035(s)
 if(!available035(s,a).includes(id))return false
 const end=roadNow(s)+(id<1102?60:30)
 kbugTick(s,(end-1)/60)
 valleyLedger(s).spent=(end-s.hour*60)/60
 s.log.push(id)
 if(id===1102)a.warned=true
 else if(id===1103)a.breaker=true
 else resolve035(s,a,id===1100?'save035':'lost035')
 kbugTick(s,end/60)
 return true
}
function night035(s){
 const a=active035(s)
 if(!a)return
 const {owner,place}=rooms035[a.room]
 // Only somebody who actually arrived can respond. Dispatch duties take priority.
 const volunteer=s.town.findIndex((r,i)=>i!==owner&&townWhere(s,i)===place&&
  !['radio','watch','stranded'].includes(r.purpose)&&i!==s.kbug.local&&
  r.energy>0&&r.energy+r.story.nerve+townLike(s,i,owner)+2*Number(!!a.warned)+2*Number(!!a.breaker)>=4+a.level)
 if(volunteer>=0&&!s.colony.held.includes(place))resolve035(s,a,'local035',volunteer)
 else resolve035(s,a,'lost035')
}
function closure035(s,id){return s.alarms.some(a=>a.closed===s.day&&rooms035[a.room].place===id)}
function alarmPanel035(s,button){
 if(aiming)return
 const a=active035(s)
 const done=s.alarms.filter(x=>x.result).length
 button(a?T('Incendio • ','Fire • ')+site(rooms035[a.room].place):T('Registro incendi','Fire log'),
  a?T('Intervieni entro sera','Respond before nightfall'):done+' / 3',board035,true)
 if(a)$('nav').prepend($('nav').lastChild)
}
function board035(){
 if(portal.open)return
 const s=state,a=active035(s),page=document.createElement('section')
 page.id='switchboard'
 function add(el,tag,text,fn){
  const n=document.createElement(tag);el.append(n);n.textContent=text
  if(fn)n.onclick=fn
  return n
 }
 function close(){portal.close();portal.replaceChildren()}
 add(page,'style',`
 #switchboard{padding:clamp(10px,3vw,34px);color:#ffdcaa;background:#15101b;font:16px/1.45 monospace;min-height:100%}
 #switchboard h2{color:#ffa35f;font:italic bold clamp(24px,4vw,48px) Georgia;margin:12px 0}
 #switchboard b{color:#8fddc6}#switchboard button{margin:4px;padding:9px;border:1px solid #ca8159;background:#502a31;color:#ffdea6;font:inherit}
 #switchboard button:hover{background:#804131}#switchboard canvas{width:100%;image-rendering:pixelated;max-height:none}
 #switchboard article{display:grid;grid-template-columns:1.35fr 1fr;gap:18px;margin:12px auto}
 #switchboard aside{border-top:3px solid #e27a47;background:#281a26;padding:16px}
 @media(max-width:720px){#switchboard article{display:block}}
 `)
 add(page,'button',T('Chiudi','Close'),close)
 add(page,'b',' KBUG  /  '+T('CENTRALINO','SWITCHBOARD')+'   '+roadClock(roadNow(s)/60))
 if(a){
  const room=rooms035[a.room],p=room.place,available=available035(s,a)
  add(page,'h2',T(...room.title))
  const row=add(page,'article',''),left=add(row,'div',''),right=add(row,'aside','')
  const c=add(left,'canvas','');c.width=320;c.height=200
  const ctx=c.getContext('2d'),bg=backs[placeTable[p].bg],raw=atob(bg.data),img=ctx.createImageData(320,200)
  for(let j=0;j<64000;j++){
   const off=raw.charCodeAt(j)*3
   for(let k=0;k<3;k++)img.data[4*j+k]=bg.palette[off+k]
   img.data[4*j+3]=255
  }
  ctx.putImageData(img,0,0)
  add(left,'p',residents[room.owner].name+'   /   «'+T(...room.call)+'»')
  add(right,'b',site(p)+' • '+T('Focolai ','Fires ')+a.level)
  add(right,'p',T('Alle 21 chi è sul posto proverà a intervenire. In caso di danni, lavori e recupero materiali si fermano domani e la prossima emergenza sarà più grave.','At 21:00 locals on site may step in. Damage halts work and salvage tomorrow and worsens the next emergency.'))
  if(a.warned)add(right,'p',T('Volontari avvisati.','Volunteers alerted.'))
  if(a.breaker)add(right,'p',T('Corrente isolata.','Power disconnected.'))
  if(!valleyReady(s))add(right,'p',T('Termina prima la scena in corso.','Finish the current scene first.'))
  else{
   if(s.place!==p)add(right,'button',T('Raggiungi sulla mappa','Find on map'),()=>{close();showMap.click();selectPlace(p)})
   if(available.includes(1100))add(right,'button',T('Entra • 1 ora','Go inside • 1 hour'),()=>{close();enter035()})
   else if(s.place===p)add(right,'p',T('Serve un’ora libera per entrare.','You need one free hour to enter.'))
   for(const id of [1102,1103])if(available.includes(id))add(right,'button',id===1102?T('Avvisa i volontari • 30 min','Alert volunteers • 30 min'):T('Isola la rete • 30 min','Disconnect power • 30 min'),()=>{close();act(id);board035()})
  }
 }
 add(page,'b',T('REGISTRO • TURNI DI NOTTE','LOG • NIGHT SHIFT'))
 const history=s.alarms.filter(x=>x.result)
 if(!history.length)add(page,'p',T('Nessun intervento concluso.','No completed calls.'))
 for(const h of history)add(page,'p',(h.day+1)+' / '+site(rooms035[h.room].place)+' • '+townLine(rooms035[h.room].owner,{what:h.result,who:h.helper}))
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
function enter035(){
 const a=active035(state)
 if(!available035(state,a).includes(1100)||portal.open)return
 const room=rooms035[a.room],f=document.createElement('iframe')
 const cfg={seed:(state.seed+37*a.day+room.place)%1000000,it,sound,moving,room,level:a.level,breaker:!!a.breaker}
 f.style.cssText='display:block;width:100%;height:100%;border:0';f.title=site(room.place)
 const fallback=document.createElement('button')
 fallback.textContent=T('Torna al paese','Return to town')
 fallback.onclick=()=>{portal.close();portal.replaceChildren()}
 f.srcdoc=incidentPage035.replace('<script>',()=>'<script>window.fireConfig='+JSON.stringify(cfg)+';')
 portal.replaceChildren(f,fallback);portal.showModal();f.focus()
 window.ready035=source=>{if(source===f.contentWindow)fallback.remove()}
 window.return035=(source,id,language,audio,session)=>{
  if(!portal.open||source!==f.contentWindow||portal.firstChild!==f||![0,110,111].includes(id))return
  portal.close();portal.replaceChildren();it=language;sound=audio
  if(id){fireMedals034(session);act(id===110?1100:1101)}else draw()
 }
}
function voice035(s,i){
 const r=s.town[i]
 const n=r.diary.findLast(e=>['listen','aid','save035','local035','lost035','crew035'].includes(e.what))
 if(!n)return townText(i,1)
 if(n.what==='listen')return T(...voices035[i])
 if(n.what==='aid')return townText(i,4)
 const helper=residents[n.who]?.name
 if(n.what==='crew035')return T('Se le mie mani tremano ancora, non dirlo a ','If my hands are still shaking, please don’t tell ')+helper+'.'
 if(n.what==='local035')return T('Ho riconosciuto una voce nel fumo. Era ','I knew that voice in the smoke. It was ')+helper+T('. A volte sbaglio a giudicare le persone.','. Sometimes I get people wrong.')
 const lost=n.what==='lost035'
 if(i===0)return lost?T('È rimasto il disco. Sul lato B si sente la puntina che salta, sempre nello stesso punto.','The record survived. On side B the needle skips in the same place every time.'):T('Mi hai salvato la voce di mia madre. Riascoltala con me, se hai un minuto.','You saved my mother’s voice. Stay a minute and listen with me.')
 if(i===7)return lost?T('Oggi scrivo il giornale a mano. Norma fa le copie con la carta carbone.','Today I write the paper by hand. Norma’s making carbon copies.'):T('Vuoi sapere cosa ho salvato per primo? La prima lettera di Norma.','Want to know what I saved first? Norma’s first letter.')
 return lost?T('Ogni provetta aveva un numero. Ora ho solo i numeri.','Every test tube had a number. Now all I have are numbers.'):T('La teca era assicurata. I quaderni di vent’anni, quelli no. Grazie.','The case was insured. Twenty years of notebooks weren’t. Thank you.')
}
