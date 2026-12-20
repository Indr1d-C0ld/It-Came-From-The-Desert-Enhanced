const cfg=window.boutConfig,slot=cfg?.neptune?'neptune-bout-v1':cfg?'blades-run-v1':'blades-free-v1'
let it=cfg?.it??true,audio=cfg?.audio??false,s=bout(cfg?.seed??195707),clock=0,animation=null,paused=false,timed=false,left=70,report=''
const T=(a,b)=>it?a:b
const fx=Object.fromEntries(Object.entries(effects).map(([k,v])=>[k,new Audio('data:audio/wav;base64,'+v)]))
function play(k){if(audio){fx[k].currentTime=0;fx[k].volume=.34;fx[k].play().catch(()=>{})}}
const buttons=[...document.querySelectorAll('[data-m]')]
function show(){
 document.documentElement.lang=T('it','en')
 document.title=$('h1').textContent=T('Lame al drive-in','Drive-in Blades')
 const foe=cfg?.neptune?'Billy Bob':s.ice?'Ice':T('Rivale','Rival')
 $('#opponent').setAttribute('aria-label',T('Avversario','Opponent'))
 $('#opponent option:last-child').textContent=T('Rivale','Rival')
 $('#brand').textContent='SEGNALE 57   /   '+String(s.seed).padStart(6,'0')
 $('#sound').textContent=T('Audio ','Sound ')+(audio?'ON':'OFF')
 $('#lang').textContent=T('English','Italiano')
 $('#pause').disabled=!!s.done
 $('#pause').textContent=paused?T('Riprendi','Resume'):T('Pausa','Pause')
 $('#us').textContent=T('Doc ','Doc ')+s.health[0]+'/9'
 $('#them').textContent=foe+' '+s.health[1]+'/9'
 $('#round').textContent=T('Scambio ','Exchange ')+Math.min(s.round+1,18)+'/18'
 $('#mode').textContent=timed?T('A tempo','Timed'):T('A turni','Turn-based')
 $('#energy').textContent=T('Fiato ','Stamina ')+('◆'.repeat(s.energy)+'◇'.repeat(3-s.energy))
 $('#bar').style.width=(timed?left/70*100:100)+'%'
 const moves=T(['Guardia','Schivata','Parata','Schivata','Affondo','Fendente','Finta'],['Guard','Dodge','Block','Dodge','Thrust','Slash','Feint'])
 buttons.forEach((b,j)=>{
  const m=+b.dataset.m
  b.textContent=(j+1)+' · '+moves[m]+(m===4?' −2':m===5?' −1':'')
  b.disabled=paused||!!animation||!canPlay(s,m)
 })
 $('#report').textContent=paused?T('In pausa.','Paused.'):report?report[it?0:1]:T('Tu sei in basso, fra i fari. Scegli la tua mossa.','You are at the bottom, between the headlights. Pick a move.')
 $('#label').textContent=foe.toUpperCase()+'   /   '+T('BEVERLY’S · NOTTE','BEVERLY’S · NIGHT')
 const v=animation?.foe??intent(s)
 $('h2').textContent=s.done&&!animation?T({'1':'Hai vinto','-1':'Al tappeto','2':'Parità'},{'1':'You won','-1':'Down for the count','2':'Draw'})[s.done]:s.opening&&!animation?T('Guardia aperta','Guard down'):foe+' · '+moves[v]
 $('#story').textContent=s.done&&!animation?T({'1':'Ice lascia cadere la lama. «Il prossimo spettacolo lo offro io, Doc.»','-1':'I fari diventano due macchie bianche. Qualcuno chiama il Melville.','2':'La proiezione finisce. La folla vi separa.'},{'1':'Ice drops the blade. “Next show’s on me, Doc.”','-1':'The headlights blur into white. Someone calls Melville.','2':'The show ends. The crowd pulls you apart.'})[s.done]:animation?T('Le ombre si incrociano.','The shadows cross.'):T([
  'È scoperto. Se hai fiato, puoi attaccare.','Si sposta di lato. Il fendente può raggiungerlo.','Alza la guardia. L’affondo supera la parata.','Si sposta di lato. Il fendente può raggiungerlo.','Avanza in linea retta. Schiva per guadagnare un contrattacco.','La lama descrive un arco. Para per guadagnare un contrattacco.','Sta fingendo. Puoi attaccare o riprendere fiato.'],[
  'He is exposed. Attack if you have stamina.','He steps aside. A slash can reach him.','His guard is up. A thrust beats the block.','He steps aside. A slash can reach him.','He moves straight in. Dodge to open a counter.','The blade swings in an arc. Block to open a counter.','A feint. Attack or catch your breath.'])[v]
 $('#go').hidden=!s.done||!!animation
 $('#go').textContent=cfg?T('Torna alla campagna','Return to campaign'):T('Rivincita','Rematch')
 $('#clock').hidden=!!s.done
 $('#clock').textContent=timed?T('Passa ai turni','Turn-based mode'):T('Gioca a tempo · 2,8 s','Timed mode · 2.8 s')
 $('#clock').disabled=!!animation||paused
 $('#rules').textContent=T('L’affondo toglie 3 punti, il fendente 1. Difenderti restituisce fiato. Se anticipi la mossa giusta, il rivale resta scoperto. Vince chi ha più punti dopo 18 scambi o manda a zero il rivale.','A thrust costs your rival 3 points, a slash 1. Defending restores stamina. A successful defense leaves your rival exposed. Lead after 18 exchanges or bring your rival to zero.')
 $('#keys').textContent=T('Tasti 1–4 o pulsanti. P per la pausa.','Keys 1–4 or buttons. P pauses.')+(cfg?T(' Ritirarti costa la mattina.',' Withdrawing costs the morning.'):'')
 if(!s.ice&&s.done===1&&!animation)$('#story').textContent=T('Il rivale si arrende. Dalle auto parte un coro di clacson.','Your rival gives up. Car horns echo across the lot.')
 if(cfg?.neptune){
  document.title=$('h1').textContent=T('La lama di Billy Bob','Billy Bob’s Blade')
  $('#label').textContent='BILLY BOB   /   '+T('NETTUNO','NEPTUNE')
  $('#keys').textContent=T('Tasti 1–4 o pulsanti. Ritirandoti dovrai cercare Jackie domani.','Keys 1–4 or buttons. Withdraw and you must look for Jackie tomorrow.')
  $('#go').textContent=T('Continua','Continue')
  if(s.done&&!animation)$('#story').textContent=s.done===1?T('Billy Bob lascia cadere la lama.','Billy Bob drops his knife.'):s.done===-1?T('Senti una risata. Poi il buio.','You hear laughter. Then darkness.'):T('Ti sganci e corri verso la strada.','You break away and run for the road.')
 }
 $('form').hidden=!!cfg;$('label').textContent=T('Pellicola','Reel')
 for(const [id,a,b] of [['new','Inizia','Start'],['save','Salva','Save'],['load','Carica','Load'],['leave','Ritirati','Withdraw']])$('#'+id).textContent=T(a,b)
 $('#leave').hidden=!cfg||!!s.done;$('#leave').disabled=!!animation;$('#save').disabled=!!animation;$('#load').disabled=!!animation
 paint()
}
function choose(m){
 if(paused||animation||!canPlay(s,m))return
 animation={...exchange(s,m),age:0};left=70
 if(cfg?.neptune&&!cfg.moving){complete();return}
 report=[m?'Mossa in corso…':'Troppo tardi!',m?'Move in progress…':'Too late!']
 $('#notice').textContent=''
 show()
}
function complete(){
 const a=animation
 report=a.lost?['Colpito. Vita −'+a.lost,'Hit. Health −'+a.lost]:a.dealt?['A segno! Danni inflitti — '+a.dealt,'Hit! Damage dealt — '+a.dealt]:a.avoided?['Difesa riuscita. Ora tocca a te!','Defense successful. Your turn!']:a.blocked?['Ha evitato il colpo.','He avoided the hit.']:['Riprendi fiato.','You catch your breath.']
 animation=null;show()
}
function reset(seed,ice=true){s=bout(seed,ice);$('#opponent').value=ice?'ice':'other';$('input').value=seed;left=70;paused=false;animation=null;report='';$('#notice').textContent='';show()}
buttons.forEach(b=>b.onclick=()=>choose(+b.dataset.m))
$('#lang').onclick=()=>{it=!it;show()}
$('#sound').onclick=()=>{audio=!audio;play('click');show()}
$('#pause').onclick=()=>{paused=!paused;show()}
$('#clock').onclick=()=>{timed=!timed;left=70;show()}
$('#go').onclick=()=>cfg?parent.finishBout(window,s.done,it,audio):reset(s.seed,s.ice)
$('#leave').onclick=()=>parent.finishBout(window,2,it,audio)
$('form').onsubmit=e=>{e.preventDefault();reset(Number($('input').value),$('#opponent').value==='ice')}
onkeydown=e=>{
 if(e.target.tagName==='INPUT'||e.ctrlKey||e.altKey||e.metaKey||e.repeat)return
 if(['1','2','3','4'].includes(e.key))buttons[+e.key-1].click()
 if(e.code==='KeyP'||e.code==='Escape')$('#pause').click()
}
onblur=()=>{if(!s.done&&timed&&!paused)$('#pause').click()}
document.onvisibilitychange=()=>{if(document.hidden)onblur()}
$('#save').onclick=()=>{
 try{localStorage.setItem(slot,JSON.stringify({seed:s.seed,ice:s.ice,log:s.log,run:cfg?.run,timed,left}));$('#notice').textContent=T('Salvataggio completato.','Saved.')}
 catch{$('#notice').textContent=T('Memoria non disponibile.','Storage unavailable.')}
}
$('#load').onclick=()=>{
 try{
  const a=JSON.parse(localStorage.getItem(slot))
  if(a.run!==cfg?.run||!Number.isInteger(a.seed)||a.seed<0||a.seed>999999||!Array.isArray(a.log)||a.log.length>18||(cfg&&cfg.seed!==a.seed)||!Number.isInteger(a.left)||a.left<1||a.left>70)throw Error()
  const z=bout(a.seed,cfg?!cfg.neptune:a.ice!==false)
  for(const m of a.log)if(!exchange(z,m))throw Error()
  s=z;$('#opponent').value=s.ice?'ice':'other';timed=!!a.timed;left=a.left;paused=timed&&!s.done;report='';$('input').value=s.seed;show()
  $('#notice').textContent=T('Duello caricato.','Duel loaded.')
 }catch{$('#notice').textContent=T('Nessun salvataggio compatibile.','No compatible save.')}
}
let prev=0
function animate(now){
 if(!paused&&now-prev>=40&&!document.hidden){
  prev=now-(now-prev)%40;if(!cfg?.neptune||cfg.moving)clock++
  if(animation){
   if(++animation.age===animation.contact)play(animation.lost||animation.dealt?'stab1':animation.avoided||animation.blocked?'compair':'wooosh')
   if(animation.age>=12)complete()
  }else if(!s.done&&timed){
   if(--left<=0)choose(0)
   $('#bar').style.width=left/70*100+'%'
  }
  paint()
 }
 requestAnimationFrame(animate)
}
reset(s.seed,!cfg?.neptune);requestAnimationFrame(animate)
