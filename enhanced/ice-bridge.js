function iceTrip(s){
 const zone=iceCalendar.zones[s.day+1]
 if(s.blade||!zone||s.hour!==9||s.phase||s.crash||s.smoke||active(s)||s.duels?.at(-1)?.day===s.day)return null
 const from=s.place
 const targets=zone.includes(from)?[24,28,32]:zone
 const to=targets[(s.seed+s.day+s.guards)%targets.length]
 if(zone.includes(from)===zone.includes(to))return null
 return {from,to,day:s.day}
}
function roadResult(s,id){
 const trip=iceTrip(s)
 s.duels??=[]
 s.duels.push({...trip,id})
 s.place=trip.to
 if(id===60){
  s.ammo=Math.min(4,s.ammo+1)
  shift(s).damage=Math.max(0,shift(s).damage-1)
 }else if(id===61)s.hour=15
 else s.crash=true
 event(s,'road',id,trip.from,trip.to)
}
function roadLog(id){
 return T(['Ice sterza · rinforzi in arrivo','Hai ceduto · hai perso la mattina','Incidente · ricovero al Melville'],['Ice swerved · backup en route','You yielded · morning lost','Crash · admitted to Melville'])[id-60]
}
function icePanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Polvere e cromo','Dust and Chrome')
 const trip=iceTrip(s)
 if(trip&&!aiming){
  const route=site(trip.from)+' → '+site(trip.to)
  button(T('Sfida Ice','Challenge Ice'),route,openIce,true)
  $('nav').prepend($('nav').lastChild)
  $('#hint').textContent=T('Sfida facoltativa. Se vinci, cariche +1 e forza del raid −1. Frenare costa la mattina. Se ti schianti, ti aspetta il Melville.','Optional duel. Win for +1 charge and −1 raid strength. Braking costs the morning. Crash and you wake up at Melville.')
 }
 if(s.phase===3&&s.duels?.length&&!s.blade){
  const wins=s.duels.filter(d=>d.id===60).length,p=document.createElement('p')
  p.textContent=T('Sfide vinte contro Ice — ','Duels won against Ice — ')+wins+'/'+s.duels.length+'. '+(wins>=3?T('Al drive-in, Ice usa i fari per proiettare un messaggio sul telo. «Stavolta guidi tu, Doc.»','At the drive-in, Ice flashes a message on the screen. “You drive this time, Doc.”'):T('Sul sedile del camion trovi due biglietti per il drive-in.','On the truck seat you find two drive-in tickets.'))
  $('#line').append(p)
 }
}
function openIce(){
 const trip=iceTrip(state)
 if(!trip||portal.open||aiming)return
 const route=[placeTable[trip.from],placeTable[trip.to]]
 const config={it,audio:sound,seed:state.seed,round:state.duels?.length??0,route:['it','en'].map(k=>route.map(p=>p[k]).join(' → '))}
 const f=document.createElement('iframe')
 f.title=T('Sfida Ice','Challenge Ice')
 f.style.cssText='width:100%;height:100%;border:0;display:block'
 f.srcdoc=roadPage.replace('<script>',()=>'<script>window.iceConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishIce=(source,outcome,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!iceTrip(state)||![1,2,3].includes(outcome))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio;act(59+outcome)
}
