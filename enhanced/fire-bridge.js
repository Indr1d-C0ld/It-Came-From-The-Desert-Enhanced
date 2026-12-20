const hasPrologue=typeof cinematicFire!=='undefined'
function canFightFire(s){
 return s.day>=1&&s.hour===9&&!s.phase&&!s.fire&&s.ammo<4&&!active(s)&&!admitted(s)&&!interruption(s)
}
function fireResult(s,id){
 s.fire=id
 if(id===110||id===112){s.ammo++;if(id===112)s.trust[3]++}
 else s.smoke=true
 event(s,'fire',id)
}
function fireLog(id){
 if(id===112)return T('Biff ritrova il quaderno. Fiducia +1 e una carica recuperata.','Biff gets his notebook back. Trust +1 and one charge recovered.')
 return id===110?T('Fuoco spento. Recuperata una carica.','Fire out. One charge recovered.'):T('Il fumo ti ha stordito. Ricovero al Melville.','Overcome by smoke. Admitted to Melville.')
}
function firePanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La stanza in fiamme','The Burning Room')
 if(hasPrologue&&!secret(s))document.title=$('h1').textContent=T('La pietra di Biff','Biff’s Stone')
 if(!aiming&&canFightFire(s)){
  button(hasPrologue?T('Esamina il campione','Inspect the sample'):T('Spegni l’incendio','Fight the fire'),T('Carica +1 o ricovero','Charge +1 or hospital'),openFire,true)
  $('nav').prepend($('nav').lastChild)
 }
 if(s.phase===3&&s.fire){
  const p=document.createElement('p')
  p.textContent=s.fire===112?T('Biff sfoglia il quaderno annerito. Sull’ultima pagina, accanto a una seconda traiettoria, è scritto «Domani».','Biff opens the scorched notebook. On the last page, beside a second trajectory, someone wrote “Tomorrow”.'):s.fire===110?T('Fra le ceneri del laboratorio è rimasto un solo negativo. Mostra una seconda scia nel cielo.','One negative survived the laboratory fire. It shows a second streak in the sky.'):T('Judy apre la finestra del reparto. Per la prima volta da giorni non sente odore di fumo.','Judy opens the ward window. For the first time in days she smells no smoke.')
  $('#line').append(p)
 }
}
function openFire(){
 if(aiming||portal.open||!canFightFire(state))return
 const config={seed:state.seed,it,sound,moving}
 const f=document.createElement('iframe')
 f.title=T('Incendio','Fire')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=firePage.replace('<script>',()=>'<script>window.fireConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishFire=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canFightFire(state)||!([0,110,111].includes(id)||hasPrologue&&[112,113].includes(id)))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
