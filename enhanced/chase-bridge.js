function incursion(s){return s.breaches?.find(b=>b.day===s.day)}
function canEscape(s){
 const b=incursion(s)
 return b&&!b.id&&!s.phase&&!active(s)&&!interruption(s)&&!admitted(s)
}
function spread(s,hit){
 const b=incursion(s)
 if(b&&b.id!==100){
  s.blocks[b.region]=Math.max(0,s.blocks[b.region]-1)
  event(s,'overrun',b.region,b.who)
 }
 if(!hit||s.day===14||s.breaches?.some(q=>q.chapter===chapter(s)))return
 const from=shift(s).region,tomorrow=s.days[s.day+1]
 const region=[0,1,2].filter(i=>i!==from&&i!==tomorrow.region).sort((a,b)=>s.blocks[b]-s.blocks[a])[0]
 if(!s.blocks[region])return
 ;(s.breaches??=[]).push({chapter:chapter(s),day:s.day+1,region,who:tomorrow.contact})
 event(s,'breach',from,region,tomorrow.contact)
}
function escapeResult(s,id){
 const b=incursion(s)
 b.id=id
 if(id===100){
  s.trust[b.who]++
  s.mask|=4
  if(s.day%5===0)s.threads[chapter(s)].helped=true
 }
 event(s,'evac',b.who,id)
}
function chasePanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La strada del ritorno','The Road Home')
 const b=incursion(s)
 if(b&&!s.phase&&!admitted(s)&&b.id!==100){
  $('#report').textContent+=' · '+area(b.region)+' −1'
  if(!aiming&&canEscape(s)){
   button(T('Soccorri ','Rescue ')+namesCast[b.who],area(b.region)+' · 0 h',openChase,true)
   $('nav').prepend($('nav').lastChild)
   $('#hint').textContent=T('Uno sciame ha superato la prima linea. Riporta a casa ','A swarm broke through. Bring home ')+namesCast[b.who]+T(' per evitare il danno aggiuntivo e guadagnare fiducia.',' to prevent extra damage and earn trust.')
  }
 }
 if(s.phase===3&&s.breaches){
  const friends=s.breaches.filter(x=>x.id===100).map(x=>namesCast[x.who])
  if(friends.length){
   const p=document.createElement('p')
   p.textContent=T('Sul sedile del camion restano le firme di chi hai salvato lungo la strada. ','On the truck seat are the signatures of those you rescued on the road. ')+[...new Set(friends)].join(', ')+'.'
   $('#line').append(p)
  }
 }
}
function openChase(){
 if(aiming||portal.open||!canEscape(state))return
 const b=incursion(state)
 const config={seed:(state.seed+state.day*7919)%1000000,region:b.region,who:b.who,it,sound,moving}
 const f=document.createElement('iframe')
 f.title=T('Soccorso','Rescue')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=chasePage.replace('<script>',()=>'<script>window.chaseConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.finishChase=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!canEscape(state)||![0,100,101].includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
