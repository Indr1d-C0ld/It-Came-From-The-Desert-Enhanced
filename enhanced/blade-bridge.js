function canDuel(s){
 return !s.phase&&s.hour===9&&!s.blade&&!admitted(s)&&!active(s)&&s.duels?.at(-1)?.day<s.day
}
function duelResult(s,id){
 s.blade=id;s.place=39
 if(id===70){
  s.trust[2]++
  shift(s).damage=0
 }else if(id===71)s.cutInjury=true
 else s.hour=15
 event(s,'blade',id)
}
function duelLog(id){
 return T(['Ice richiama la banda. Ken si fida di te.','Ferito al drive-in. Ricovero al Melville.','La folla vi separa. È già pomeriggio.'],['Ice calls off the gang. Ken trusts you.','Injured at the drive-in. Admitted to Melville.','The crowd breaks it up. It’s afternoon already.'])[id-70]
}
function duelPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Lame al drive-in','Drive-in Blades')
 if(canDuel(s)&&!aiming){
  button(T('Affronta Ice','Face Ice'),T('Drive-in · duello','Drive-in · duel'),openBout)
  $('nav').prepend($('nav').lastChild)
  $('#hint').textContent=T('Al drive-in puoi vincere il sostegno di Ken e fermare il raid di oggi. Se perdi, ti risvegli al Melville. Ritirarti o pareggiare costa la mattina.','Win at the drive-in to earn Ken’s trust and stop today’s raid. Lose and wake up at Melville. Withdrawing or drawing costs the morning.')
 }
 if(s.phase===3&&s.blade){
  const p=document.createElement('p')
  p.textContent=T(['Ken trova Ice davanti al drive-in. Sta facendo passare i superstiti dal cancello di servizio, uno alla volta.','Il braccialetto del Melville è ancora al tuo polso. Sul retro Judy ha scritto il numero di casa.','Al drive-in riparte il proiettore. In prima fila due posti restano vuoti.'],['Ken finds Ice at the drive-in, letting survivors through the service gate one at a time.','You still wear the Melville bracelet. Judy wrote her home number on the back.','The projector starts again. Two seats in the front row stay empty.'])[s.blade-70]
  $('#line').append(p)
 }
}
function openBout(){
 if(portal.open||!canDuel(state)||aiming)return
 const config={it,audio:sound,seed:state.seed,run:[state.seed,...state.log].join('-')}
 const f=document.createElement('iframe')
 f.title=T('Duello','Duel')
 f.style.cssText='width:100%;height:100%;border:0;display:block'
 f.srcdoc=duelPage.replace('<script>',()=>'<script>window.boutConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishBout=(source,value,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canDuel(state)||![1,2,-1].includes(value))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio;act(value===1?70:value===-1?71:72)
}
