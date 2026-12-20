function canVisitWells(s){
 return s.day===3&&!s.phase&&[9,15].includes(s.hour)&&!s.lab&&!admitted(s)&&!interruption(s)
}
function labCase(s){
 const key=(Math.imul(s.seed+17,2654435761)>>>0)
 const match=key%3
 return {match,pattern:1+((key>>>8)%6),omit:s.geez===121?(match+1+((key>>>16)&1))%3:-1,geez:s.geez||0}
}
function labChoices(s){return [130,131,132].filter(id=>id-130!==labCase(s).omit)}
function fileCast(s,id){
 s.lab={slide:id-130,ready:false}
 s.place=26
 event(s,'wells',s.lab.slide)
}
function wellsCall(s){
 if(s.day!==6||!s.lab||s.lab.ready)return
 const hit=s.lab.slide===labCase(s).match,clue=s.days[8].clue
 s.lab.ready=true
 if(hit&&!s.intel[1].includes(clue))s.intel[1].push(clue)
 event(s,'wells',hit?3:4,clue)
}
function wellsLog(i,j){
 if(i<3)return T('Calco inviato • Lastra ','Cast sent • Plate ')+'ABC'[i]+T(' • Referto il giorno 7',' • Report on day 7')
 return i===3?T('Wells conferma il calco. Esclusa la frequenza ','Wells confirms the cast. Ruled out ')+candidate(1,j):T('Wells • Lastra errata. Frequenza sconosciuta.','Wells • Wrong plate. Frequency unknown.')
}
function wellsPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Il calco di Wells','The Wells Cast')
 if(aiming||s.phase||admitted(s)||active(s)||interruption(s))return
 if(canVisitWells(s)||s.lab?.ready&&chapter(s)===1){
  button(s.lab?T('Referto di Wells','Wells’s report'):T('Esamina il calco','Examine the cast'),s.lab?T('Rileggi','Read again'):T('Laboratorio • 0 ore','Lab • 0 hours'),openLab,true)
  $('nav').prepend($('nav').lastChild)
 }
}
function openLab(){
 if(portal.open||!canVisitWells(state)&&!state.lab?.ready)return
 const config={it,sound,moving,...labCase(state),slide:state.lab?.slide,frequency:540+20*state.days[8].clue}
 const f=document.createElement('iframe')
 f.title=T('Laboratorio di Wells','Wells’s lab')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=labPage.replace('<script>',()=>'<script>window.labConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closeLab=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||id&&(!canVisitWells(state)||!labChoices(state).includes(id)))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
