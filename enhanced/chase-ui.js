const $=q=>document.querySelector(q),cfg=window.chaseConfig,ctx=$('canvas').getContext('2d')
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let s,t=0,last=0,terrain,previous,started=0
const T=(a,b)=>it?a:b
const palette=units['tiles.pic'].palette
for(const [name,a] of Object.entries(units)){
 const c=document.createElement('canvas'),g=c.getContext('2d')
 c.width=a.w;c.height=a.h
 const buf=g.createImageData(a.w,a.h),raw=atob(a.data)
 for(let i=0;i<raw.length;i++){
  const p=raw.charCodeAt(i)
  if(name==='tiles.pic'||p!==a.key)buf.data.set([...palette.slice(3*p,3*p+3),255],4*i)
 }
 g.putImageData(buf,0,0);a.c=c
}
function reset(seed){
 s=escapeRun(seed,cfg?.region);t=0;previous=null

 const g=document.createElement('canvas').getContext('2d')
 g.canvas.width=320;g.canvas.height=200
 maps[s.sector].forEach((col,x)=>col.forEach((id,y)=>g.drawImage(units['tiles.pic'].c,Math.floor(id/18)*16,id%18*10,16,10,x*16,y*10,16,10)))
 terrain=g.getImageData(0,0,320,200)
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0
  const shade=Math.min(6,Math.floor(Math.abs(x-159)/58+Math.abs(y-99)/50)+((x+y)%2)+(s.storm?1:0))
  for(let k=0;k<3;k++)terrain.data[i*4+k]*=1.09-shade*.077
 }
 portrait($('#portrait'),faces[who()]);ui();paint()
}
function sprite(key,i,x,y){
 const c=units[key+(i?' #'+(i+1):'')].c
 ctx.drawImage(c,Math.round(x-c.width/2),Math.round(y-c.height/2))
}
function rect(x,y,w,h,color){ctx.fillStyle=color;ctx.fillRect(Math.round(x),Math.round(y),w,h)}
function shadow(x,y,w){
 for(let j=-5;j<=5;j++)for(let i=-w;i<=w;i++)if(i*i/w/w+j*j/26<1&&(i+j)%2)rect(x+i,y+j,1,1,'#371d29')
}
const buttons=[...document.querySelectorAll('#pad button')],keys=['ArrowUp','ArrowRight','ArrowDown','ArrowLeft','Space']
const who=()=>cfg?.who??s.seed%5
const ally=()=>['Dusty','Louie','Ken','Biff','Wells'][who()]
function person(i,x,y){
 const c=units['DUDE'+(i?' #'+(i+1):'')].c
 ctx.imageSmoothingEnabled=false
 ctx.drawImage(c,x-c.width,y-c.height,c.width*2,c.height*2)
}
function ring(p,c,r){
 for(const a of [-1,1])for(const b of [-1,1]){
  rect(p.x+a*r-(a>0?5:0),p.y+b*r,6,1,c)
  rect(p.x+a*r,p.y+b*r-(b>0?5:0),1,6,c)
 }
}
function paint(){
 const phase=previous&&moving?Math.min(1,(performance.now()-started)/125):1
 const tween=(a,b)=>phase===1?a:{x:Math.round(b.x+(a.x-b.x)*phase),y:Math.round(b.y+(a.y-b.y)*phase)}
 ctx.putImageData(terrain,0,0)
 const goal=s.carrying?s.home:s.friend
 for(let x=28;x<=292;x+=12)for(let y=28;y<=172;y+=12)rect(x,y,1,1,'#eebb82')
 for(let i=0;i<3;i++)rect(s.home.x-24,s.home.y-9+i*8,13,3,'#66f8d3')
 ring(s.home,'#66f8d3',13)
 if(!s.carrying){
  person(0,s.friend.x,s.friend.y)
  ring(s.friend,'#ffe45f',10+Math.round(Math.sin(t*.2)*2))
 }
 if(s.lure)for(let j=0;j<18;j++){
  const a=j*2.4+t*.23,r=2+j%7
  rect(s.lure.x+r*Math.cos(a),s.lure.y+r*Math.sin(a)-j%4,2,2,j%2?'#ff3e16':'#ffffa9')
 }
 for(const [i,ant] of s.ants.entries()){
  const a=tween(ant,previous?.ants[i])
  shadow(a.x+15,a.y+28,17)
  const pose=antPose(ant,s.turn),[w,h]=sizes[pose]
  sprite('ANTS',pose,a.x+w/2,a.y+h/2)
  if(ant.lock){
   rect(a.x+11,a.y-4,9,3,'#301421')
   rect(a.x+12,a.y-3,7,1,'#ff5539')
  }
 }
 const p=tween(s.hero,previous?.hero)
 if(s.carrying)person(0,p.x+10,p.y+8)
 shadow(p.x,p.y+4,5)
 person([8,0,16,28][s.dir??1]+s.turn%4,p.x,p.y)
 ring(p,s.safe?'#ff755a':'#ffffff',8)
 if(!s.done){
  const dx=Math.sign(goal.x-p.x),dy=Math.sign(goal.y-p.y)
  if(dx)rect(p.x+12*dx,p.y-1,2,3,'#ffffff')
  if(dy)rect(p.x-1,p.y+12*dy,3,2,'#ffffff')
 }
}
function ui(){
 document.documentElement.lang=T('it','en')
 document.title=$('h1').textContent=T('La strada del ritorno','The Road Home')
 $('#motion').textContent=T('Moto ','Motion ')+(moving?'ON':'OFF')
 $('#sound').textContent='Audio '+(audio?'ON':'OFF')
 $('#lang').textContent=T('English','Italiano')
 $('footer').hidden=!!cfg
 $('#new').textContent=T('Nuova pellicola','New reel')
 $('#stats').textContent=T('Passi ','Steps ')+s.turn+'/80 · '+T('Salute ','Health ')+s.life+'/3 · '+T('Razzi ','Flares ')+s.flares
 buttons[4].textContent=T('Razzo','Flare')
 buttons.forEach((b,i)=>b.disabled=!!s.done||i===4&&!s.flares)
 const target=s.carrying?s.home:s.friend
 const x=(target.x-s.hero.x)/12,y=(target.y-s.hero.y)/12
 $('#goal').textContent=s.done===100?T('Rientro riuscito','Back safe'):s.done?T('Soccorso fallito','Rescue failed'):s.carrying?T('Rientra alla base verde','Return to green base'):T('Raggiungi ','Reach ')+ally()+T(' nel riquadro giallo',' in the yellow box')
 $('#report').textContent=s.done===100?ally()+T(' in salvo. Il secondo attacco è sventato.',' is safe. Second attack averted.'):s.done?T('Lo sciame è passato.','The swarm got through.'):(x?(x>0?'→ ':'← ')+Math.abs(x)+'  ':'')+(y?(y>0?'↓ ':'↑ ')+Math.abs(y):'')+(s.lure?T(' · Richiamo ',' · Decoy ')+s.lure.left:'')+(s.safe?T(' · Protezione ',' · Shield ')+s.safe:'')
 $('#help').textContent=T('Sei nel mirino bianco. Muoviti con le frecce o tocca il terreno per fare un passo. Il tempo avanza solo quando agisci.','You are in the white sights. Use arrows or tap the ground to take one step. Time moves only when you act.')
 $('#extra').textContent=T('La barra rossa indica chi ti insegue. Lascia un razzo con Spazio e allontanati. Le formiche inseguono il razzo per otto passi.','Red bars mark pursuers. Drop a flare with Space and move away. Ants follow the flare for eight steps.')
 $('#exit').textContent=cfg?s.done?T('Torna al distretto','Return to district'):s.turn?T('Abbandona • perdi 1','Abort • lose 1'):T('Annulla','Cancel'):T('Riprova','Replay')
}
function order(id){
 const before=structuredClone(s)
 if(!moveHero(s,id))return
 previous=before;started=performance.now()
 if(audio){
  const k=s.life<before.life?'ants':s.carrying!==before.carrying||s.done===100?'elbell':id===4?'click':null
  if(k)new Audio('data:audio/wav;base64,'+voices[k]).play().catch(()=>{})
 }
 ui();paint()
}
function animate(now){
 if(moving&&now-last>=40){last=now;t++;paint()}
 requestAnimationFrame(animate)
}
buttons.forEach((b,i)=>b.onclick=()=>order(i))
$('#view').onclick=e=>{
 const b=e.currentTarget.getBoundingClientRect()
 const x=(e.clientX-b.left)*320/b.width-s.hero.x,y=(e.clientY-b.top)*200/b.height-s.hero.y
 if(Math.max(Math.abs(x),Math.abs(y))>5)order(Math.abs(x)>Math.abs(y)?x>0?1:3:y>0?2:0)
}
onkeydown=e=>{
 if(keys.includes(e.code)&&e.target.tagName!=='INPUT'){
  e.preventDefault()
  if(!e.repeat||e.code!=='Space'&&performance.now()-started>=120)order(keys.indexOf(e.code))
 }
}
$('#motion').onclick=()=>{moving=!moving;ui();paint()}
$('#sound').onclick=()=>{audio=!audio;ui()}
$('#lang').onclick=()=>{it=!it;ui()}
$('#exit').onclick=()=>cfg?parent.finishChase(window,s.done||(s.turn?101:0),it,audio):reset(s.seed)
$('form').onsubmit=e=>{e.preventDefault();reset(+$('input').value)}
reset(cfg?.seed??195707);requestAnimationFrame(animate)
