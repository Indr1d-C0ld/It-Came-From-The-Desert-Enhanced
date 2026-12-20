const $=q=>document.querySelector(q),cfg=window.iceConfig,T=(a,b)=>it?a:b
let it=cfg?.it??true,audio=cfg?.audio??false,r=raceStart(cfg?.seed??195707,cfg?.round??0)
let running=false,paused=false,prev=0,held=0,braking=false,lag=0
let engine,volume,motors=[],tap=0
function ignition(){
 if(!audio||!window.AudioContext)return
 if(!engine){
  engine=new AudioContext()
  volume=engine.createGain();volume.gain.value=0;volume.connect(engine.destination)
  const filter=engine.createBiquadFilter();filter.frequency.value=330;filter.connect(volume)
  for(const type of ['sawtooth','triangle']){
   const motor=engine.createOscillator();motor.type=type;motor.connect(filter);motor.start();motors.push(motor)
  }
 }
 engine.resume().catch(()=>{})
}
function rev(){
 if(!engine)return
 const active=audio&&running&&!paused&&!r.outcome
 const now=engine.currentTime,ratio=r.tick/r.limit
 volume.gain.setTargetAtTime(active?.065:0,now,.04)
 const hz=47+ratio*41+(ratio*3%1)*14+Math.sin(r.tick*.52)*1.3
 motors.forEach((m,i)=>m.frequency.setTargetAtTime(hz*(i?2.03:1),now,.035))
}
const effects={}
for(const [k,v] of Object.entries(iceSounds))effects[k]=new Audio('data:audio/wav;base64,'+v)
function play(k){if(audio&&effects[k]){effects[k].currentTime=0;effects[k].volume=.32;effects[k].play().catch(()=>{})}}
function meter(){
 rev()
 const [lo,hi]=iceData.bounds[r.round]
 $('#zone').style.left=lo/3.63+'%';$('#zone').style.width=(hi-lo)/3.63+'%'
 $('#needle').style.left='calc('+r.x/3.63+'% - 2px)'
 const aligned=r.x>lo&&r.x<hi
 $('#align').textContent=aligned?T('IN LINEA','IN LINE'):r.x<=lo?T('STERZA A DESTRA →','STEER RIGHT →'):T('← STERZA A SINISTRA','← STEER LEFT')
 if(r.outcome)$('#align').textContent=T(['','STRADA LIBERA','FRENATA','IMPATTO'],['','ROAD CLEAR','BRAKING','COLLISION'])[r.outcome]
 $('#timer').textContent=r.outcome?'—':((r.limit-r.tick)/25).toFixed(1)+' s'
 $('#brake').disabled=!running||paused||r.stage<3||!!r.outcome
}
function draw(){
 document.documentElement.lang=T('it','en')
 document.title=$('h1').textContent=T('Polvere e cromo','Dust and Chrome')
 $('#brand').textContent='SEGNALE 57   /   '+String(r.seed).padStart(6,'0')
 $('#day').textContent=T('SFIDA ','DUEL ')+(r.round+1)+' / 6'
 $('#sound').textContent=T('Audio ','Sound ')+(audio?'ON':'OFF')
 $('#lang').textContent=T('English','Italiano')
 $('#pause').disabled=!running||!!r.outcome
 $('#pause').textContent=paused?T('Riprendi','Resume'):T('Pausa','Pause')
 const i=it?0:1
 $('h2').textContent=T(['La sfida di Ice','Ice ha sterzato','Hai ceduto','Impatto'],['Ice’s challenge','Ice swerved','You yielded','Collision'])[r.outcome]
 $('#story').textContent=r.outcome?messages[r.outcome-1][i]:T('Una voce gracchia dalla radio. «Sei ancora lì, Doc?» Un’auto azzurra spunta dalla polvere. Sta venendo verso di te.','The radio crackles. “Still there, Doc?” A blue car breaks through the dust, heading straight for you.')
 $('#brief').textContent=r.outcome?(cfg?T('Rientra nella campagna per vedere le conseguenze.','Return to the campaign to see the consequences.'):T('A ogni vittoria si restringe la fascia verde.','Each victory narrows the green band.')):T('Tieni la lancetta nella fascia verde allo scadere del tempo. Il vento spinge di lato. Se sei fuori linea rischi lo schianto.','Keep the needle in the green band when time runs out. The wind pushes you sideways. Miss the band and you crash.')
 $('#keys').textContent=T('Frecce o A/D per sterzare. Spazio per cedere prima degli ultimi istanti. P per la pausa.','Arrows or A/D to steer. Space yields before the final moments. P pauses.')
 $('#left').textContent=T('◀ Sinistra','◀ Left');$('#right').textContent=T('Destra ▶','Right ▶');$('#brake').textContent=T('Frena','Brake')
 $('#left').disabled=$('#right').disabled=!running||paused||!!r.outcome
 $('#go').hidden=running&&!paused
 $('#go').textContent=paused?T('Riprendi','Resume'):!r.outcome?T('Parti','Start'):cfg?T('Torna alla campagna','Return to campaign'):r.outcome===1?(r.round===5?T('Nuova serie','New series'):T('Sfida successiva','Next duel')):T('Riprova','Retry')
 $('form').hidden=!!cfg||running
 $('label').textContent=T('Pellicola','Reel');$('input').value=r.seed;$('#new').textContent=T('Ricomincia','Restart')
 $('#route').textContent=cfg?cfg.route[i]:T('Giorno ','Day ')+Object.keys(iceData.zones)[r.round]
 meter();driveFrame(r)
}
function steer(d){
 if(d)tap=d
 held=d
 for(const [id,n] of [['left',-1],['right',1]])$('#'+id).classList.toggle('held',n===d)
}
function pause(){
 if(!running||r.outcome)return
 paused=!paused;tap=0;prev=performance.now();steer(0);braking=false;draw()
}
$('#pause').onclick=pause
$('#lang').onclick=()=>{it=!it;draw()}
$('#sound').onclick=()=>{audio=!audio;ignition();if(!audio)for(const e of Object.values(effects))e.pause();play('click');draw()}
$('#go').onclick=()=>{
 if(paused)return pause()
 if(r.outcome&&cfg)return parent.finishIce(window,r.outcome,it,audio)
 if(r.outcome)r=raceStart(r.seed,r.outcome===1?(r.round+1)%6:r.round)
 prev=performance.now();lag=0;tap=0;steer(0);ignition();running=true;braking=false;play('click');draw()
}
$('form').onsubmit=e=>{e.preventDefault();if(!running){r=raceStart(Number($('input').value),0);draw()}}
function brake(){if(running&&!paused&&r.stage>=3)braking=true}
$('#brake').onclick=brake
for(const [id,d] of [['left',-1],['right',1]]){
 const b=$('#'+id)
 b.onpointerdown=e=>{if(!b.disabled){b.setPointerCapture(e.pointerId);steer(d)}}
 b.onlostpointercapture=()=>{if(held===d)steer(0)}
}
const arrows={ArrowLeft:-1,ArrowRight:1,KeyA:-1,KeyD:1}
onkeydown=e=>{
 if(e.target.tagName==='INPUT'||e.altKey||e.ctrlKey||e.metaKey)return
 if(!running)return
 if(e.code in arrows||['Space','KeyP','Escape'].includes(e.code))e.preventDefault()
 if(e.repeat)return
 if(e.code==='KeyP'||e.code==='Escape')pause()
 else if(e.code==='Space')brake()
 else if(!paused&&arrows[e.code])steer(arrows[e.code])
}
onkeyup=e=>{if(arrows[e.code]===held)steer(0)}
onblur=()=>{if(running&&!paused)pause()}
document.onvisibilitychange=()=>{if(document.hidden)onblur()}
function frame(now){
 if(running&&!paused){
  lag+=Math.max(0,Math.min(150,now-prev));prev=now
  while(lag>=40&&running){
   lag-=40
   const old=r.outcome
   raceStep(r,held||tap,braking);tap=0
   if(!old&&r.outcome){play(r.outcome===3?'carcrash':'skid');steer(0);draw()}
   if(r.after>=32){running=false;draw()}
   else {meter();driveFrame(r)}
  }
 }
 requestAnimationFrame(frame)
}
draw();requestAnimationFrame(frame)
