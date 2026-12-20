function canPatrol(s){
 return !!(s.decree||s.generalAlert)&&s.day>=8&&s.hour===15&&!s.phase&&!admitted(s)&&!interruption(s)&&!s.patrols?.some(p=>p.day===s.day)
}
function patrolOrders(s){
 const plan=patrolPlan(s.seed,s.day),ids=[]
 for(let i=1;i<=255;i++)if([0,2,4,6].every(k=>((i>>k)&3)<=plan.sites.length))ids.push(i+150)
 return ids
}
function patrolResult(s,id){
 const plan=patrolPlan(s.seed,s.day),r=patrolRun(plan,id-150),before=damage(s)
 const w=s.kbug?.watch
 if(w&&!w.result&&plan.sites.some((x,i)=>x.id===w.place&&r.scores[i]>=x.need)){
  w.support=true;w.power+=25
 }
 const d=shift(s);d.damage=Math.max(0,d.damage-r.block)
 const extra=Number(r.supply&&s.ammo<4)
 s.ammo+=extra;s.place=32
 ;(s.patrols??=[]).push({day:s.day,id,held:r.held})
 event(s,'patrol',r.held,plan.sites.length,before-damage(s),extra)
}
function patrolPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Le ultime sette notti','The Last Seven Nights')
 if(!aiming&&canTakeTape(s))button(T('Il nastro della statale','Highway tape'),T('Polizia • 0 ore','Police • 0 hours'),openWreckTape,true)
 if(!aiming&&canPatrol(s)){
  button(T('Schiera le pattuglie','Deploy patrols'),T('Comando • 0 ore','Command • 0 hours'),openPatrol,true)
  $('nav').prepend($('nav').lastChild)
 }
 if(s.phase===3&&s.patrols){
  const n=s.patrols.reduce((sum,p)=>sum+p.held,0)
  const p=document.createElement('p')
  p.textContent=T('Sul registro dello sceriffo, accanto ai luoghi difesi, conto le stelle a matita. ','I count the pencilled stars beside the places defended in the sheriff’s ledger. ')+n+T(' presidi riusciti.',' successful deployments.')
  $('#line').append(p)
 }
}
function openPatrol(){
 if(aiming||portal.open||!canPatrol(state))return
 const config={it,sound,moving,day:state.day,seed:state.seed,hit:damage(state),ammo:state.ammo}
 const f=document.createElement('iframe')
 f.title=T('Pattuglie','Patrols')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=patrolPage.replace('<script>',()=>'<script>window.patrolConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closePatrol=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canPatrol(state)||id&&!patrolOrders(state).includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
function canTakeTape(s){
 return s.day===3&&!s.phase&&!s.wreckTape&&!admitted(s)&&!interruption(s)&&!s.files?.[1]&&!s.flights?.some(f=>f.id===90)
}
function openWreckTape(){
 if(aiming||portal.open||!canTakeTape(state))return
 const f=document.createElement('iframe')
 f.title=T('Il nastro della statale','Highway tape')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=wreckPage.replace('<script>',()=>'<script>window.wreckConfig='+JSON.stringify({it,sound,moving})+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closeWreck=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canTakeTape(state)||![0,145].includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
