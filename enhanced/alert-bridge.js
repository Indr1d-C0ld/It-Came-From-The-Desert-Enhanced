function checkGeneralAlert(s){
 if(s.day+1!==alertDay||s.decree||s.generalAlert)return
 const car=!s.files?.every(Boolean)
 s.generalAlert={car}
 event(s,'generalAlert',car)
}
function canSalvage(s){
 return s.generalAlert?.car&&!s.generalAlert.choice&&s.day+1===alertDay&&!s.phase&&!active(s)&&!interruption(s)&&!admitted(s)
}
function salvageInfo(s){
 const d=s.days[s.day+1]
 const to=[0,1,2].filter(i=>i!==d.region).sort((a,b)=>s.blocks[b]-s.blocks[a])[0]
 return {from:d.region,to,who:d.contact}
}
function salvageResult(s,id){
 const {from,to,who}=salvageInfo(s)
 s.generalAlert.choice=id;s.place=35
 if(id===406)s.days[s.day+1].region=to
 else s.trust[who]++
 event(s,'salvage',id,id===406?from:who,to)
}
function salvageLog(id,i,j){
 return id===406?T('Il clacson devia il raid di domani • ','Horn redirects tomorrow’s raid • ')+area(i)+' → '+area(j):T('Autoradio recuperata • ','Radio salvaged • ')+namesCast[i]+T(' • Fiducia +1',' • Trust +1')
}
function alertPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La macchina del sindaco','The Mayor’s Car')
 if(s.generalAlert&&s.day+1===alertDay&&!s.phase){
  $('#report').textContent+=T(' • Allarme generale',' • General alert')
  if(!aiming&&canSalvage(s)){
   button(T('La macchina del sindaco','The mayor’s car'),T('Main Street • 0 ore','Main Street • 0 hours'),openAlert,true)
   $('nav').prepend($('nav').lastChild)
  }
 }
}
function openAlert(){
 if(aiming||portal.open||!canSalvage(state))return
 const {from,to,who}=salvageInfo(state)
 const config={it,sound,moving,from,to,name:namesCast[who],blocks:state.blocks,damage:state.days[state.day+1].damage}
 const f=document.createElement('iframe')
 f.title=T('La macchina del sindaco','The Mayor’s Car')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=alertPage.replace('<script>',()=>'<script>window.carConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closeAlert=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canSalvage(state)||![0,406,407].includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
