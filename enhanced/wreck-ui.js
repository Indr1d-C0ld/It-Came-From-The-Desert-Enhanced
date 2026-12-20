const $=q=>document.querySelector(q),ctx=$('#pic').getContext('2d',{alpha:false}),cfg=window.wreckConfig
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let scene=0,layerKey=0,t=0,last=0,part=-1,clip
const T=(a,b)=>it?a:b
/*ACTORS*/
const bg=backs[0],raw=atob(bg.data),office=ctx.createImageData(320,200)
for(let i=0;i<64000;i++)office.data.set([...bg.palette.slice(raw.charCodeAt(i)*3,raw.charCodeAt(i)*3+3),255],4*i)
const colors='100f1c 2f2231 50323d 814138 ae643e d49150 f8ba68 ffe3a1 11232e 264352 517676 83b2a1 c3ecd0 f04421'.split(' ').map(s=>'#'+s)
function r(x,y,w,h,c){ctx.fillStyle=colors[c];ctx.fillRect(Math.round(x),Math.round(y),w,h)}
function disc(x,y,d,c){for(let j=-d;j<=d;j++){const w=Math.sqrt(d*d-j*j)|0;r(x-w,y+j,2*w+1,1,c)}}
function paint(){
 ctx.putImageData(office,0,0)
 if(part<0)animateActor(0)
 else{
  for(const [i,c] of [0,5,3,1,9,10,9].entries())r(32+i,8+i,256-2*i,182-2*i,c)
  for(const x of [98,222]){
   const y=71
   for(const [i,c] of [0,8,11,10,9,1,2].entries())disc(x,y,54-i,c)
   disc(x,y,34+(x===98?-1:1)*part*4,0)
   for(let j=0;j<3;j++){
    const angle=t*.17+j*2*Math.PI/3
    for(let i=0;i<44;i++)disc(x+i*Math.cos(angle),y+i*Math.sin(angle),4,10)
    for(let i=0;i<44;i++)disc(x+i*Math.cos(angle),y+i*Math.sin(angle),2,11)
   }
   disc(x,y,13,9);disc(x,y,10,10);disc(x,y,6,8);disc(x,y,3,7)
  }
  r(47,131,226,46,8);r(50,134,220,40,0)
  for(let i=0;i<11;i++)r(60+20*i,135,1,38,9)
  const samples=atob(clips[part])
  for(let i=0;i<216;i++){
   const k=44+((i*13+t*23)%(samples.length-44))
   const h=Math.abs(samples.charCodeAt(k)-128)/8|0
   r(52+i,154-h,1,1+2*h,11)
  }
  r(160,134,2,40,6);disc(160,61,6,1);disc(160,61,4,t%12<9?13:3)
 }
 t++
}
function listen(){
 clip?.pause()
 if(part<0||!audio)return
 clip=new Audio('data:audio/wav;base64,'+clips[part]);clip.volume=.22;clip.play().catch(()=>{})
}
const replay=document.createElement('button');$('footer').prepend(replay)
function ui(){
 document.documentElement.lang=T('it','en')
 $('strong').textContent=T('IL NASTRO DELLA STATALE','HIGHWAY TAPE')
 $('#lang').textContent=T('EN','IT');$('#motion').textContent=moving?T('Ferma','Still'):T('Anima','Animate')
 $('#sound').textContent='Audio '+(audio?'ON':'OFF')
 $('#back').textContent=cfg?T('Annulla','Cancel'):T('Ricomincia','Restart')
 $('#intro b').textContent=part<0?T('SCERIFFO','SHERIFF'):'REC • 0'+(part+1)+' / 03'
 $('#intro p').textContent=part<0?speech[it?0:1]:T(['[Un urlo improvviso.]','[Uno schianto. La carrozzeria si accartoccia.]','[Un verso stridulo, ritmico. Il nastro finisce.]'],['[A sudden scream.]','[A crash. Metal crumples.]','[A shrill, rhythmic call. The tape runs out.]'])[part]
 replay.hidden=part<0;replay.textContent=T('Riascolta','Replay')
 $('#start').textContent=part===2?(cfg?T('Consegna a Wells','Deliver to Wells'):T('Ricomincia','Restart')):part<0?T('Esamina il nastro','Examine tape'):T('Continua','Continue')
}
function go(next){part=next;t=0;layerKey++;listen();ui();paint()}
replay.onclick=()=>{audio=true;go(part)}
$('#start').onclick=()=>part===2?(cfg?parent.closeWreck(window,145,it,audio):go(-1)):go(part+1)
$('#back').onclick=()=>cfg?parent.closeWreck(window,0,it,audio):go(-1)
$('#lang').onclick=()=>{it=!it;ui()}
$('#motion').onclick=()=>{moving=!moving;ui()}
$('#sound').onclick=()=>{audio=!audio;listen();ui()}
function loop(now){if(moving&&now-last>=85){last=now;paint()}requestAnimationFrame(loop)}
go(-1);requestAnimationFrame(loop)
