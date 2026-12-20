function pause(on){if(!game.done){paused=on;keysHeld.clear();update()}}
function dispatch(action){
 if(paused||game.done)return
 if(action==='guide'){
  if(game.route.length){game.route=[];game.message='stop'}else follow(game)
 }else if(action==='fire'){if(game.fuel&&!game.cool)soundEffect('wooosh');ignite(game)}
 else if(action==='use'&&near(game)){interact(game);soundEffect(game.done?'exp':'elbell')}
 update();render()
}
$('#pause').onclick=()=>pause(!paused)
$('#audio').onclick=()=>{audioOn=!audioOn;language();soundEffect('click')}
$('#lang').onclick=()=>{italian=!italian;language()}
$('#sos').onclick=()=>{if(!paused&&game.signal!=null){switchGoal(game);update();render()}}
$('#guide').onclick=()=>dispatch('guide')
if(typeof meteredFuel!=='undefined')$('#mode').onclick=()=>{game.short=!game.short;update()}
$('#flare').onclick=()=>dispatch('fire')
$('#use').onclick=()=>dispatch('use')
function sendResult(result){if(embedded)parent.finishExpedition(window,result,italian,audioOn,game.flags)}
$('#exit').onclick=()=>sendResult(0)
$('#action').onclick=()=>{
 if(!game.done)return pause(false)
 if(embedded)return sendResult(game.done)
 restart(game.seed)
}
function restart(seed){game=start(seed,game.bonus);paused=false;keysHeld.clear();language();render()}
$('form').onsubmit=e=>{e.preventDefault();restart(Number($('#seed').value))}
function save(){
 try{localStorage.setItem(slot+(embedded?'-campaign':''),JSON.stringify({game,run:config.run}));text('#notice',T('Salvataggio locale completato.','Saved in this browser.'))}
 catch{text('#notice',T('Memoria locale non disponibile.','Local storage unavailable.'))}
}
$('#save').onclick=save
$('#load').onclick=()=>{
 try{
  const {game:s,run}=JSON.parse(localStorage.getItem(slot+(embedded?'-campaign':'')))
  if(!s||!Number.isInteger(s.seed)||s.seed<0||s.seed>999999||s.done||![0,1].includes(s.floor)||JSON.stringify(s.plan)!==JSON.stringify(config.plan)||(config.plan?.route||routeFor(s.seed))[s.floor]!==s.index||!caves[s.index].open[s.pos]||run!==config.run||!['trail','ants','pickups','route'].every(k=>Array.isArray(s[k])))throw Error()
  game=s;paused=true;keysHeld.clear();language();render();text('#notice',T('Partita caricata.','Game loaded.'))
 }catch{text('#notice',T('Nessun salvataggio compatibile.','No compatible save.'))}
}
const directions={ArrowUp:0,KeyW:0,ArrowRight:1,KeyD:1,ArrowDown:2,KeyS:2,ArrowLeft:3,KeyA:3}
onkeydown=e=>{
 if(e.target.tagName==='INPUT'||e.ctrlKey||e.altKey||e.metaKey)return
 if(e.code==='KeyF'&&!e.repeat&&typeof meteredFuel!=='undefined'){$('#mode').click();return}
 if(e.code in directions){e.preventDefault();keysHeld.add(e.code);return}
 if(e.code==='KeyR'&&game.signal!=null){if(!e.repeat)$('#sos').click();return}
 if(['Space','KeyE','KeyP','KeyG','Escape'].includes(e.code)){
  e.preventDefault();if(e.repeat)return
  if(e.code==='KeyP'||e.code==='Escape')pause(!paused)
  else dispatch(e.code==='Space'?'fire':e.code==='KeyE'?'use':'guide')
 }
}
onkeyup=e=>keysHeld.delete(e.code)
onblur=()=>{keysHeld.clear();if(game.armed||game.route.length||game.ants.some(a=>a.awake))pause(true)}
document.addEventListener('visibilitychange',()=>{if(document.hidden)pause(true)})
function select(e){
 if(paused||game.done)return
 const c=e.currentTarget,b=c.getBoundingClientRect(),rx=(e.clientX-b.left)/b.width,ry=(e.clientY-b.top)/b.height
 const x=c===radar?rx*1600:ox+320*rx,y=c===radar?ry*999:oy+200*ry
 const m=caves[game.index];let best=Infinity,j=-1
 for(let v=Math.max(0,Math.floor(y/3)-16);v<Math.min(H,Math.floor(y/3)+17);v++)for(let u=Math.max(0,Math.floor(x/4)-12);u<Math.min(W,Math.floor(x/4)+13);u++){
  const i=v*W+u,err=(X(i)-x)**2+(Y(i)-y)**2
  if(m.open[i]&&err<best){best=err;j=i}
 }
 if(j>=0){follow(game,j);update();render()}
}
world.onclick=radar.onclick=select
let previous=0
function animate(now){
 if(!paused&&!game.done&&now-previous>=40){
  previous=now-(now-previous)%40
  const key=[...keysHeld].at(-1),old=game.message
  step(game,key?directions[key]:-1)
  if(game.message==='alert'&&old!=='alert')soundEffect('ants')
  if(game.done){soundEffect('exp');$('#exit').hidden=true}
  else if(game.armed&&game.clock%Math.max(5,25-Math.floor((2400+game.bonus*150-game.clock)/300)*3)===0)soundEffect('click')
  render();update()
 }
 requestAnimationFrame(animate)
}
language();render();requestAnimationFrame(animate)
