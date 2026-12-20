function canDeploy(s){
 return !s.phase&&!(s.mask&34)&&shift(s).damage>0&&!s.fronts?.some(f=>f.chapter===chapter(s))&&!active(s)&&!admitted(s)&&!interruption(s)
}
function frontResult(s,id){
 const region=shift(s).region
 ;(s.fronts??=[]).push({chapter:chapter(s),day:s.day,region,id})
 s.mask|=id===80?34:2
 s.place=[6,37,13][region]
 event(s,'front',id,region)
}
function frontLog(id){
 return T(['Il convoglio passa indenne. Raid fermato.','Un carro perduto. Danni ridotti di uno.','La colonna si ritira. Il raid passa.'],['The convoy gets through. Raid stopped.','One tank lost. Damage reduced by one.','The column retreats. The raid gets through.'])[id-80]
}
function frontPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Fronte di sabbia','Sand Front')
 if(!aiming&&canDeploy(s)){
  button(T('Schiera i carri','Deploy tanks'),area(shift(s).region)+(typeof hasRecon==='function'&&hasRecon(s)?' · Jet × 3':'')+T(' · 1 turno',' · 1 turn'),deploy)
 }
 if(s.phase===3&&s.fronts){
  const n=s.fronts.filter(f=>f.id===80).length
  const p=document.createElement('p')
  p.textContent=T('Sul retro della foto, il sergente ha segnato i convogli rientrati senza perdite. ','On the back of the photo the sergeant tallied the convoys that returned without losses. ')+n+' / '+s.fronts.length
  $('#line').append(p)
 }
}
function deploy(){
 if(portal.open||aiming||!canDeploy(state))return
 const d=shift(state),config={seed:(state.seed+state.day*7919)%1000000,region:d.region,recon:typeof hasRecon==='function'&&hasRecon(state),storm:!!d.storm,it,sound,moving}
 const f=document.createElement('iframe')
 f.title=T('Difesa del distretto','District defense')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=frontPage.replace('<script>',()=>'<script>window.frontConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishFront=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canDeploy(state)||![0,80,81,82].includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
