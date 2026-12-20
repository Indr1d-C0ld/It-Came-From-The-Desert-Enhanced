const $=q=>document.querySelector(q),ctx=$('canvas').getContext('2d',{alpha:false}),cfg=window.neptuneConfig
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let scene=0,layerKey=0,t=0,last=0,day=cfg?.day??5,search=cfg?.search??false,step=0,result=0,frame
const T=(a,b)=>it?a:b
/*ACTORS*/
const frames=backs.map(bg=>{
 const raw=atob(bg.data),img=ctx.createImageData(320,200)
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0,j=raw.charCodeAt(i)*3
  const shade=6-Math.floor((Math.abs(x-144)+Math.abs(y-80))/48)+((x^y)&1)
  for(let c=0;c<3;c++)img.data[4*i+c]=bg.palette[j+c]*(.55+.065*shade)
  img.data[i*4+3]=255
 }
 return img
})
function pages(){
 const line=(key,b,i=0)=>lines[key][it?0:1][b][i]
 if(result===410)return [[0,1,T('Le misi in mano la chiave della porta di servizio. Due giri, poi una spinta. Ci saremmo rivisti a casa mia fra due giorni.','I slipped her the key to the service door. Two turns and a push. We would meet at my place in two days.'),'DOC']]
 if(result===411)return [[1,1,line('11-27A',1)],[1,1,T('Riempita la fiala, la portai a Wells. Domani avrei chiesto a Billy Bob di rivedere Jackie.','I filled the vial and took it to Wells. Tomorrow I would ask Billy Bob to let me see Jackie.'),'DOC']]
 if(result===412)return [[0,1,line('10-27A',3),'DOC']]
 if(result===413)return [[2,1,line('10-27A',4),'DOC']]
 if(result===414)return [[2,1,line('10-27A',2)],[2,1,line('10-27A',2,1),'DOC']]
 if(day===5)return [
  [0,0,line('11-24A',2)],
  [1,1,line('11-27A',0),'DOC'],
  [1,1,line('11-27A',0,1)],
  [0,1,line('11-27A',0,2),'DOC'],
  [1,1,line('11-27A',0,3)],
  [0,1,T('Sulla porta di servizio c’era ancora la chiave. Dietro la sede, dal capanno sventrato, colava un liquido ambrato. Avevo pochi secondi.','The key was still in the service door. Behind the hall, amber fluid dripped from the ruined shed. I had seconds to act.'),'DOC']]
 if(day===6)return [
  [3,2,line('10-32A',0)],
  [2,1,line('10-27A',1)],
  [2,1,line('10-27A',1,1),'DOC']]
 const freq=(cfg?.freq??580)+' kHz'
 return [
  ...(search?[[0,3,line('9-20A',1)]]:[]),
  [0,0,line('9-24A',0)],
  [0,0,line('9-24A',1,0),'DOC'],
  [0,0,line('9-24A',1,1)],
  [0,0,T('M-1 era solo l’ultima tappa segnata sul registro. Ma a margine Jackie aveva scritto «'+freq+' — nessuna reazione». Potevo escluderla.','M-1 was just the last stop in the log. But in the margin Jackie had written “'+freq+' — no reaction.” I could rule it out.'),'DOC']]
}
function paint(){
 const [who,where]=pages()[step]
 scene=where;ctx.putImageData(frames[scene],0,0)
 animateActor(who);t++
}
function change(id=0,index=0){
 result=id;step=index;layerKey++;t=0;paint();ui()
}
function ui(){
 document.documentElement.lang=T('it','en')
 $('strong').textContent=T('NETTUNO • GIORNO ','NEPTUNE • DAY ')+day
 $('#lang').textContent=T('EN','IT');$('#audio').textContent='Audio '+(audio?'ON':'OFF')
 $('#motion').textContent=moving?T('Ferma','Still'):T('Anima','Animate')
 $('#back').textContent=cfg?T('Annulla','Cancel'):T('Ricomincia','Restart')
 $('#back').hidden=!!cfg&&result>=412
 const list=pages(),[who,,text,speaker]=list[step]
 $('b').textContent=speaker||['JACKIE','BILLY BOB','BILLY BOB',T('SCERIFFO','SHERIFF')][who]
 $('p').textContent=text
 const nav=$('nav');nav.replaceChildren()
 function button(id,label,fn,hint){
  const b=document.createElement('button');b.id=id;b.textContent=label
  if(hint){const sm=document.createElement('small');sm.textContent=hint;b.append(sm)}
  b.onclick=()=>{if(audio){const a=new Audio('data:audio/wav;base64,'+click);a.volume=.3;a.play().catch(()=>{})}fn()}
  nav.append(b)
 }
 if(step+1<list.length)button('next',T('Continua','Continue'),()=>change(result,step+1))
 else if(result||day===7){
  const hint=result===413?'Melville':result===414?T('Domani alla cava','Quarry tomorrow'):result===411?T('Giorno 6 • Billy Bob','Day 6 • Billy Bob'):day===7?T('Indizio radio','Radio clue'):T('Giorno 7 • Jackie','Day 7 • Jackie')
  button('finish',cfg?T('Torna in città','Back to town'):day===7?T('Ricomincia','Restart'):T('Prosegui','Continue story'),()=>finish(result||415),hint)
 }else if(day===5){
  button('key',T('Passa la chiave a Jackie','Slip Jackie the key'),()=>change(410),T('Fuga sicura','Safe escape'))
  button('sample',T('Preleva il liquido','Collect the fluid'),()=>change(411),T('Referto di Wells domani','Wells’s report tomorrow'))
 }else{
  button('fight',T('Affrontalo','Fight him'),fight,T('Sconfitta • ricovero','Defeat • hospital'))
  button('flee',T('Fuggi','Flee'),()=>change(414),T('Cerca Jackie domattina','Find Jackie tomorrow morning'))
 }
}
function finish(id){
 if(cfg)return parent.closeNeptune(window,id,it,audio)
 search=id===413||id===414
 day=id===411?6:id===415?5:7
 change()
}
function fight(){
 if(frame)return
 const config={it,audio,seed:cfg?.seed??195707,neptune:true,run:cfg?.run??'demo',moving}
 frame=document.createElement('iframe');frame.title='Billy Bob'
 frame.srcdoc=duel.replace('<script>',()=>'<script>window.boutConfig='+JSON.stringify(config)+';')
 $('main').hidden=true;document.body.append(frame);frame.focus()
}
window.finishBout=(source,value,language,sound)=>{
 if(!frame||source!==frame.contentWindow||![1,2,-1].includes(value))return
 frame.remove();frame=null;$('main').hidden=false
 it=language;audio=sound;change(value===1?412:value===-1?413:414)
}
$('#lang').onclick=()=>{it=!it;ui()}
$('#audio').onclick=()=>{audio=!audio;ui()}
$('#motion').onclick=()=>{moving=!moving;ui()}
$('#back').onclick=()=>finish(0)
if(!cfg)$('#back').onclick=()=>{day=5;search=false;change()}
function loop(now){
 if(moving&&!frame&&now-last>=85){last=now;paint()}
 requestAnimationFrame(loop)
}
change();requestAnimationFrame(loop)
