const names040=['Otis Bell','Ruth Vega','Iris Ward']
function status040(f){
 return ({work:T('Di turno','On duty'),safe:T('In salvo','Safe'),missing:T('Ricerche in corso','Missing'),dead:T('In memoria','In memory')})[f.stage]
}
function button040(s,button){
 if(aiming||s.visit)return
 const f=s.legacies.find(v=>v.stage==='missing')||s.legacies.find(v=>v.k===active035(s)?.room)
 const final=s.phase>=2
 button(final?T('Epiloghi del paese','Town epilogues'):T('Ciò che resta di noi','What remains of us'),
  f?names040[f.k]+' · '+status040(f):T('Turno di notte','Night shift'),()=>open040(final?3:f?.k??0),true)
 if(f||final)$('nav').prepend($('nav').lastChild)
}
function scene040(c,k){
 const room=rooms040[k],raw=atob(room.data)
 c.width=320;c.height=200
 const g=c.getContext('2d'),im=g.createImageData(320,200)
 for(let p=0;p<64000;p++)im.data.set([...room.palette[raw.charCodeAt(p)],255],4*p)
 g.putImageData(im,0,0)
}
function epilogue040(s,i){
 const r=s.town[i],f=s.legacies.find(x=>x.heir===i)
 const lines=[r.done!=null?townText(i,3):T('È rimasto un progetto sul tavolo. ','One plan stayed on the table. ')+townText(i,0)+'.']
 if(f){
  const n=names040[f.k]
  if(f.stage==='dead')lines.push(T('Ha perso ','Lost ')+n+'.')
  if(f.how==='friend')lines.push(T('Ha riportato a casa ','Brought home ')+n+'.')
  if(f.end===4)lines.push(T('Conserva ancora il ricordo di ','Still keeps a memento of ')+n+'.')
  else if(f.end===5)lines.push(T('Non compra più lo Star.','No longer buys the Star.'))
  else if(f.feud)lines.push(T('Resta un conto aperto con ','There is unfinished business with ')+residents[f.rival].name+'.')
  else if(f.comfort)lines.push(T('Ricorda il silenzio del Doc mentre raccontava del rogo.','Remembers Doc listening in silence to the story of the fire.'))
 }
 if(r.file?.closed===6)lines.push(T('Wells ha usato il reperto per la ronda di ','Wells used the exhibit for the watch at ')+site(r.file.target)+'.')
 if(r.file?.closed===7)lines.push(T('Ha riavuto un oggetto che credeva perduto.','Got back a keepsake once thought lost.'))
 if(r.file?.closed===8)lines.push(T('Il ricatto ha diviso due persone.','Blackmail drove two people apart.'))
 for(const v of s.shadows){
  if(v.target===i&&v.closed)lines.push(v.closed.k===4?T('Ha accettato un accordo sulle scorte.','Agreed to settle the dispute over supplies.'):v.lie?T('Lo Star ha pubblicato la smentita.','The Star cleared their name.'):T('Il registro dei camion ha fatto il giro del paese.','The truck log made the rounds in town.'))
  if(v.scout===i&&v.closed?.by===i)lines.push(v.closed.k===3?T('Ha firmato l’inchiesta sui camion.','Signed the story about the trucks.'):T('Ha evitato uno scandalo sulle scorte.','Averted a scandal over supplies.'))
 }
 if(r.betrayed)lines.push(T('Non ha perdonato il Doc.','Never forgave Doc.'))
 else if(r.kept!=null)lines.push(T('Il segreto affidato al Doc è rimasto al sicuro.','Doc kept the secret safe.'))
 if(r.story.outcome==='pact'||r.story.outcome==='rift')lines.push((r.story.outcome==='pact'?T('Ha stretto un patto con ','Made a pact with '):T('Ha rotto con ','Fell out with '))+residents[r.story.partner].name+'.')
 return lines.join(' ')
}
function open040(k){
 if(portal.open||aiming||state.visit)return
 const s=state,page=document.createElement('section')
 page.id='night040'
 function add(parent,tag,text='',click){
  const e=document.createElement(tag);e.textContent=text;parent.append(e)
  if(click)e.onclick=click
  return e
 }
 function close(){portal.close();portal.replaceChildren()}
 function refresh(j){close();open040(j)}
 function map(p){close();showMap.click();selectPlace(p)}
 add(page,'style',`
 #night040{padding:clamp(10px,2vw,25px);background:#141725;color:#f6ddbc;min-height:100%;font:16px/1.48 monospace}
 #night040 header,#night040 .tabs{display:flex;align-items:center;gap:7px;flex-wrap:wrap;margin-bottom:12px}
 #night040 h2{color:#ffbd75;font:italic bold clamp(26px,4vw,47px) Georgia;margin:0 auto 0 0}
 #night040 button{font:inherit;text-align:left;white-space:normal;background:#252839;color:#ffe9ca;padding:8px;border:1px solid #86574a;cursor:pointer;margin:3px 0}
 #night040 button:hover,#night040 .on{background:#713e36;border-color:#ffc083}
 #night040 article{display:grid;grid-template-columns:58% minmax(0,1fr);gap:18px;border-top:2px solid #bf734c;padding-top:16px}
 #night040 canvas{width:100%;height:auto;max-height:none;display:block;image-rendering:pixelated}
 #night040 aside{padding:16px;background:#282432;border-top:4px solid #cd8555}
 #night040 b{color:#8edfcf;display:block}#night040 h3{margin:0 0 7px;font: bold 27px Georgia;color:#ffbe7f}
 #night040 blockquote{margin:10px 0;font:italic 20px/1.4 Georgia;color:#fbdab4}
 #night040 p{margin:9px 0}#night040 .act{color:#aff4d5;border-color:#539785;display:block}
 #night040 .credits{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(290px,100%),1fr));gap:12px}
 @media(max-width:740px){#night040 article{display:block}#night040 aside{margin-top:12px}}
 `)
 const head=add(page,'header')
 add(head,'h2',T('Ciò che resta di noi','What remains of us'))
 add(head,'b',T('Giorno ','Day ')+(s.day+1)+' · '+roadClock(roadNow(s)/60))
 add(head,'button',T('Chiudi','Close'),close)
 const tabs=add(page,'div');tabs.className='tabs'
 for(const f of s.legacies){
  const b=add(tabs,'button',names040[f.k]+' · '+status040(f),()=>refresh(f.k))
  if(f.k===k)b.className='on'
 }
 if(s.phase>=2)add(tabs,'button',T('Epiloghi • 38','Epilogues • 38'),()=>refresh(3))
 if(k===3){
  const credits=add(page,'div');credits.className='credits'
  s.town.forEach((r,i)=>{
   const card=add(credits,'aside')
   card.append(photo038(residents[i].sites[0],i))
   add(card,'h3',residents[i].name);add(card,'p',epilogue040(s,i))
  })
 }else{
  const f=s.legacies[k],a=s.alarms.find(v=>v.room===k),friend=residents[f.heir].name,rival=residents[f.rival].name
  const ids=orders040(s,f),row=add(page,'article'),left=add(row,'div'),right=add(row,'aside')
  const c=add(left,'canvas');scene040(c,k)
  const item=T(['Bobina magnetica','Negativo','Fiore pressato'],['Tape reel','Negative','Pressed flower'])[k]
  const intro=T(['Registro le voci di chi chiama dopo mezzanotte. C’è chi riattacca appena rispondo.','Sviluppo le foto al buio. Quella di ieri non la mando in stampa.','Non c’è un fiore nell’erbario che cresca lontano dall’acqua. Guarda la data.'],['I tape the midnight callers. Some hang up the moment I answer.','I develop my pictures in the dark. Yesterday’s shot won’t go to press.','Every flower in my book needs water. Look at the date.'])[k]
  if(!f.taken)add(left,'blockquote','«'+intro+'»')
  add(left,'b',names040[k]+' · '+site(rooms035[k].place))
  add(left,'p',T('Casa • ','Home • ')+site(f.home))
  if(s.phase>=2){
   const after=f.stage==='safe'
    ?T(['Otis riapre il centralino. Da allora lascia sempre qualche secondo di silenzio prima di parlare.','Ruth torna in camera oscura. Appende la prima foto del paese dopo il rogo.','Iris porta in laboratorio una cassetta di germogli. Sui cartellini c’è la data del salvataggio.'],['Otis returns to the switchboard. From then on he waits a few seconds before speaking.','Ruth goes back to her darkroom and hangs up her first picture of the town after the fire.','Iris carries a tray of seedlings to the lab. Each label bears the date of the rescue.'])
    :T(['Alla KBUG il turno di mezzanotte resta vuoto.','La luce rossa si spegne. Nessuno sviluppa gli ultimi scatti di Ruth.','Una vicina apre la serra ogni mattina per dare acqua alle piante di Iris.'],['The midnight shift at KBUG stays vacant.','The red light goes out. Nobody develops Ruth’s last pictures.','A neighbor opens the greenhouse every morning to water Iris’s plants.'])
   add(left,'blockquote',after[k])
  }
  function job(n,label){
   if(!ids.includes(n))return
   const act=()=>{
    if(decide(s,120000+k*10+n)){close();play('click');draw();open040(k)}
   }
   const b=add(right,'button',label+' · '+(n===0?60:30)+' min',act)
   b.className='act';b.dataset.legacy=n
   if(n===2){
    const [x,y,w,h]=[[30,128,122,63],[145,155,121,40],[119,132,90,64]][k]
    const hit=e=>{const box=c.getBoundingClientRect(),u=(e.clientX-box.left)*320/box.width,v=(e.clientY-box.top)*200/box.height;return u>=x&&u<=x+w&&v>=y&&v<=y+h}
    c.onmousemove=e=>{c.style.cursor=hit(e)?'pointer':'default'}
    c.onclick=e=>{if(hit(e))act()}
   }
  }
  add(right,'h3',names040[k]);add(right,'b',status040(f))
  add(right,'button',friend+' · '+townNow(s,f.heir),()=>{close();openTown(f.heir)})
  if(f.stage==='work'){
   add(right,'p',T('In caso di incendio, avvisa la squadra dal registro incendi. Il preavviso permette di evacuare anche se perdi il locale.','In a fire, warn the crew through the fire log. A warning allows evacuation even if you lose the building.'))
   if(a.day===s.day)add(right,'button',T('Registro incendi','Fire log'),()=>{close();board035()})
  }else if(f.stage==='missing'){
   add(right,'p',T('Dopo il rogo nessuno ha risposto all’appello da questa casa. Cerca sul posto o invia una squadra con un ricambio entro le 21 del giorno ','No answer from this house after the fire. Search in person or send a crew with one spare part by 9 PM on day ')+(f.due+1)+'.')
   if(f.trip===s.day)add(right,'p',friend+T(' prova a raggiungere la casa.',' is trying to reach the house.'))
   if(!s.valley?.stock)add(right,'p',T('Per inviare i soccorsi procurati un ricambio sulla mappa.','Collect a spare part on the map to dispatch the crew.'))
   job(0,T('Cerca nella casa','Search the house'));job(1,T('Invia soccorsi • −1 ricambio','Send crew • −1 part'))
  }else{
   const fate={call:T('Evacuazione dopo la chiamata.','Evacuated after the call.'),fire:T('Fuoco domato in tempo.','Fire controlled in time.'),friend:friend+T(' ha effettuato il salvataggio.',' came to the rescue.'),radio:T('La squadra ha risposto alla radio.','The crew answered the radio.'),doc:T('Hai trovato una via di uscita.','You found a way out.')}
   add(right,'p',T('Giorno ','Day ')+(f.report+1)+' · '+(fate[f.how]||T('Il medico ha confermato il decesso per le ferite riportate nel rogo.','The doctor confirmed death from injuries sustained in the fire.')))
   if(f.resolve)add(right,'p',friend+T(' ha ritrovato la forza di riprendere il progetto.',' found the strength to resume work.'))
   if(f.feud&&!f.end)add(right,'p',friend+T(' incolpa ',' blames ')+rival+'.')
   if(f.comfort){
    add(right,'b',friend)
    add(right,'blockquote','«'+T(['La voce sul nastro è la mia. Quella notte ho riattaccato. Se solo gli avessi detto di uscire.','Ruth voleva che passassi a prenderla. Le ho risposto che mi costava troppa benzina.','Iris mi aveva lasciato la chiave della serra. È ancora qui, nella tasca del cappotto.'],['That’s my voice on the tape. I hung up that night. I wish I’d told him to get out.','Ruth asked for a lift. I told her I couldn’t spare the gas.','Iris left me the greenhouse key. It’s still here in my coat pocket.'])[k]+'»')
   }
   job(3,T('Ascolta il rimorso','Hear the regrets'))
   if(!f.taken){
    add(right,'p',T('Cerca in casa • ','Look inside • ')+item)
    job(2,T('Recupera • ','Collect • ')+item)
   }else{
    add(right,'b',item+T(' • giorno ',' • day ')+f.taken)
    const secret=T(['ha chiesto di spegnere la sirena per sentire una voce nel fruscio.','ha portato via una cassa prima che arrivasse la polizia.','ha attinto acqua dal pozzo che tutti credevano asciutto.'],['asked to silence the siren to hear a voice in the static.','carried a crate away before the police arrived.','drew water from the well everyone thought was dry.'])[k]
    const confession=add(left,'blockquote','«'+rival+' '+secret+T(' Promettimi che ne parlerai solo con ',' Promise to tell only ')+friend+'.»')
    c.after(confession)
    if(f.fee)add(right,'p',T('Compenso dello Star • +1 ricambio','Star payment • +1 part'))
    if(f.end)add(right,'b',f.end===4?T('Promessa mantenuta','Promise kept'):T('Pubblicato sullo Star','Printed in the Star'))
    else{
     add(right,'p',T('Consegna il ricordo in privato per ricucire i rapporti o rendi pubblico il segreto allo Star. Perderai la fiducia di ','Return the keepsake privately to mend ties or publish at the Star and lose the trust of ')+friend+'.')
     job(4,T('Mantieni la promessa','Keep the promise'));job(5,(s.valley?.stock??0)<6?T('Pubblica • +1 ricambio','Publish • +1 part'):T('Pubblica • scorte piene','Publish • stock full'))
     if(s.place!==33&&valleyReady(s))add(right,'button','↗ '+site(33),()=>map(33))
    }
   }
  }
  if(s.phase>=2&&!f.end&&f.stage!=='work')add(right,'b',T('Il tempo per intervenire è finito.','The time to intervene has passed.'))
  if(f.stage!=='work'&&!f.taken&&valleyReady(s)){
   if(s.place!==f.home)add(right,'button','↗ '+site(f.home),()=>map(f.home))
   if(!clear039(s,f.home))add(right,'p',T('Accesso alla casa bloccato.','Access to the house is blocked.'))
  }
 }
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
