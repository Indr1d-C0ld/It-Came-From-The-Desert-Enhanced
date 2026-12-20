const $=q=>document.querySelector(q),cfg=window.flightConfig,ctx=$('#view').getContext('2d'),radar=$('#map').getContext('2d')
let it=cfg?.it??true,sound=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
const T=(a,b)=>it?a:b
const palette=units['tiles.pic'].palette
const surface=(w,h)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c.getContext('2d')}
for(const [name,a] of Object.entries(units)){
 const g=surface(a.w,a.h),buf=g.createImageData(a.w,a.h),raw=atob(a.data)
 for(let i=0;i<raw.length;i++){
  const p=raw.charCodeAt(i)
  if(name==='tiles.pic'||p!==a.key)buf.data.set([...palette.slice(3*p,3*p+3),255],4*i)
 }
 g.putImageData(buf,0,0);a.c=g.canvas
 if(name!=='tiles.pic'){
  const shadow=surface(a.w,a.h)
  for(let i=0;i<raw.length;i++)buf.data.set([42,26,38,buf.data[i*4+3]&&((i%a.w+Math.floor(i/a.w))%2?255:0)],4*i)
  shadow.putImageData(buf,0,0);a.shadow=shadow.canvas
 }
}
const scenes=new Map(),thumbnails=new Map()
function scene(slot){
 if(scenes.has(slot))return scenes.get(slot)
 const g=surface(320,200)
 maps[slots.indexOf(slot)].forEach((col,x)=>col.forEach((id,y)=>g.drawImage(units['tiles.pic'].c,Math.floor(id/18)*16,id%18*10,16,10,x*16,y*10,16,10)))
 const thumb=surface(16,10)
 thumb.imageSmoothingEnabled=false
 thumb.drawImage(g.canvas,0,0,16,10)
 thumbnails.set(slot,thumb.canvas)
 const buf=g.getImageData(0,0,320,200)
 for(let i=0;i<64000;i++){
  const x=i%320,y=Math.floor(i/320),level=Math.min(6,Math.floor(2.4+1.2*Math.sin(x*Math.PI/160)+1.2*Math.cos(y*Math.PI/100))+(x+y)%2)
  for(let j=0;j<3;j++)buf.data[4*i+j]*=1.09-.065*level
 }
 g.putImageData(buf,0,0);scenes.set(slot,g.canvas)
 return g.canvas
}
const keys=['ArrowUp','ArrowRight','ArrowDown','ArrowLeft'],buttons=[...document.querySelectorAll('#pad button')]
let landscape
let s,heading=0,flight=null,t=0,last=0,wide=false
function reset(seed,free=false){
 landscape=null;s=sortie(seed,cfg?.chapter??0,free);heading=0;flight=null;wide=free;t=0
 ui();paint()
}
function rect(g,x,y,w,h,color){g.fillStyle=color;g.fillRect(x,y,w,h)}
function marker(g,x,y,c,r){
 for(const a of [-1,1])for(const b of [-1,1]){
  rect(g,x+a*r-(a>0?3:0),y+b*r,4,1,c)
  rect(g,x+a*r,y+b*r-(b>0?3:0),1,4,c)
 }
}
function atlas(){
 const g=$('#atlas').getContext('2d')
 if(!landscape){
  const q=surface(960,600)
  q.imageSmoothingEnabled=false
  s.land.forEach((v,p)=>{scene(v);q.drawImage(thumbnails.get(v),p%60*16,Math.floor(p/60)*10)})
  landscape=q.canvas
 }
 g.drawImage(landscape,0,0)
 const point=p=>[p%60*16+8,Math.floor(p/60)*10+5]
 for(const p of s.trail){
  const [x,y]=point(p)
  rect(g,x-2,y-2,4,4,'#ffe9b2')
 }
 for(const [p,c] of [[base,'#66f8d3'],[s.target,'#ffe45f'],[s.p,'#ffffff']]){
  const [x,y]=point(p)
  if(p===s.p)marker(g,x,y,c,12)
  else rect(g,x-4,y-4,9,9,c)
 }
}
function chart(){
 $('#view').hidden=wide
 $('#atlas').hidden=!wide
 if(wide)atlas()
 const scale=wide?3:10,x0=wide?0:Math.min(42,Math.max(0,s.p%60-9)),y0=wide?0:Math.min(42,Math.max(0,Math.floor(s.p/60)-9))
 const pos=p=>[(p%60-x0)*scale,(Math.floor(p/60)-y0)*scale]
 rect(radar,0,0,180,180,'#191725')
 s.land.forEach((v,p)=>{
  const [x,y]=pos(p)
  if(x<0||y<0||x>=180||y>=180)return
  const c=v===130?'#db6038':v<54?'#987451':v>130?'#625467':'#3e2e36'
  rect(radar,x,y,scale-1,scale-1,c)
 })
 for(const p of s.trail){const [x,y]=pos(p);rect(radar,x+(wide?0:3),y+(wide?0:3),wide?2:3,wide?2:3,'#ecb366')}
 for(const [p,c] of [[base,'#66f8d3'],[s.target,'#ffe45f'],[s.p,'#ffffff']]){
  const [x,y]=pos(p),m=wide?1:4
  if(p===s.p)marker(radar,x+m,y+m,c,wide?3:6)
  else rect(radar,x,y,scale-1,scale-1,c)
 }
}
function paint(){
 if(wide)return
 const d=flight?.dir??heading,k=flight?flight.frame/12:1
 const dx=[0,320,0,-320][d],dy=[-200,0,200,0][d]
 if(flight)ctx.drawImage(scene(s.land[flight.from]),-Math.round(dx*k),-Math.round(dy*k))
 ctx.drawImage(scene(s.land[s.p]),dx-Math.round(dx*k),dy-Math.round(dy*k))
 if(!flight&&(s.p===base||s.p===s.target))marker(ctx,160,100,s.p===base?'#66f8d3':'#ffe45f',29+Math.round(2*Math.sin(t*.2)))
 const a=units[['PLAN','PLAN #3','PLAN #2','PLAN #4'][d]],bob=Math.round(2*Math.sin(t*.17))
 ctx.drawImage(a.shadow,Math.floor(176-a.w/2),Math.floor(116-a.h/2))
 ctx.drawImage(a.c,Math.floor(160-a.w/2),Math.floor(100-a.h/2)+bob)
 for(let i=0;i<4;i++){
  const x=(t*3+i*79)%400-60,y=24+i*51
  for(let j=0;j<13;j++)rect(ctx,x+j*3,y+Math.round(2*Math.sin(j)),4,1,'#f3c68b')
 }
 if(!s.free){
  rect(ctx,8,183,304,9,'#231829')
  rect(ctx,10,185,Math.floor(300*s.fuel/s.capacity),5,s.fuel<=4?'#ff6345':'#83d9bb')
 }
}
const xy=p=>String(p%60).padStart(2,'0')+' / '+String(Math.floor(p/60)).padStart(2,'0')
function ui(){
 document.documentElement.lang=T('it','en');document.title=$('h1').textContent=T('Ali sulla valle','Wings over the Valley')
 $('#motion').textContent=T('Moto ','Motion ')+(moving?'ON':'OFF')
 $('#sound').textContent='Audio '+(sound?'ON':'OFF')
 $('#lang').textContent=T('English','Italiano')
 $('footer').hidden=!!cfg
 $('#new').textContent=T('Nuova missione','New mission')
 $('#free').textContent=s.free?T('Missione','Mission'):T('Esplora senza limiti','Unlimited flight')
 $('#stats').textContent=xy(s.p)+' · '+T('Carburante ','Fuel ')+(s.free?'∞':s.fuel+'/'+s.capacity)+' · '+T('Settore ','Sector ')+s.land[s.p]
 const goal=s.scan?base:s.target
 $('#report').textContent=s.free?T('Volo libero. Tocca la carta completa per spostarti.','Free flight. Tap the full map to relocate.'):s.done?T(s.done===90?'Foto consegnate. Un jet in più per il convoglio.':'Carburante esaurito. Recupero di emergenza.',s.done===90?'Photos delivered. One extra jet for the convoy.':'Out of fuel. Emergency pickup.'):(s.scan?T('Foto scattate! Rientra alla base verde ','Photos taken! Return to green base '):T('Fotografa il segnale giallo ','Photograph yellow signal '))+xy(goal)+' · '+T('Distanza minima ','Minimum distance ')+distance(s.p,goal)
 $('#help').textContent=(s.free?'':T('Andata e ritorno. ','Round trip. '))+T('Le parentesi bianche indicano il biplano. Ogni passo costa 1, oppure 3 nelle celle arancioni. Usa le frecce o i pulsanti.','White brackets mark your plane. Each step costs 1, or 3 in orange cells. Use arrows or buttons.')
 $('#zoom').textContent=wide?T('Carta locale','Local map'):T('Carta completa','Full map')
 $('#exit').textContent=cfg?(s.done?T('Rientra','Return'):s.trail.length>1?T('Abbandona il volo','Abort flight'):T('Annulla','Cancel')):T('Ricomincia','Restart')
 $('#exit').disabled=!!flight
 buttons.forEach((b,i)=>{
  const q=next(s.p,dirs[i])
  b.disabled=!!flight||!!s.done||q<0||(!s.free&&cost(s,q)>s.fuel)
  b.textContent='↑→↓←'[i]+' '+(q<0?'–':cost(s,q))
 })
 chart()
}
function move(i){
 if(flight)return
 const from=s.p
 if(!fly(s,dirs[i]))return
 if(sound&&s.trail.length%5===2)new Audio('data:audio/wav;base64,'+engine).play().catch(()=>{})
 heading=i
 if(moving)flight={from,dir:i,frame:0}
 ui();paint()
}
function animate(now){
 if(now-last>=40&&((moving&&!wide)||flight)){
  last=now;t++
  if(flight&&++flight.frame>=12){flight=null;ui()}
  paint()
 }
 requestAnimationFrame(animate)
}
buttons.forEach((b,i)=>b.onclick=()=>move(i))
onkeydown=e=>{if(keys.includes(e.key)&&e.target.tagName!=='INPUT'){e.preventDefault();move(keys.indexOf(e.key))}}
$('#atlas').onclick=$('#map').onclick=e=>{
 if(!wide||!s.free||flight)return
 const b=e.currentTarget.getBoundingClientRect()
 s.p=Math.floor((e.clientX-b.left)*60/b.width)+60*Math.floor((e.clientY-b.top)*60/b.height)
 s.trail=[s.p];wide=false;ui();paint()
}
$('#motion').onclick=()=>{moving=!moving;ui()}
$('#sound').onclick=()=>{sound=!sound;ui()}
$('#lang').onclick=()=>{it=!it;ui()}
$('#zoom').onclick=()=>{wide=!wide;ui();paint()}
$('#exit').onclick=()=>cfg?parent.finishFlight(window,s.done||(s.trail.length>1?91:0),it,sound):reset(s.seed,s.free)
$('form').onsubmit=e=>{e.preventDefault();reset(+$('input').value)}
$('#free').onclick=()=>reset(s.seed,!s.free)
reset(cfg?.seed??195707);requestAnimationFrame(animate)
