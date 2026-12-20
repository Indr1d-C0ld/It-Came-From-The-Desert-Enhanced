function canMeetGeez(s){
 return !s.day&&s.hour===9&&!s.phase&&!s.geez&&!active(s)&&!admitted(s)&&!interruption(s)
}
function geezResult(s,id){
 s.geez=id
 const clue=s.days[3].clue
 if(id===120)s.intel[0].push(clue)
 else shift(s).damage--
 event(s,'geez',id,clue)
}
function geezLog(id,clue){
 return id===120?T('Carta di Geez • Esclusa ','Geez’s map • Ruled out ')+candidate(0,clue):T('Elvira dà l’allarme. Danni di stasera −1.','Elvira sounds the alarm. Damage tonight −1.')
}
function geezPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La mappa di Geez','Geez’s Map')
 if(!aiming&&canMeetGeez(s)){
  button(T('Ricevi Geez','Meet Geez'),T('Campioni • Nessun costo in ore','Samples • No time cost'),openGeez,true)
  $('nav').prepend($('nav').lastChild)
 }
}
function openGeez(){
 if(aiming||portal.open||!canMeetGeez(state))return
 const cfg={it,sound,moving,mine:state.days[3].clue+1}
 const f=document.createElement('iframe')
 f.title='Geez & Elvira'
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=geezPage.replace('<script>',()=>'<script>window.visit='+JSON.stringify(cfg)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishGeez=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canMeetGeez(state)||![0,120,121].includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
