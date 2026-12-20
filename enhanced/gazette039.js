function column039(s,button){
 if(aiming||s.visit||!s.shadows?.length)return
 button(T('Le ombre di Lizard Breath','Shadows of Lizard Breath'),s.shadows.filter(f=>!f.closed).length+T(' inchieste aperte',' open investigations'),()=>archive038(-s.shadows.length),true)
 $('nav').prepend($('nav').lastChild)
}
function gazette039(s,index,page,add,locate,person){
 const shelf=add(page,'div','');shelf.className='shelf'
 const tabs=add(shelf,'div',''),doc=add(shelf,'div',''),ops=add(shelf,'aside','')
 tabs.className='tabs';doc.className='paper'
 const name=i=>i<0?T('Doc','Doc'):residents[i].name
 const goods=T(['Benzina','Batterie','Acqua potabile','Ricambi radio'],['Gasoline','Batteries','Drinking water','Radio parts'])
 function display(j){
  tabs.replaceChildren();doc.replaceChildren();ops.replaceChildren()
  s.shadows.forEach((v,n)=>{
   const tab=add(tabs,'button','№ '+(n+1)+' · '+goods[v.kind]+(v.closed?' ✓':''),()=>display(n))
   if(n===j)tab.className='selected'
  })
  const f=s.shadows[j],{target,a,b,scout,log,copy,place,closed}=f,ids=orders039(s,f)
  const culprit=f.lie?b:target
  function go(p){if(p!==s.place&&valleyReady(s))add(ops,'button','↗ '+site(p),()=>locate(p))}
  function job(k,title){
   if(!ids.includes(k))return
   const btn=add(ops,'button',title+' · 30 min',()=>{
    if(decide(s,110000+10*j+k)){play('click');draw();display(j)}
   })
   btn.className='do';btn.dataset.shadow=k
  }
  add(doc,'div','LIZARD BREATH STAR   /   '+T('GIORNO ','DAY ')+(f.day+1)).className='stamp'
  add(doc,'h3',T('Ronda senza scorte · ','Watch supplies missing · ')+goods[f.kind])
  add(doc,'p',name(a)+T(' sostiene che il carico sia uscito senza permesso.',' says the shipment left without clearance.'))
  const strip=add(doc,'div','');strip.style.cssText='display:flex;gap:4%;margin:12px 0'
  for(const [i,title] of [[a,T('TESTIMONE','WITNESS')],[target,T('SOTTO ACCUSA','ACCUSED')]]){
   const half=add(strip,'div','');half.style.width='48%'
   const c=photo038(residents[i].sites[0],i);half.append(c)
   c.style.cssText='width:100%;border:4px solid #fff3d4;box-sizing:border-box'
   const cap=add(half,'button',title+' · '+name(i),()=>person(i))
   cap.style.cssText='background:none;border:none;color:#762d24;padding:1px;font:bold 15px monospace;overflow-wrap:anywhere'
  }
  add(doc,'p','«'+T('Ho visto ','I saw ')+name(target)+T(' al volante. Riconoscerei quel camion anche al buio.»',' behind the wheel. I’d know that truck in the dark.»'))
  if(f.talk)add(doc,'p','«'+T('Il numero sulla portiera? LB–','The number on the door? LB–')+f.serial+T('. Me lo sono scritto sul polso.»','. I wrote it on my wrist.»'))
  if(f.talk===2)add(doc,'p','«'+T('Se salta fuori il nome di ','If you see the name ')+name(b)+T(', vieni prima da me. Niente giornali, intesi?»',', come to me first. Keep it out of the paper, okay?»'))
  const credit=v=>' · '+name(v.by)+' / '+T('g. ','day ')+(v.day+1)
  add(doc,'b',T('REGISTRO DEL CANCELLO','GATE LOG')+(log?credit(log):''))
  add(doc,'p',log?site(place)+' · LB–'+f.serial+' · '+goods[f.kind]:T('Pagina mancante','Page missing'))
  add(doc,'b',T('COPIA CARBONE','CARBON COPY')+(copy?credit(copy):''))
  if(copy){
   const entries=[[f.serial,culprit],[100+(f.serial+37)%900,f.lie?target:b]]
   for(const [plate,i] of entries.sort((u,v)=>u[0]-v[0]))
    add(doc,'div','LB–'+plate+' · '+T('Conducente ','Driver ')+name(i))
  }else add(doc,'p',T('In archivio allo Star','On file at the Star'))
  if(log&&copy){
   add(doc,'div',f.lie?T('FALSA ACCUSA','FALSE ACCUSATION'):T('RISCONTRO POSITIVO','ACCOUNT CONFIRMED')).className='stamp'
   if(f.lie)add(doc,'p',name(a)+T(' ha mentito per proteggere ',' lied to protect ')+name(b)+'. '+T(['Sono parenti.','Lavorano insieme.','I due si vedono di nascosto.'],['They are relatives.','They work together.','They meet in secret.'])[f.link])
  }
  if(closed){
   if(f.restored!=null)add(ops,'p',T('Scorte restituite. Ronda +3 il giorno ','Supplies returned. Watch +3 on day ')+(f.restored+1))
   add(ops,'b',T('CHIUSA • GIORNO ','CLOSED • DAY ')+(closed.day+1))
   add(ops,'p',name(closed.by)+(closed.k===3?T(' ha pubblicato il nome del conducente.',' published the driver’s name.'):T(' ha mediato un accordo privato.',' brokered a private settlement.')))
   return
  }
  add(ops,'b',T('INDAGA','ON THE CASE'))
  add(ops,'button',name(scout)+' · '+townNow(s,scout),()=>person(scout))
  if(f.refuge&&s.day===f.day+1)add(ops,'p',name(target)+T(' evita i soliti posti. Cerca qui.',' is lying low. Look here.'))
  if(f.refuge&&s.day===f.day+1)go(f.refuge)
  if(!pressReady036(s))add(ops,'p',T('Serve mezz’ora libera fuori dalle scene obbligatorie.','You need half an hour outside scripted scenes.'))
  if(!log){add(ops,'b',T('CERCA IL REGISTRO','FIND THE LOG'));go(place);job(0,T('Esamina il registro','Read the log'))}
  if(!copy){add(ops,'b',T('CERCA LA COPIA','FIND THE COPY'));go(33);job(1,T('Ritira la copia','Collect copy'))}
  if(f.talk<2){
   add(ops,'b',T('DOMANDE • ','QUESTIONS • ')+(2-f.talk))
   job(2,f.talk?T('Chiedi una tregua','Request a truce'):T('Chiedi del camion','Ask about the truck'))
   if(!ids.includes(2))add(ops,'button',name(a)+' · '+townNow(s,a),()=>person(a))
  }
  if(log&&copy){
   add(ops,'b',T('DECIDI','DECIDE'))
   add(ops,'p',T('Pubblica allo Star e perderai la fiducia del conducente. Oppure incontra la persona accusata e ricuci lo strappo.','Publish at the Star and lose the driver’s trust. Or meet the accused to mend ties.'))
   go(33);job(3,T('Pubblica','Publish'));job(4,T('Media in privato','Settle privately'))
   if(!ids.includes(4))add(ops,'button',name(target)+' · '+townNow(s,target),()=>person(target))
  }
  if([place,33].includes(s.place)&&!clear039(s,s.place))add(ops,'p',T('Accesso bloccato.','Access blocked.'))
  if(deadline039(f)<15)add(ops,'p',name(scout)+T(' potrà chiudere il caso dalla sera del giorno ',' may close the case from the evening of day ')+(Math.max(s.day,deadline039(f))+1)+'. '+(f.talk?T('Hai ottenuto un giorno in più.','You bought an extra day.'):T('La prima domanda ti dà un giorno in più.','Your first question buys a day.')))
 }
 display(index)
}
