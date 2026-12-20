const $=q=>document.querySelector(q),ctx=$('canvas').getContext('2d',{alpha:false}),cfg=window.railConfig
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let seed=cfg?.seed??195707,q=cfg?.q??railStart(seed,true),cargo=cfg?.cargo??false,t=0,last=0,delivery=0
const T=(a,b)=>it?a:b,ids=[],room=cfg?.room??[2,2]
const frames=backs.map((bg,k)=>{
 const raw=atob(bg.data),img=ctx.createImageData(320,200)
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0,j=raw.charCodeAt(i)*3
  const shade=k?4:Math.max(0,5-Math.floor((Math.abs(x-165)+Math.abs(y-80))/38)+((x^y)&1))
  for(let c=0;c<3;c++)img.data[4*i+c]=bg.palette[j+c]*(.46+.085*shade)
  img.data[i*4+3]=255
 }
 return img
})
let scaleRail=1
function rect(x,y,w,h,c){const f=v=>Math.round(v*scaleRail);ctx.fillStyle=c;ctx.fillRect(f(x),f(y),f(x+w)-f(x),f(y+h)-f(y))}
const dark='#160f20',brass='#ba7145',shine='#ffd48b',steel='#656074',pine='#326057'
function disk(x,y,r,c){
 for(let j=-r;j<=r;j++){const w=Math.floor(Math.sqrt(r*r-j*j));rect(x-w,y+j,2*w+1,1,c)}
}
function bolt(x,y){rect(x,y,5,5,dark);rect(x,y,4,4,brass);rect(x+1,y+1,3,1,shine)}
function rack(){
 rect(19,113,282,87,dark);rect(21,115,278,85,brass);rect(23,117,274,83,'#452636')
 for(let y=119;y<200;y+=3)rect(24,y,272,1,'#59303a')
 for(const x of [25,290])for(const y of [120,189])bolt(x,y)
 for(let i=0;i<4;i++){
  const x=64+64*i,red=q.red&(1<<i)
  rect(x-26,120,52,76,dark);rect(x-25,121,50,73,steel);rect(x-24,122,48,72,'#302637')
  for(let j=-2;j<3;j++)rect(x+j*8,125,5,2,dark)
  disk(x,143,14,dark);disk(x,143,12,brass);disk(x,143,11,dark)
  disk(x,143,9,red?'#8f292b':pine);disk(x,142,8,red?'#ed5132':'#58d590')
  for(let j=-4;j<=4;j++){
   rect(x+j,142+(red?j:j<0?j+3:3-j),2,2,red?shine:dark)
   if(red)rect(x+j,142-j,2,2,shine)
  }
  rect(x-14,161,28,21,dark);rect(x-12,163,24,17,'#513442')
  const down=q.moves.filter(k=>k===i).length%2,y=down?177:165
  rect(x-3,163,6,17,steel);rect(x-2,163,2,17,shine)
  rect(x-12,y-3,24,8,dark);rect(x-10,y-2,20,5,brass);rect(x-9,y-2,18,1,shine)
  for(let j=0;j<=i;j++)rect(x-i*3+6*j-1,185,3,5,shine)
 }
}
function train(){
 const d=moving?1/(1+3*Math.max(0,1-t/48)):1
 const x=Math.round(cargo?147+24*d:168-10*d),y=Math.round(83+(cargo?102:107)*d)
 ctx.save();ctx.translate(x,y);scaleRail=d
 for(const a of [-29,29]){
  disk(a,-8,8,dark);disk(a,-8,6,steel);disk(a,-8,4,dark);disk(a,-8,2,brass)
 }
 rect(-42,-18,85,9,dark);rect(-42,-17,84,3,steel)
 for(let j=0;j<39;j++){
  const w=35+Math.floor(j/5)
  rect(-w,-18-j,w*2,1,j%9===0?dark:j%9===8?'#d58846':'#91442d')
 }
 for(const a of [-30,25]){
  rect(a,-56,6,39,dark);rect(a,-56,2,39,steel)
  for(let i=0;i<4;i++)bolt(a,-54+9*i)
 }
 rect(-44,-60,88,5,dark);rect(-43,-59,86,2,shine)
 for(let i=0;i<8;i++){const a=i*9-33;rect(a,-65-i%3*3,8,5+i%3*3,'#493044');rect(a,-65-i%3*3,8,2,steel)}
 disk(0,-38,14,dark);disk(0,-38,12,brass);disk(0,-38,10,'#ed8037');disk(0,-38,t%9?8:7,shine);disk(-1,-39,5,'#fffada')
 scaleRail=1;ctx.restore()
}
function paint(){
 ctx.putImageData(frames[+cargo],0,0)
 if(!cargo){
  for(const [x,y] of [[45,30],[81,45],[248,47],[283,31]]){
   const f=(t+x)%7
   disk(x,y,f<2?2:3,'#e28b42');rect(x-1,y-2,2,4,shine)
  }
  for(let i=0;i<40;i++)rect((i*71+Math.floor(t/3))%320,(i*17+t*(1+i%3))%195,1,1,brass)
 }
 if(cargo||!q.red)train()
 else if(q.left)rack()
 else for(let j=0;j<120;j++){
  const x=85+j*73%152,y=Math.min(145-j*31%49+Math.abs(x-160)*.4,t*6-j*11%90)
  rect(x,y,10,9,dark);rect(x,y,8,6,'#633b30');rect(x,y,6,2,brass)
 }
 t++
}
function finish(){
 if(cfg)parent.closeRail(window,ids,it,audio,moving)
 else if(!q.red&&!cargo){cargo=true;t=0;ui()}
 else{seed=(seed+1)%1000000;q=railStart(seed,seed%2===1);ids.length=0;cargo=false;delivery=0;t=0;ui()}
}
function play(){if(audio){const a=new Audio('data:audio/wav;base64,'+click);a.volume=.3;a.play().catch(()=>{})}}
function pull(i){
 if(cargo||!railPull(q,i))return
 ids.push(430+i);play();t=0;ui()
}
function ui(){
 document.documentElement.lang=it?'it':'en'
 document.title=$('strong').textContent=T('L’ULTIMO CONVOGLIO','THE LAST TRAIN')
 $('#lang').textContent=T('EN','IT')
 $('#motion').textContent=moving?T('Ferma','Pause'):T('Anima','Animate')
 $('#audio').textContent=audio?T('Audio sì','Sound on'):T('Audio no','Sound off')
 $('#back').textContent=cfg?T('Indietro','Back'):T('Nuova','New')
 $('#back').hidden=!!cfg&&!!ids.length
 $('nav').replaceChildren()
 function button(id,str,fn){const b=document.createElement('button');b.id=id;b.textContent=str;b.onclick=fn;$('nav').append(b)}
 const numbers=m=>[1,2,3,4].filter(i=>m&(1<<(i-1))).join('·')
 let title,body
 if(cargo){
  title=T('GIORNO 13 • M-2','DAY 13 • M-2')
  body=T('Il treno è passato. Un solo camion ci aspettava fuori. Scegli il carico per la città.','The train made it through. One truck waited outside. Pick a load for town.')
  if(delivery){body=delivery===434?T('Traversine alle barricate.','Timbers for the barricades.'):T('Cariche al deposito.','Charges for the depot.');button('finish',T('Ricomincia','Restart'),finish)}
  else room.forEach((v,i)=>button('cargo'+i,(i?T('Cariche','Charges'):T('Settore più debole','Weakest sector'))+' +'+Math.min(2,v),()=>{delivery=434+i;ids.push(delivery);play();if(cfg)finish();else ui()}))
 }else if(!q.red||!q.left){
  title=q.red?T('CROLLO','CAVE-IN'):T('VIA LIBERA','ALL CLEAR')
  body=q.red?T('Un boato. Poi, nel buio, il fischio del treno si spense.','A roar. Then the train whistle faded into the dark.'):T('Il macchinista si sporse. «Ci vediamo domani alla M-2, Doc!»','The engineer leaned out. “See you at M-2 tomorrow, Doc!”')
  button('finish',cfg?T('Rientra','Return'):q.red?T('Riprova','Try again'):T('Giorno 13','Day 13'),finish)
 }else{
  title=T('ROSSI ','RED ')+numbers(q.red)+T(' • MOSSE ',' • MOVES ')+q.left
  body=T('Porta tutti i segnali sul verde prima del crollo. Ogni leva inverte i segnali indicati.','Turn all signals green before the cave-in. Each lever flips the signals listed.')+(q.help?T(' I minatori suggeriscono ',' The miners suggest ')+String.fromCharCode(65+railHint(q))+'.':'')
  q.masks.forEach((mask,i)=>button('lever'+i,String.fromCharCode(65+i)+' → '+numbers(mask),()=>pull(i)))
 }
 $('b').textContent=title;$('p').textContent=body
 if(!moving)t=48
 paint()
}
$('#lang').onclick=()=>{it=!it;ui()}
$('#audio').onclick=()=>{audio=!audio;ui()}
$('#motion').onclick=()=>{moving=!moving;ui()}
$('#back').onclick=()=>{if(cfg)finish();else{cargo=true;finish()}}
onkeydown=e=>{if(!e.repeat&&!e.altKey&&!e.ctrlKey&&!e.metaKey&&/^[a-d]$/i.test(e.key))pull(e.key.toUpperCase().charCodeAt(0)-65)}
function loop(now){if(moving&&now-last>=85){last=now;paint()}requestAnimationFrame(loop)}
ui();requestAnimationFrame(loop)
