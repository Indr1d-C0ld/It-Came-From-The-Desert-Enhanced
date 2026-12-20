const portal=document.createElement('dialog')
portal.style.cssText='padding:0;width:min(1240px,99vw);max-width:99vw;height:96svh;max-height:96svh;background:#100e15;border:1px solid #aa7760'
portal.oncancel=e=>e.preventDefault()
document.body.append(portal)
function expeditionLabel(s){
 $('#stamp').textContent=T('SEGNALE 57   /   LA DISCESA','SIGNAL 57   /   THE DESCENT')
 if(s.phase===2){
  const n=s.wins.filter(Boolean).length
  $('nav button small').textContent=T('Spedizione · bonus +','Expedition · bonus +')+n
  $('#brief').textContent=T('Entra nel nido per affrontare due livelli giocabili. Ogni prova superata aggiunge una vita, due getti e sei secondi di fuga.','Enter the nest for two playable floors. Each passed test adds one health point, two bursts and six seconds to escape.')
 }
 if(typeof liveRadio!=='undefined'){
  document.title=$('h1').textContent=T('Radio Buio','Dark Radio')
  if(!s.phase&&s.day%5===0&&!s.threads[chapter(s)].helped)$('#hint').textContent+=T(' Aiuta il contatto oggi per ottenere un getto in più al pozzo nove.','Help your contact today for an extra burst at shaft nine.')
  $('#stamp').textContent=T('SEGNALE 57   /   RADIO BUIO','SIGNAL 57   /   DARK RADIO')
  if(s.phase===2)$('#brief').textContent+=T(' Promesse mantenute — ',' Promises kept — ')+pledges(s)+T('. Il minatore offre un getto extra per ciascuna.','. The miner offers one extra burst per promise.')
  if(s.expedition===1){
   $('#line').firstChild.textContent+=s.rescues&1?T(' Il minatore del pozzo nove raggiunge il paese. Nella fodera del casco conserva la foto dei figli.','The miner from shaft nine makes it home. Under his helmet he carries a photo of his children.'):T(' Alla centrale aspettano ancora la chiamata dal pozzo nove.','Dispatch is still waiting for a call from shaft nine.')
   if(s.rescues&2)$('#line').firstChild.textContent+=T(' A mezzanotte KBUG capta il richiamo del diversivo, trenta metri sotto la sabbia.','At midnight KBUG picks up the decoy call, a hundred feet below the sand.')
  }
 }
 if(s.expedition===-1)$('#line').firstChild.textContent=T('Il collegamento si interrompe nelle gallerie. Sul nastro resta solo il canto della regina.','The link goes dead underground. Only the queen’s song remains on tape.')
}
function pledges(s){return s.threads.filter(q=>q.helped).length}
function launchExpedition(plan){
 if(portal.open)return
 const config={cans:state.fuelClub?.left||0,support:pledges(state),seed:state.seed,it:it,audio:sound,bonus:state.wins.filter(Boolean).length,run:[state.seed,...state.log].join('-')}
 const frame=document.createElement('iframe')
 if(plan){
  config.plan=plan;config.run+='-route-'+plan.pair
  frame.dataset.pair=String(plan.pair)
 }
 frame.title=T('Sottoterra','Underground')
 frame.style.cssText='border:0;width:100%;height:100%;display:block'
 frame.srcdoc=expeditionPage.replace('<script>',()=>'<script>window.expedition='+JSON.stringify(config)+';')
 portal.replaceChildren(frame);portal.showModal();frame.focus()
}
window.finishExpedition=(source,result,italian,audio,flags)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||state.phase!==2||![-2,-1,0,1].includes(result))return
 const route=portal.firstChild.dataset.pair
 portal.close();portal.replaceChildren()
 it=italian;sound=audio
 if(result){
  const id=result===1?(typeof liveRadio!=='undefined'&&flags?24+flags:23):24
  act(route===undefined?id:700+Number(route)*5+id-23)
 }
 else draw()
}
