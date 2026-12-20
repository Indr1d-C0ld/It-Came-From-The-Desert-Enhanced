const $=q=>document.querySelector(q),ctx=$('canvas').getContext('2d',{alpha:false})
const cfg=window.cityConfig,card=cfg||{files:[true,true,false,true],values:[1,3,2,2],day:8,hour:15,orders:[140,141,142,143]}
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let scene=0,layerKey=0,t=0,last=0,stage='desk',index=0,step=0,order=0
const T=(a,b)=>it?a:b
/*ACTORS*/
const offices=backs.map(bg=>{
const raw=atob(bg.data),office=ctx.createImageData(320,200)
for(let i=0;i<64000;i++){
 const j=raw.charCodeAt(i)*3,x=i%320,y=i/320|0
 const f=.66+.07*(5-Math.floor((Math.abs(x-178)+Math.abs(y-88))/55)+((x^y)&1))
 for(let c=0;c<3;c++)office.data[i*4+c]=bg.palette[j+c]*f
 office.data[i*4+3]=255
}
return office
})
function play(src){if(audio){const a=new Audio('data:audio/wav;base64,'+src);a.volume=.28;a.play().catch(()=>{})}}
const ink='140f1b 332033 582b30 874039 a95636 d08947 f3bd69 fde59b 112030 254458 457379 8bc9aa c7ffce 9b201f e34c2d ffa245'.split(' ').map(s=>'#'+s)
function r(x,y,w,h,c){ctx.fillStyle=ink[c];ctx.fillRect(Math.round(x),Math.round(y),w,h)}
function disc(x,y,d,c){
 for(let j=-d;j<=d;j++){const w=Math.sqrt(d*d-j*j)|0;r(x-w,y+j,2*w+1,1,c)}
}
function photo(x,y,i){
 r(x-29,y-31,60,63,2);r(x-30,y-32,59,62,7);r(x-27,y-29,53,52,8)
 for(let j=0;j<30;j++)r(x-25+(j*13%49),y-27+(j*71%48),1,1,9)
 if(i===0){
  for(let j=0;j<5;j++){
   const a=x-17+j*8,b=y+9-j*5
   disc(a,b,8,2);disc(a,b-2,7,3);disc(a,b-3,5,4);r(a-4,b-6,5,2,6)
   for(let u=0;u<4;u++)r(a+u,b+u+1,2,2,1)
  }
  for(let j=0;j<12;j++)r(x-18+3*j,y-6-j,2,2,j%2?7:4)
 }else if(i===1){
  r(x-22,y-20,44,32,1);r(x-21,y-19,42,30,10)
  for(const a of [-10,10]){
   disc(x+a,y-8,10,0);disc(x+a,y-8,9,11);disc(x+a,y-8,7,9)
   for(let j=0;j<3;j++){
    const angle=j*2*Math.PI/3+t*.15
    disc(x+a+Math.cos(angle)*4,y-8+Math.sin(angle)*4,2,0)
   }
   disc(x+a,y-8,1,7)
  }
  r(x-18,y+4,36,5,8)
  for(let j=0;j<7;j++)r(x-16+j*5,y+5,3,3,j<(t%7)?6:10)
 }else if(i===2){
  r(x-6,y-23,13,35,10);disc(x,y+11,6,10);r(x-7,y-24,15,4,5);r(x-8,y-20,17,2,12)
  r(x-5,y-7,11,18,11);disc(x,y+11,5,11);r(x-4,y-16,2,26,12)
  for(let j=0;j<3;j++)r(x+j*2-1,y+11-((t+j*6)%17),2,2,9)
 }else{
  for(let j=0;j<3;j++){
   const b=y-17+14*j
   disc(x,b,7,5);disc(x+1,b+1,5,2);disc(x+2,b+2,3,1)
   for(let u=0;u<12;u++)r(x+(j===1?-1:1)*(u+4),b+2-u*u/16,2,3,7)
  }
 }
 for(let j=0;j<=i;j++)r(x-22+5*j,y+25,3,2,2)
}
function desk(){
 for(let j=0;j<200;j++){
  r(0,j,320,1,j%24===0?0:j%24===1?4:j%3===0?2:3)
  for(let k=0;k<6;k++)r((k*131+j*57)%320,j,4+j%21,1,j%4?2:4)
 }
 for(let i=0;i<4;i++){
  const x=10+i*76,y=47-(i===index?20:0)
  r(x+4,y+6,70,133,1);r(x,y,36,13,5);r(x,y+7,70,122,5);r(x+1,y+9,68,118,6)
  r(x+3,y+12,64,111,7);r(x+6,y+14,58,4,3)
  for(let j=0;j<5;j++)r(x+9,y+90+j*4,50-(j*11+i)%21,1,5)
  photo(x+35,y+53,i)
  disc(x+52,y+110,10,card.files[i]?10:3);disc(x+52,y+110,8,card.files[i]?9:2)
  if(card.files[i]){
   for(let j=0;j<5;j++)r(x+46+j,y+109+j,2,2,12)
   for(let j=0;j<8;j++)r(x+50+j,y+113-j,2,2,12)
  }else r(x+47,y+109,10,2,6)
  if(i===index)for(let j=0;j<6;j++)r(x+29+j,10+j,12-2*j,1,7)
 }
}
function paint(){
 if(stage==='desk')desk()
 else{
  scene=stage==='mac'?1:stage==='sheriff'?2:0
  ctx.putImageData(offices[scene],0,0);animateActor(scene)
  if(stage==='signed'){
   const y=moving?Math.min(135,80+t*7):135
   r(20,y,104,75,7);r(26,y+6,89,4,2)
   for(let i=0;i<7;i++)r(26,y+16+i*5,78-i%3*12,1,4)
   if(!moving||t>=8){
    disc(98,y+42,16,13);disc(98,y+42,13,14);disc(98,y+42,11,13)
    for(let i=0;i<15;i++)r(91+i,y+49-i,3,2,7)
   }
  }
 }
 t++
}
const count=()=>card.files.filter(Boolean).length
const sequence=()=>[2,3,4,5].filter((b,i)=>card.files[[2,3,1,0][i]])
function change(name){stage=name;t=0;layerKey++;paint();ui()}
function ui(){
 document.documentElement.lang=T('it','en')
 $('strong').textContent=T('MUNICIPIO','TOWN HALL')
 $('#lang').textContent=T('EN','IT');$('#audio').textContent='Audio '+(audio?'ON':'OFF')
 $('#motion').textContent=moving?T('Ferma','Still'):T('Anima','Animate')
 $('#back').textContent=T('Chiudi','Close')
 const demo=$('#switch')
 if(!cfg){
  demo.style.display='block';demo.textContent=count()===4?'3/4':'4/4'
  $('#back').textContent=T('Ricomincia','Restart')
 }
 const nav=$('nav'),lines=hearing[it?0:1],n=count()
 nav.replaceChildren()
 function button(id,label,fn,cls=''){
  const b=document.createElement('button');b.id=id;b.className=cls;b.textContent=label
  b.onclick=()=>{play(click);fn()};nav.append(b);return b
 }
 const next=(label,fn)=>button('next',label,fn,'wide')
 const names=T(['Tessuto','Suono','Liquido','Calco'],['Tissue','Sound','Fluid','Cast'])
 const places=T(['Fattorie','Centro','Acquedotto','Cariche'],['Farms','Town','Waterworks','Charges'])
 $('b').textContent=T('IL SINDACO','THE MAYOR')
 if(stage==='desk'){
  $('b').textContent=T('REFERTI','REPORTS')+' • '+n+'/4'
  const tips=T(['Ferma un attacco con Mira tu o salva il convoglio senza perdite.','Completa un volo di ricognizione.','Ferma un secondo attacco con Mira tu o salva un altro convoglio senza perdite.','Confronta le lastre il giorno 4. Dal giorno 7 al 14 puoi chiedere una seconda perizia con due referti e una carica.'],['Stop an attack with Take aim or save a convoy without losses.','Complete a reconnaissance flight.','Stop a second attack with Take aim or save another convoy without losses.','Match the plates on day 4. From day 7 to 14, two reports and one charge allow another examination.'])
  $('p').textContent=card.files[index]?reports[it?0:1][index]:index===3&&card.recheck?T('Seconda perizia in corso.','Reexamination in progress.'):tips[index]+(index===3?'':T(' Wells invia il referto la mattina seguente.',' Wells files the report the following morning.'))
  names.forEach((v,i)=>button('file'+i,(card.files[i]?'✓ ':'– ')+v,()=>{index=i;change('desk');$('#file'+i).focus()},index===i?'on':''))
  if(n>=2){
   button('mac','Mac',()=>change('mac'))
   button('sheriff',T('Sceriffo','Sheriff'),()=>change('sheriff'))
  }
  const ok=card.hour===15&&n>0
  next(card.hour!==15?T('Udienza alle 15','Hearing at 15:00'):n?T('Presenta i referti','Present reports'):T('Serve un referto','One report needed'),()=>{step=0;change('hearing')}).disabled=!ok
 }else if(stage==='mac'||stage==='sheriff'){
  $('b').textContent=stage==='mac'?'MAC':T('SCERIFFO','SHERIFF')
  $('p').textContent=statements[it?0:1][stage==='mac'?0:1]
  next(T('Rivedi il dossier','Back to file'),()=>change('desk'))
 }else if(stage==='hearing'){
  const part=sequence()
  if(!step){
   $('p').textContent=lines[1][0]
   next(T('Mostra le prove','Show evidence'),()=>{step++;change(n===4?'grant':'hearing')})
  }else if(step<=part.length){
   const b=part[step-1]
   $('p').textContent=lines[b][0]+' «'+lines[b][1]+'»'
   next(T('Continua','Continue'),()=>{step++;change('hearing')})
  }else{
   $('p').textContent=lines[6][0]
   if(card.orders.includes(144))button('review',T('Wells • Nuova perizia del calco −1 carica','Wells • Recheck cast −1 charge'),()=>finish(144))
   next(T('Rivedi il dossier','Back to file'),()=>change('desk'))
  }
 }else if(stage==='grant'){
  $('p').textContent=lines[7][1]
  next(T('Scrivi il decreto','Draft decree'),()=>change('order'))
 }else if(stage==='order'){
  $('b').textContent=T('UN SOLO DECRETO','ONE DECREE')
  $('p').textContent=lines[7][2]+' '+T('Scegli una destinazione per le risorse.','Choose where to allocate the resources.')
  for(const id of card.orders){
   const i=id-140
   button('order'+i,places[i]+' +'+(4-card.values[i]),()=>{order=id;change('signed')})
  }
  if(!card.orders.length)$('p').textContent=T('Tutte le riserve sono al massimo. Torna quando avrai bisogno di aiuto.','All reserves are full. Return when you need help.')
 }else{
  $('b').textContent=T('DECRETO','DECREE')
  $('p').textContent=places[order-140]+' • '+card.values[order-140]+' → 4'
  button('edit',T('Modifica','Edit'),()=>change('order'))
  next(T('Firma e torna in città','Sign and return'),()=>finish(order))
 }
}
function finish(id){if(cfg)parent.closeCity(window,id,it,audio);else{play(bell);change('desk')}}
$('#switch').onclick=()=>{card.files[2]=!card.files[2];change('desk')}
$('#back').onclick=()=>finish(0)
$('#lang').onclick=()=>{it=!it;ui()}
$('#motion').onclick=()=>{moving=!moving;paint();ui()}
$('#audio').onclick=()=>{audio=!audio;ui();play(click)}
function loop(now){if(moving&&now-last>=85){last=now;paint()}requestAnimationFrame(loop)}
change('desk');requestAnimationFrame(loop)
