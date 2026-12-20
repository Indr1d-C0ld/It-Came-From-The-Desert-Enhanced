function admitted(s){
 if(s.crash||s.cutInjury||s.smoke)return true
 return s.phase===0&&s.day===3&&s.hour===9&&s.ward==null&&s.guards<3
}
function chartBranch(s){
 if(s.smoke)return 6
 if(s.cutInjury)return 2
 if(s.crash)return 3
 const flags=new Set()
 if(s.events.some(e=>e[2]==='shot'))flags.add(195)
 if(!s.blocks[1])flags.add(197)
 if(s.cuts[0]?.choice===0)flags.add(254)
 if(s.guards<3)flags.add(233)
 return causes.find(a=>flags.has(a.flag))?.branch??0
}
function wardResult(s,id){
 if(s.smoke)delete s.smoke
 if(s.cutInjury)delete s.cutInjury
 if(s.crash)delete s.crash
 s.ward=id;s.place=30
 if(id===50)s.hour=15
 if(id===52){
  const k=s.blocks.indexOf(Math.min(...s.blocks))
  s.blocks[k]=Math.min(4,s.blocks[k]+1)
 }
 event(s,'ward',id)
}
function wardLog(id){
 return T(['Mattina al Melville','Fuga dal Melville','Kit del Melville consegnato'],['Morning at Melville','Escaped Melville','Melville kit delivered'])[id-50]
}
function hospitalPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Turno di notte','Night Shift')
 if(admitted(s)){
  showMap.disabled=true
  $('h2').textContent=T('Risveglio al Melville','Waking up at Melville')
  $('#line').textContent=caseNotes[it?0:1][chartBranch(s)].join(' ')
  $('#report').textContent=T('Ricovero · piano 2','Admission · floor 2')
  $('#brief').textContent=T('Il personale cambia turno. Se esci in tempo puoi ancora difendere la città stamattina.','The shift is changing. Escape in time to defend the town this morning.')
  $('nav').replaceChildren()
  button(T('Cerca il pass','Find the pass'),T('Fuga a turni','Turn-based escape'),openWard)
  button(T('Resta a letto','Stay in bed'),T('Riprendi alle 15','Resume at 15:00'),()=>act(50))
  $('#hint').textContent=T('Due fermi ti costano la mattina. Il kit ripara un punto nel distretto più debole. Salva qui prima di entrare.','Two stops cost you the morning. The kit repairs one point in the weakest district. Save here before entering.')
 }else if(s.phase===3&&s.ward){
  const p=document.createElement('p')
  p.textContent=T(['Judy ha tenuto il tuo letto libero fino all’alba.','Judy ritrova il pass nella cassetta delle lettere.','Alla clinica da campo arriva una scatola con il timbro del Melville. Dentro c’è un biglietto di Judy. «La prossima volta, chieda.»'],['Judy kept your bed free until dawn.','Judy finds the pass in her mailbox.','A box stamped Melville reaches the field clinic. A note from Judy reads, “Next time, just ask.”'])[s.ward-50]
  $('#line').append(p)
 }
}
function openWard(){
 if(portal.open||!admitted(state))return
 const cfg={it,moving,seed:state.seed,branch:chartBranch(state),run:[state.seed,...state.log].join('-')}
 const f=document.createElement('iframe')
 f.title=T('Ospedale','Hospital')
 f.style.cssText='width:100%;height:100%;border:0;display:block'
 f.srcdoc=wardPage.replace('<script>',()=>'<script>window.wardConfig='+JSON.stringify(cfg)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishWard=(source,outcome,language,animation)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!admitted(state)||![-1,1,2].includes(outcome))return
 portal.close();portal.replaceChildren()
 it=language;moving=animation;act(outcome===-1?50:50+outcome)
}
