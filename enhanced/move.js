const $=s=>document.querySelector(s),ctx=$('canvas').getContext('2d'),buf=ctx.createImageData(320,200)
const names=film.assets.concat(film.tracks.map(t=>t[0])),n=film.assets.length
for(const s of Object.values(sprites))s.px=Uint8Array.from(atob(s.data),x=>x.charCodeAt(0))
function obj(id,z=0){return {id,z,pc:0,wait:0,kids:new Map(),x:0,y:0,vx:0,vy:0,ax:0,ay:0,sx:0,sy:0,mask:sprites[id]?.mask,step:1}}
let frame,root,pal,fade,render,playing=!matchMedia('(prefers-reduced-motion: reduce)').matches,it=true
function reset(){frame=-1;root=obj(film.entry);pal=Array(96).fill(0);fade=null}
function color(c){return Array.from({length:96},(_,i)=>((c>>(8-i%3*4))&15)*17)}
function tick(o,x,y,depth=0){
 if(depth>15)throw Error('MovE cycle')
 let ops=film.tracks[o.id-n][2],budget=512
 if(o.wait>0)o.wait--
 while(!o.wait&&o.pc<ops.length&&budget--){
  const [id,word,a,b,c,d,e,f]=ops[o.pc++],op=word&255,key=id+':'+(word>>8)
  const X=((a<<16)|b)/65536,Y=((c<<16)|d)/65536
  let k=o.kids.get(key)
  if(op===1){k=obj(id,e<<16>>16);k.x=X;k.y=Y;o.kids.set(key,k)}
  if(op===2)o.kids.delete(key)
  if(op===3)o.kids.clear()
  if(op===4&&k){k.vx=X;k.vy=Y}
  if(op===5&&k&&e){k.vx=(X-k.x)/e;k.vy=(Y-k.y)/e;k.ax=k.ay=0}
  if(op===6&&k){k.ax=X;k.ay=Y}
  if(op===8)o.wait=Math.max(1,a)
  if(op===9)o.wait=Math.max(0,a-frame)
  if(op===12||op===23){pal=op===23?color(b):sprites[id].palette;fade=null}
  if(op===13||op===24)fade={from:pal,to:op===24?color(b):sprites[id].palette,at:frame,len:Math.max(1,op===24?c:a)}
  if(op===14)o.pc=0
  if(op===16&&k)k.mask=(a<<16)|b
  if(op===17&&k)k.step=Math.max(1,a)
  if(op===18&&k){k.sx=a;k.sy=c}
  if(op===19&&k){k.w=a;k.h=c}
  if(op===22)o.pc=a
 }
 if(budget<0)throw Error('MovE loop')
 for(let k of [...o.kids.values()].sort((a,b)=>a.z-b.z)){
  if(k.id>=n)tick(k,x+k.x,y+k.y,depth+1)
  else if(render)blit(k,Math.round(x+k.x),Math.round(y+k.y))
  k.vx+=k.ax;k.vy+=k.ay;k.x+=k.vx;k.y+=k.vy
 }
}
let screen8=new Uint8Array(64000), enhanced=true
const layer=new Uint8Array(64000)
function blit(k,x,y){
 const s=sprites[k.id];x-=s.ox;y-=s.oy
 const w=Math.min(k.w??s.w,s.w-k.sx,320-x),h=Math.min(k.h??s.h,s.h-k.sy,200-y)
 for(let j=Math.max(0,-y);j<h;j++)for(let i=Math.max(0,-x);i<w;i++){
  const p=s.px[(j+k.sy)*s.w+i+k.sx]
  if((p===s.key&&k.id!==38)||j%k.step)continue
  let pos=(y+j)*320+x+i,c=0
  for(let m=0;m<5;m++){let ix=(k.mask>>>(4*m))&15
   c|=(ix===13?1:ix===8?(screen8[pos]>>m)&1:ix<=7?(p>>ix)&1:0)<<m
  }
  screen8[pos]=c;layer[pos]=k.id
 }
}
function seek(t){
 t=Math.max(0,Math.min(490,t))
 if(t<=frame||frame===undefined)reset()
 while(frame<t){
  render=++frame===t
  if(render){screen8.fill(0);layer.fill(255)}
  tick(root,0,0)
  if(fade){let a=Math.min(1,(frame-fade.at)/fade.len);pal=fade.from.map((v,i)=>Math.round(v+(fade.to[i]-v)*a));if(a===1)fade=null}
 }
 // The 32 base colours each get eight discrete light levels.
 const colors=new Uint8ClampedArray(768)
 for(let i=0;i<32;i++)for(let level=0;level<8;level++){
  const m=Math.max(...pal.slice(i*3,i*3+3))/255
  for(let c=0;c<3;c++){
   const v=pal[i*3+c],gain=level-2
   colors[(i*8+level)*3+c]=v*(1+gain*.055)+gain*[5,3.8,5.2][c]*Math.sqrt(m)
  }
 }
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0,id=layer[i],index=screen8[i]
  let level=2
  if(enhanced&&frame>=171&&frame<450){
   const d=((x^y)&1)*.52
   if(id===39||id===38)level=Math.min(7,Math.floor(y/14+d))
   else if(id===17||id===18||id===19)level=(id===17?5:id===19?3:1)+((i>320&&layer[i-320]!==id)?2:0)
   else if(id===8||id===10)level=Math.floor((y+20)/20+d)
   if(frame>=379&&frame<410){
    const glow=Math.max(0,1-Math.hypot(x-158,y-94)/158)*Math.max(0,1-Math.abs(frame-392)/17)
    level+=Math.floor(glow*6+d)
   }
  }
  let p=3*(index*8+Math.min(7,level))
  for(let j=0;j<3;j++)buf.data[4*i+j]=colors[p+j]
  buf.data[4*i+3]=255
 }
 ctx.putImageData(buf,0,0);$('#time').value=t;$('output').value=t+' / 490'
}
let audible=false
const effects=fx.map(s=>new Audio('data:audio/wav;base64,'+s))
function quiet(){effects.forEach(a=>a.pause())}
function cue(i){if(audible){const a=effects[i];a.currentTime=0;a.volume=.38;a.play().catch(()=>{audible=false;ui()})}}
$('#sfx').onclick=()=>{audible=!audible;if(!audible)quiet();ui()}
function ui(){
 $('#sfx').textContent=(it?'Audio ':'Sound ')+(audible?'ON':'OFF')
 document.documentElement.lang=it?'it':'en'
 $('#lang').textContent=it?'English':'Italiano'
 $('#play').textContent=playing?(it?'Pausa':'Pause'):(it?'Riproduci':'Play')
 $('#caption').textContent=it?'Studio del filmato originale. Cadenza selezionabile, maschere e dissolvenze sperimentali. Effetti Amiga con sincronizzazione stimata.':'Original cinematic study. Selectable frame rate, experimental masks and fades. Amiga effects with estimated timing.'
 const s=$('#scene');s.replaceChildren()
 ;(it?['Inizio','Paesaggio','Meteora','Eruzione','Titolo']:['Start','Landscape','Meteor','Eruption','Title']).forEach((x,i)=>s.add(new Option(x,[0,200,379,390,428][i])))
 s.value=[428,390,379,200,0].find(x=>x<=frame)
}
function jump(t){quiet();playing=false;seek(t);ui()}
$('#time').oninput=e=>jump(+e.target.value)
$('#scene').onchange=e=>jump(+e.target.value)
$('#play').onclick=()=>{if(frame>=490)seek(0);playing=!playing;if(!playing)quiet();ui()}
$('#style').onchange=e=>{enhanced=e.target.value==='vga';seek(frame)}
$('#lang').onclick=()=>{it=!it;ui()}
$('#back').onclick=()=>jump(frame-1);$('#forward').onclick=()=>jump(frame+1)
let prev=0
function animate(now){
 let dt=1000/Number($('#fps').value)
 if(playing&&now-prev>=dt){prev=now-(now-prev)%dt;seek(frame+1);if(frame===379)cue(0);if(frame===390)cue(1);if([200,379,390,428].includes(frame))ui();if(frame>=490)jump(490)}
 requestAnimationFrame(animate)
}
seek(playing?0:220);ui();requestAnimationFrame(animate)
