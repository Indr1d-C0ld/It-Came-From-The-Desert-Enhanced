function needsSearch(s){return s.neptune?.path===411&&s.neptune.duel!==412}
function neptuneChoices(s){
 if(s.phase||active(s)||admitted(s)||interruption(s))return []
 const n=s.neptune
 if(s.day===4&&!n)return [410,411]
 if(s.day===5&&n?.path===411&&!n.duel)return [412,413,414]
 if(s.day===6&&n&&!n.found&&(!needsSearch(s)||s.hour===9))return [415]
 return []
}
function neptuneResult(s,id){
 if(id<412){s.neptune={path:id};s.place=27}
 else if(id<415){
  s.neptune.duel=id;s.place=27
  if(id===413)s.cutInjury=true
 }else{
  s.neptune.found=true;s.place=24
  if(needsSearch(s))s.hour=15
  const clue=s.days[7].clue
  if(!s.intel[1].includes(clue))s.intel[1].push(clue)
 }
 event(s,'neptune',id,s.days[7].clue)
}
function neptuneLog(id,clue){
 if(id===415)return T('Jackie • Frequenza esclusa ','Jackie • Ruled out ')+candidate(1,clue)
 return T(['Jackie ha la chiave dell’uscita di servizio. Rientro previsto il giorno 7.','Liquido del capanno inviato a Wells. Torna da Billy Bob domani.','Jackie è al sicuro. Parlate il giorno 7.','Billy Bob ti ha ferito. Ricovero al Melville. Cerca Jackie alla cava il giorno 7.','Ti ritiri dal duello. Cerca Jackie alla cava il giorno 7.'],['Jackie has the service door key. Expect her back on day 7.','Fluid sent to Wells. Return to Billy Bob tomorrow.','Jackie is safe. Talk on day 7.','Billy Bob injured you. Admitted to Melville. Search the quarry on day 7.','You withdrew. Search the quarry on day 7.'])[id-410]
}
function neptunePanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La figlia di Nettuno','Neptune’s Daughter')
 if(!aiming&&neptuneChoices(s).length){
  const search=s.day===6&&needsSearch(s)
  button(s.day===4?T('Società di Nettuno','Neptune Society'):s.day===5?T('Affronta Billy Bob','Confront Billy Bob'):search?T('Cerca Jackie','Find Jackie'):T('Ascolta Jackie','Hear Jackie'),search?T('Cava • tutta la mattina','Quarry • all morning'):s.day===5?T('Rischio di ricovero','Hospital risk'):T('0 ore','0 hours'),openNeptune,true)
  $('nav').prepend($('nav').lastChild)
 }
 if(s.phase===3&&s.neptune?.found){
  const p=document.createElement('p')
  p.textContent=T('Jackie spedisce allo Star il registro delle pattuglie di suo padre. Firma col proprio nome.','Jackie sends her father’s patrol log to the Star. She signs her own name.')
  $('#line').append(p)
 }
}
function openNeptune(){
 if(aiming||portal.open||!neptuneChoices(state).length)return
 const config={it,sound,moving,seed:state.seed,day:state.day+1,search:needsSearch(state),freq:540+20*state.days[7].clue,run:state.log.join('-')}
 const f=document.createElement('iframe')
 f.title=T('La figlia di Nettuno','Neptune’s Daughter')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=neptunePage.replace('<script>',()=>'<script>window.neptuneConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closeNeptune=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||id&&!neptuneChoices(state).includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
