function canFly(s){
 return canDeploy(s)&&!s.flights?.some(f=>f.chapter===chapter(s))
}
function hasRecon(s){
 return !!s.flights?.some(f=>f.chapter===chapter(s)&&f.id===90)
}
function flightLog(id){
 return id===90?T('Fotografie consegnate. Un jet in più per il convoglio.','Photos delivered. One extra jet for the convoy.'):T('Volo interrotto. Nessuna fotografia recuperata.','Flight aborted. No photos recovered.')
}
function flightPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Ali sulla valle','Wings over the Valley')
 if(!aiming&&canFly(s))button(T('Volo di ricognizione','Recon flight'),T('Jet +1 · 0 h','Jet +1 · free'),launchFlight,true)
}
function launchFlight(){
 if(aiming||portal.open||!canFly(state))return
 const config={seed:state.seed,chapter:chapter(state),it,sound,moving}
 const f=document.createElement('iframe')
 f.title=T('Ricognizione','Reconnaissance')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=flightPage.replace('<script>',()=>'<script>window.flightConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishFlight=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canFly(state)||![0,90,91].includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
