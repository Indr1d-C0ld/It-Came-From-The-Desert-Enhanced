const point=i=>wardPoint(s.level,i)
const $=q=>document.querySelector(q),cfg=window.wardConfig,T=(it,en)=>italian?it:en
let italian=cfg?.it??true,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
function start(seed){return wardStart(seed,cfg?.branch??admissions[seed%admissions.length].branch)}
let s=start(cfg?.seed??195707),previous=null,stamp=0,historyMoves=[]
const slot=cfg?'ward-linked-v1':'ward-free-v1'
const canvas=$('canvas'),g=canvas.getContext('2d',{alpha:false}),pal=wardArt['tiles.dat'].palette
const colors=Array.from({length:32},(_,i)=>'rgb('+pal.slice(3*i,3*i+3).join(',')+')')
const raw=x=>Uint8Array.from(atob(x),c=>c.charCodeAt(0))
const maps=floors.map(f=>{
 const c=document.createElement('canvas');c.width=768;c.height=480
 const data=raw(f.data),b=g.createImageData(768,480)
 for(let y=0;y<480;y++)for(let x=0;x<768;x++){
  const k=data[x+y*f.w],v=k*3
  const glow=Math.min(Math.abs(x-166),Math.abs(x-359),Math.abs(x-600),Math.abs(y-60),Math.abs(y-420))
  const light=[.49,.6,.72,.83,.94,1,1.08][x<40||x>=728||y<36||y>=445?0:Math.max(1,6-Math.floor((glow+(x+y)%3)/14))]
  for(let i=0;i<3;i++)b.data[(y*768+x)*4+i]=pal[v+i]*light
  b.data[(y*768+x)*4+3]=255
 }
 c.getContext('2d').putImageData(b,0,0);return c
})
for(const obj of Object.values(wardArt))obj.pixels=raw(obj.data)
const box=(x,y,w,h,c)=>{g.fillStyle=c;g.fillRect(Math.round(x),Math.round(y),w,h)}
const teal='#63ffe1',red='#ff6157',gold='#ffd159',shadow='#180f24'
function ring(x,y,r,c){
 for(const a of [-1,1])for(const b of [-1,1]){
  box(x+a*r-(a>0?7:0),y+b*r,9,2,c);box(x+a*r,y+b*r-(b>0?7:0),2,9,c)
 }
}
function sprite(name,f,x,y){
 const o=wardArt[name+(f>1?' #'+f:'')]
 box(x-11,y+9,23,4,'#423743')
 for(let j=0;j<o.h;j++)for(let i=0;i<o.w;i++){
  const k=o.pixels[j*o.w+i]
  if(k!==o.key)box(x-o.w+2*i,y-o.h+2*j,2,2,colors[k])
 }
}
function draw(now){
 g.drawImage(maps[s.level],0,0)
 const p=moving&&previous&&previous.level===s.level?Math.min(1,(now-stamp)/340):1
 const tick=moving?Math.floor(now/110):0
 const next=wardPatrol(s,1),guards=wardPatrol(s)
 for(let i=0;i<12;i++){
  const [x,y]=point(i)
  for(const d of [1,3]){
   if(!connected(s.level,i,i+d))continue
   const [u,v]=point(i+d)
   for(let j=0;j<1;j+=.06)box(x+j*(u-x),y+j*(v-y),3,3,'#405560')
  }
  box(x-5,y-5,11,11,shadow);box(x-3,y-3,7,7,next.includes(i)?red:'#e3dbc5')
  if(wardMoves(s).includes(i)&&i!==s.pos)ring(x,y,13,wardRisk(s,i)?red:teal)
 }
 const target=s.level?10:s.badge?4:2
 const [x,y]=point(target)
 ring(x,y,21+tick%3,gold)
 box(x-9,y-7,18,14,gold);box(x-6,y-4,12,8,shadow)
 if(s.badge){for(let j=0;j<3;j++)box(x+j*4-6,y+2-j*2,4,2,gold)}
 else box(x-4,y-2,5,5,gold)
 if(s.level&&!s.supply){box(155,49,22,22,shadow);box(158,58,16,5,teal);box(164,52,5,16,teal)}
 function actor(i,j,name){
  const [x,y]=point(i),[u,v]=point(j),cx=x+(u-x)*p,cy=y+(v-y)*p
  const d=i===j?0:u>x?2:u<x?6:v<y?4:0
  sprite(name,1+d*5+(p<1?tick%4:0),cx,cy)
  ring(cx,cy,17,name==='HERO'?teal:red)
 }
 guards.forEach((v,i)=>actor(p<1?wardPatrol(previous)[i]:v,v,i?'MCST':'MDOC'))
 actor(p<1?previous.pos:s.pos,s.pos,'HERO')
 if(s.done){box(0,0,768,6,s.done>0?teal:red)}
}
const controls={up:-3,left:-1,wait:0,right:1,down:3}
function update(){
 document.documentElement.lang=T('it','en');document.title=$('h1').textContent=T('Turno di notte','Night Shift')
 $('#brand').textContent='MELVILLE   /   '+String(s.seed).padStart(6,'0')
 $('#lang').textContent=T('English','Italiano')
 $('#motion').textContent=moving?T('Animazioni ON','Motion ON'):T('Animazioni OFF','Motion OFF')
 $('#stats').textContent=T('Piano ','Floor ')+(2-s.level)+T(' · Mosse ',' · Moves ')+s.passes+T(' · Fermi ',' · Stops ')+s.seen+'/2'
 $('h2').textContent=s.done?(s.done>0?T('Fuori dal Melville','Out of Melville'):T('Sotto osservazione','Under observation')):s.level?T('Porta sud','South door'):s.badge?T('Scendi le scale','Take the stairs'):T('Il pass di Judy','Judy’s pass')
 $('#goal').textContent=s.done?(s.done>0?T('Hai raggiunto la strada.','You reached the street.'):T('Il turno del mattino passa senza di te.','You miss the morning shift.')):s.level?T('Esci a sud. Il kit a nord-ovest è facoltativo e ripara un punto nel distretto più debole.','Exit south. The optional kit in the northwest repairs one point in the weakest district.'):s.badge?T('Raggiungi il pianerottolo dorato.','Reach the gold landing.'):T('Raggiungi il pass dorato in alto a destra, poi scendi al piano di sotto.','Reach the gold pass in the upper right, then take the stairs.')
 $('#message').textContent=T({start:'Judy ha lasciato il pass sul carrello.',caught:'Ti hanno fermato. Al secondo fermo resti qui.',walk:'Le pattuglie si sono mosse.',wait:'Trattieni il respiro.',stairs:'Sei al piano inferiore.',badge:'Pass recuperato.',supply:'Kit recuperato.',exit:s.supply?'Kit consegnato.':'Sei fuori.'},{start:'Judy left her pass on the cart.',caught:'Caught. A second stop keeps you here.',walk:'The patrols have moved.',wait:'You hold your breath.',stairs:'You made it downstairs.',badge:'Pass recovered.',supply:'Kit recovered.',exit:s.supply?'Kit delivered.':'You’re out.'})[s.notice]
 $('#moves').hidden=!!s.done
 for(const [id,d] of Object.entries(controls)){
  const b=$('#'+id);b.disabled=!wardMoves(s).includes(s.pos+d)
  const danger=!b.disabled&&wardRisk(s,s.pos+d)
  b.classList.toggle('risk',danger)
  b.textContent=(d?({up:'▲',down:'▼',right:'▶',left:'◀'})[id]:T('Aspetta','Wait'))+(danger?' !':'')
 }
 $('#finish').hidden=!s.done;$('#finish').textContent=cfg?T('Torna alla campagna','Return to campaign'):T('Riprova','Replay')
 $('#legend').textContent=T('Tu e i passaggi sicuri in turchese. I punti rossi indicano le prossime fermate delle pattuglie. Evita le mosse con !','Teal marks you and safe moves. Red dots show the next patrol stops. Avoid moves marked !')
 $('#keys').textContent=T('Frecce o tocco sui nodi vicini. Spazio per aspettare. Ogni mossa fa avanzare il personale di un tratto.','Use arrows or tap adjacent nodes. Space waits. Staff advance once per move.')
 $('#card').textContent=T('Cartella clinica','Patient chart')+'   /   *30 · '+(s.done===-1?10:s.branch)
 $('#line').textContent=dialogues[italian?0:1][s.done===-1?10:s.branch].join('\n')
 $('form').hidden=!!cfg;$('label').textContent=T('Pellicola','Reel')
 for(const [id,a,b] of [['new','Inizia','Start'],['save','Salva','Save'],['load','Carica','Load'],['stay','Resta in reparto','Stay in bed']])$('#'+id).textContent=T(a,b)
 $('#stay').hidden=!cfg||!!s.done
 draw(performance.now())
}
function move(d){
 const old={...s}
 if(!wardStep(s,s.pos+d))return
 previous=s.notice==='caught'?null:old;stamp=performance.now();historyMoves.push(d);$('#notice').textContent='';update()
}
for(const [id,d] of Object.entries(controls))$('#'+id).onclick=()=>move(d)
onkeydown=e=>{
 if(e.target.tagName==='INPUT'||e.ctrlKey||e.altKey||e.metaKey)return
 const d={ArrowUp:-3,ArrowRight:1,ArrowDown:3,ArrowLeft:-1,Space:0}[e.code]
 if(d!=null&&!s.done){e.preventDefault();if(!e.repeat)move(d)}
}
canvas.onclick=e=>{
 const b=canvas.getBoundingClientRect()
 for(const i of wardMoves(s)){
  const [x,y]=point(i)
  if(Math.hypot((e.clientX-b.left)*768/b.width-x,(e.clientY-b.top)*480/b.height-y)<50)return move(i-s.pos)
 }
}
$('#lang').onclick=()=>{italian=!italian;update()}
$('#motion').onclick=()=>{moving=!moving;update()}
function back(result){parent.finishWard(window,result,italian,moving)}
$('#stay').onclick=()=>back(-1)
function reset(seed){s=start(seed);historyMoves=[];previous=null;$('input').value=seed;$('#notice').textContent='';update()}
$('#finish').onclick=()=>cfg?back(s.done):reset(s.seed)
$('form').onsubmit=e=>{e.preventDefault();reset(Number($('input').value))}
$('#save').onclick=()=>{
 try{localStorage.setItem(slot,JSON.stringify({seed:s.seed,moves:historyMoves,run:cfg?.run}));$('#notice').textContent=T('Salvato.','Saved.')}catch{$('#notice').textContent=T('Memoria non disponibile.','Storage unavailable.')}
}
$('#load').onclick=()=>{
 try{
  const a=JSON.parse(localStorage.getItem(slot))
  if(a.run!==cfg?.run||!Number.isInteger(a.seed)||a.seed<0||a.seed>999999||!Array.isArray(a.moves)||(cfg&&a.seed!==cfg.seed))throw Error()
  const restored=start(a.seed)
  for(const d of a.moves)if(!Number.isInteger(d)||!wardStep(restored,restored.pos+d))throw Error()
  s=restored;previous=null;historyMoves=a.moves;$('input').value=s.seed;update();$('#notice').textContent=T('Partita caricata.','Game loaded.')
 }catch{$('#notice').textContent=T('Nessuna partita compatibile.','No compatible save.')}
}
reset(s.seed)
function animate(now){if(moving&&!document.hidden)draw(now);requestAnimationFrame(animate)}
requestAnimationFrame(animate)
