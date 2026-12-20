const $=q=>document.querySelector(q),cfg=window.fireConfig,ctx=$('#view').getContext('2d',{alpha:false})
const render=true,T=(a,b)=>it?a:b
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let s,active,hand,burst,paused,timed=false,started,last=0,frame=0,ambience
const keys=new Set()
const reel=typeof prologueData==='undefined'?null:makePrelude(prologueData)
let manual=false,gun
function aimStep(){
 const d=(a,b)=>+keys.has('Arrow'+a)-keys.has('Arrow'+b)
 ;[gun.x,gun.vx]=step(gun.x,gun.vx,d('Right','Left'),40,300)
 ;[gun.y,gun.vy]=step(gun.y,gun.vy,d('Down','Up'),165,240)
}
const pixels=ctx.createImageData(320,200),raw=atob(background.data),palette=background.palette
const colors=Array.from({length:224},(_,i)=>{
 const [r,g,b]=palette.slice(3*Math.floor(i/7),3*Math.floor(i/7)+3),k=i%7
 return [r*(.58+.105*k)+12*k,g*(.55+.078*k)+3*k,b*(.72-.032*k)+9,255]
})
const flame=['#000000','#e63816','#ff9424','#fff4a8']
const rgb=h=>[...h.slice(1).match(/../g).map(v=>parseInt(v,16)),255]
for(const [id,a] of Object.entries(sprites)){
 const c=document.createElement('canvas'),g=c.getContext('2d')
 c.width=a.w;c.height=a.h
 const buf=g.createImageData(a.w,a.h),bytes=atob(a.data)
 for(let i=0;i<bytes.length;i++){
  const p=bytes.charCodeAt(i)
  if(p===a.key)continue
  const hue=+id===16?colors[p*7+4]:+id>=32?rgb(['#255d9b','#428bbb','#7cdafa','#d9ffff'][p%4]):rgb(flame[p%4])
  buf.data.set(hue,4*i)
 }
 g.putImageData(buf,0,0);a.c=c
}
function blit(k,x,y){
 const a=sprites[k.id],sx=k.sx||0,sy=k.sy||0
 if(sy>=a.h)return
 ctx.drawImage(a.c,sx,sy,a.w-sx,a.h-sy,x-a.ox,y-a.oy,a.w-sx,a.h-sy)
}
const track=name=>obj(n+film.tracks.findIndex(t=>t[0]===name))
function paint(){
 const heat=new Uint8Array(64000)
 s.levels.forEach((v,i)=>{
  if(!v)return
  const X=rules.x[i],Y=rules.y[i]-v*6,r=38+v*13+(frame+i*7)%7
  for(let y=Math.max(0,Y-r);y<Math.min(200,Y+r);y++)for(let x=Math.max(0,X-r);x<Math.min(320,X+r);x++){
   const j=y*320+x
   heat[j]=Math.max(heat[j],Math.floor(6*(1-((x-X)**2+(y-Y)**2)/(r*r))))
  }
 })
 for(let j=0;j<64000;j++)pixels.data.set(colors[raw.charCodeAt(j)*7+Math.min(6,heat[j]+((j+(j/320|0))&1))],j*4)
 ctx.putImageData(pixels,0,0)
 s.levels.forEach((h,i)=>{
  if(!h){active[i]=null;return}
  if(active[i]?.h!==h)active[i]={h,o:track('Fire'+'ABCDE'[h-1])}
  tick(active[i].o,rules.x[i],rules.y[i])
  for(let j=0;j<h*2;j++){
   const age=(frame*2+j*31+i*5)%58
   ctx.fillStyle=flame[age>40?1:3]
   ctx.fillRect(rules.x[i]+(j*13%25)-12+Math.round(Math.sin(age*.12)*4),rules.y[i]-h*9-age,1,2)
  }
 })
 const u=manual?gun.x:rules.x[hand],v=manual?gun.y-64:rules.y[hand]
 blit({id:16},u,v+64)
 for(const j of s.jets){
  const water=track('Water')
  // Recreate the current pose without redrawing earlier frames.
  ctx.save();ctx.beginPath();ctx.rect(0,0,0,0);ctx.clip()
  for(let t=0;t<j.age;t++)tick(water,0,0)
  ctx.restore();tick(water,j.x-1,j.y)
 }
 s.levels.forEach((h,i)=>{
  if(!h)return
  const x=rules.x[i],y=rules.y[i]
  ctx.fillStyle='#241329';ctx.fillRect(x-6,y-6,13,13)
  ctx.fillStyle=s.jets.some(j=>reaches(i,j.x,j.y))?'#7cdafa':'#fff4a8'
  glyphs[i].forEach((row,k)=>{for(let m=0;m<3;m++)if(row&(4>>m))ctx.fillRect(x-3+m*2,y-5+k*2,2,2)})
 })
 if(manual){
  ctx.fillStyle='#7cdafa'
  for(const d of [-1,1]){
   ctx.fillRect(u-2,v+d*8,5,1)
   ctx.fillRect(u+d*8,v-2,1,5)
  }
  ctx.fillRect(u,v,1,1)
 }
}
const glyphs=[[2,6,2,2,7],[7,1,7,4,7],[7,1,7,1,7],[5,5,7,1,1],[7,4,7,1,7],[7,4,7,5,7],[7,1,2,2,2],[7,5,7,5,7]]
const buttons=rules.x.map((_,i)=>{
 const b=document.createElement('button')
 b.onclick=()=>order(i);$('#controls').append(b);return b
})
function ui(){
 document.documentElement.lang=T('it','en')
 document.title=$('h1').textContent=T('La stanza in fiamme','The Burning Room')
 $('#motion').textContent=T('Moto ','Motion ')+(moving?'ON':'OFF')
 $('#sound').textContent='Audio '+(audio?'ON':'OFF')
 $('#lang').textContent=T('English','Italiano')
 $('footer').hidden=!!cfg
 $('#new').textContent=T('Nuova pellicola','New reel')
 $('#goal').textContent=s.done===110?T('Fuoco spento','Fire extinguished'):s.done?T('Il fumo ti ha stordito','Overcome by smoke'):T('Calore ','Heat ')+s.heat+' / 20'
 $('#bar').style.width=Math.min(100,s.heat*5)+'%'
 $('#status').textContent=s.done?(cfg?(s.done===110?T('Hai recuperato una carica.','One charge recovered.'):T('Ti risvegli al Melville.','You wake up at Melville.')):T('Getti usati ','Jets used ')+s.shots):paused?T('In pausa','Paused'):T('Spegni tutti i focolai prima che il calore raggiunga 20.','Put out every fire before heat reaches 20.')
 $('#stats').textContent=T('Focolai ','Fires ')+s.levels.filter(Boolean).length+T(' · Getti in volo ',' · Incoming jets ')+s.jets.length+'/5'
 $('#aim').textContent=manual?T('Mira libera','Free aim'):T('Mira guidata','Guided aim')
 $('#aim').disabled=!!s.done
 if(reel?.notebook&&s.done===110)$('#status').textContent=T('Quaderno salvato. Una carica e fiducia di Biff +1.','Notebook saved. One charge and Biff’s trust +1.')
 $('#wait').textContent=T('Attendi','Wait')
 $('#wait').disabled=timed||!!s.done||!!burst
 $('#clock').textContent=timed?T('Tempo reale','Real time'):T('A turni','Turn-based')
 $('#clock').disabled=!!s.done||!!burst
 $('#pause').hidden=!timed||!!s.done
 $('#pause').textContent=paused?T('Riprendi','Resume'):T('Pausa','Pause')
 $('#help').textContent=T('Premi 1–8 o tocca un focolaio. Ogni getto toglie un livello. In azzurro vedi quanti getti sono diretti lì.','Press 1–8 or tap a fire. Each jet removes one level. Blue numbers count jets heading there.')
 $('#extra').textContent=timed?T('Il tempo scorre anche se non agisci. P mette in pausa.','Time passes without input. P pauses.'):T('Un getto arriva dopo due azioni. Premi Spazio per attendere. Ogni fiamma cresce fino al proprio limite.','Jets arrive after two actions. Press Space to wait. Each fire grows to its own limit.')
 if(manual){
  $('#help').textContent=T('Frecce per mirare, Spazio per sparare. Puoi anche toccare la scena. Centra il numero entro 7 pixel per asse.','Aim with arrows and fire with Space, or tap the scene. Hit within 7 pixels of the number on each axis.')
  $('#extra').textContent=timed?T('P per la pausa.','P to pause.'):T('Il getto arriva dopo due azioni. Attendi per far avanzare il tempo.','A jet lands after two actions. Wait to advance time.')
 }
 $('#exit').textContent=cfg?s.done?T('Continua','Continue'):started?T('Abbandona • ricovero','Give up • hospital'):T('Annulla','Cancel'):T('Riprova','Replay')
 buttons.forEach((b,i)=>{
  const arriving=s.jets.filter(j=>reaches(i,j.x,j.y)).length
  b.disabled=!!s.done||paused||!s.levels[i]||!!burst||s.jets.length===5
  b.innerHTML=(i+1)+' · '+s.levels[i]+'/'+rules.cap[i]+'<small>'+T('Getti ','Jets ')+arriving+'</small>'
 })
}
function loopAudio(){
 if(!ambience){ambience=new Audio('data:audio/wav;base64,'+fx.fire);ambience.loop=true;ambience.volume=.24}
 if(audio&&!s.done&&!paused)ambience.play().catch(()=>{})
 else ambience.pause()
}
function reset(seed){
 if(reel){ambience?.pause();return reel.begin(seed)}
 playFire(seed)
}
function playFire(seed,targets=4){
 gun={x:160,y:180,vx:0,vy:0};keys.clear();manual=false;s=ignition(seed,false,targets);active=[];hand=0;burst=0;started=false;timed=false;paused=false
 ui();paint();loopAudio()
}
function advance(){
 updateFire(s)
 if(s.done){burst=0;loopAudio()}
}
function order(i){
 if(s.done||paused||burst||i===-1&&timed)return
 if(i!==-1){
  if(!(i===-2?jet(s,-1,gun.x,gun.y):jet(s,i)))return
  if(i>=0){hand=i;gun={x:rules.x[i],y:rules.y[i]+64,vx:0,vy:0}}
  if(audio){const a=new Audio('data:audio/wav;base64,'+fx.water);a.volume=.3;a.play().catch(()=>{})}
 }
 started=true
 if(!timed){
  burst=6
  if(!moving)while(burst){burst--;advance()}
 }
 ui();paint()
}
function animate(now){
 if(reel?.open){reel.advance(now);requestAnimationFrame(animate);return}
 if(!paused&&!s.done&&now-last>=40&&(moving||timed||burst||manual&&(keys.size||gun.vx||gun.vy))){
  last=now-(now-last)%40
  if(manual)aimStep()
  if(moving)frame++
  if(timed||burst){
   if(burst)burst--
   advance();ui()
  }
  paint()
 }
 requestAnimationFrame(animate)
}
$('#view').onclick=e=>{
 const b=e.currentTarget.getBoundingClientRect()
 const x=(e.clientX-b.left)*320/b.width,y=(e.clientY-b.top)*200/b.height
 if(manual){
  gun={x:Math.round(x),y:Math.round(y)+64,vx:0,vy:0}
  order(-2);return
 }
 let best=32,id=-1
 s.levels.forEach((h,i)=>{
  const d=Math.hypot(x-rules.x[i],y-rules.y[i])
  if(h&&d<best){best=d;id=i}
 })
 if(id>=0)order(id)
}
$('#aim').onclick=()=>{manual=!manual;keys.clear();ui();paint()}
onkeyup=e=>keys.delete(e.code)
onblur=()=>keys.clear()
$('#motion').onclick=()=>{moving=!moving;ui();paint()}
$('#sound').onclick=()=>{audio=!audio;ui();loopAudio()}
$('#lang').onclick=()=>{it=!it;ui()}
$('#clock').onclick=()=>{timed=!timed;started=true;paused=false;ui();loopAudio()}
$('#pause').onclick=()=>{paused=!paused;ui();loopAudio()}
$('#wait').onclick=()=>order(-1)
$('#exit').onclick=()=>cfg?parent.finishFire(window,reel?.notebook&&s.done?s.done+2:s.done||(started?111:0),it,audio):reset(s.seed)
$('form').onsubmit=e=>{e.preventDefault();reset(+$('input').value)}
onkeydown=e=>{
 if(reel?.open||e.target.tagName==='INPUT')return
 if(manual&&e.code.startsWith('Arrow')){e.preventDefault();keys.add(e.code);return}
 if(e.repeat)return
 if(/^[1-8]$/.test(e.key))order(+e.key-1)
 if(e.code==='Space'){e.preventDefault();order(manual?-2:-1)}
 if(e.code==='KeyP'&&timed&&!s.done)$('#pause').click()
}
reset(cfg?.seed??195707);requestAnimationFrame(animate)
