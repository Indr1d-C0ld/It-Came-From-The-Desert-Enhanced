const $=q=>document.querySelector(q),T=(a,b)=>italian?a:b
const config=window.expedition||{},embedded=!!window.expedition
let italian=config.it??true,audioOn=config.audio??false,game=start(config.seed??195707,config.bonus||0,config.support,config.cans,config.plan),paused=false
const slot='under-57-v1',keysHeld=new Set()
function soundEffect(k){if(audioOn){const a=new Audio('data:audio/wav;base64,'+sounds[k]);a.volume=.27;a.play().catch(()=>{})}}
function text(e,t){if($(e).textContent!==t)$(e).textContent=t}
function update(){
 $("#exit").hidden=!embedded||!!game.done
 const s=game
 text('#level',T('Livello ','Level ')+(s.floor+1)+' / 2')
 if(s.plan)text('#level',T('Livello ','Level ')+(s.floor+1)+(s.plan.surveyed[s.floor]?T(' • Radar esteso',' • Wide radar'):''))
 text('#life',T('Vita ','Health ')+s.hp)
 if(typeof meteredFuel!=='undefined'){
  text('#fuel',T('Serbatoio ','Tank ')+Math.round(s.fuel*50))
  const short=s.short||s.fuel===0.5
  text('#mode',short?T('Breve −25','Short −25'):T('Lungo −50','Long −50'))
  $('#mode').disabled=paused||!!s.done||s.fuel<1
  $('#mode').setAttribute('aria-pressed',String(short))
  $('#fuel').style.color=s.fuel<0.8?'#ff8c63':'#ffe6ac'
 }else text('#fuel',T('Fuoco ','Fuel ')+s.fuel)
 text('#alarm',s.armed?(Math.max(0,s.clock)/25).toFixed(1)+' s':T('Carica pronta','Charge ready'))
 text('#distance',caves[s.index].name.slice(0,4).toUpperCase())
 text('#goal',s.armed?T('Raggiungi il pozzo','Reach the shaft'):s.floor?T('Trova la regina','Find the queen'):T('Scendi nella tana','Descend into the nest'))
 text('#mission',s.armed?T('Torna al pozzo d’ingresso e premi Risali prima dello scoppio.','Return to the entry shaft and press Ascend before the blast.'):s.floor?T('Raggiungi la camera della regina. Attiva la carica e torna indietro.','Enter the queen’s chamber. Arm the charge and get back out.'):T('Il quadrato dorato indica la discesa. I kit verdi ripristinano vita e combustibile.','Gold marks the way down. Green kits restore health and fuel.'))
 text('#guide',s.route.length?T('Fermati','Stop'):T('Segui pista','Follow trail'))
 text('#use',s.armed?T('Risali','Ascend'):s.floor?T('Innesca','Arm'):T('Scendi','Descend'))
 $('#use').disabled=!near(s)||paused||!!s.done
 $('#guide').disabled=paused||!!s.done
 $('#flare').disabled=paused||!!s.done||!s.fuel
 $('#save').disabled=!!s.done
 const msg={
 saved:T('Il minatore è al sicuro. Hai recuperato il suo combustibile.','The miner is safe. You recovered his fuel.'),
 radio:T('Trasmettitore attivo. Metà delle inseguitrici seguirà il segnale.','Transmitter live. Half the pursuers will follow the signal.'),
 begin:T('Scegli una meta sulla carta o premi Segui pista.','Pick a spot on the map or press Follow trail.'),
 walk:T('In marcia. La guida si ferma a contatto col nemico.','Moving. Guidance stops on enemy contact.'),
 stop:T('Fermo. Indica una meta o segui la pista.','Stopped. Pick a destination or follow the trail.'),
 alert:T('Formica a tiro! Premi Fuoco o la barra spaziatrice.','Ant in range! Press Flame or the space bar.'),
 clear:T('Passaggio libero. Riprendi la pista.','Clear. Resume the trail.'),
 hit:T('Colpito!','Hit!'),hurt:T('Morso! Cerca un kit di soccorso.','Bitten! Find a supply kit.'),
 empty:T('Serbatoio vuoto. Cerca un kit verde.','Tank empty. Find a green kit.'),
 miss:T('Fuori portata. Aspetta il segnale di attacco.','Out of range. Wait for the attack signal.'),
 ready:T('Obiettivo raggiunto. Usa il pulsante arancione o premi E.','Destination reached. Use the orange button or press E.'),
 escape:T('Carica innescata. Torna al pozzo!','Charge armed. Back to the shaft!'),
 kit:T('Rifornimento. Quattro getti in più e cure sul posto.','Supplies. Four extra bursts and first aid.')
 }
 text('#message',s.message==='alert'?msg.alert:near(s)?msg.ready:msg[s.message]||'')
 $('#pauseScreen').hidden=!paused&&!s.done
 $('#pause').disabled=!!s.done
 text('#pause',paused?T('Riprendi','Resume'):T('Pausa','Pause'))
 if(paused||s.done){
  text('#pauseScreen h2',!s.done?T('Pausa','Paused'):s.done===1?T('La terra si richiude','The earth seals shut'):s.done===-1?T('Travolto dallo sciame','Overrun by the swarm'):T('Tempo scaduto','Time’s up'))
  text('#pauseScreen p',!s.done?T('Il conto alla rovescia è fermo.','The countdown is stopped.'):s.done===1?T('Il pozzo crolla alle tue spalle. Per un istante la valle tace.','The shaft collapses behind you. For a moment the valley falls silent.'):T('Nessuna risposta dal sottosuolo.','No reply from below.'))
  text('#action',!s.done?T('Riprendi','Resume'):embedded?T('Torna alla campagna','Return to campaign'):T('Riprova','Try again'))
 }
 if(s.signal!=null)echoPanel(s)
}
function language(){
 document.documentElement.lang=T('it','en');document.title=T('Sottoterra','Underground')
 text('#brand','SEGNALE 57   /   '+String(game.seed).padStart(6,'0'))
 text('h1',document.title);text('#lang',T('English','Italiano'))
 text('#audio',T('Audio ','Sound ')+(audioOn?'ON':'OFF'))
 text('#head',T('Rilievo','Survey'));text('#legend',T('Tu • turchese    Meta • oro    + Kit','You • teal    Goal • gold    + Kit'))
 text('#keys',T('Frecce o WASD per muoverti. Spazio spara verso il nemico più vicino. E interagisce. P mette in pausa. Puoi anche toccare la scena.','Arrows or WASD to move. Space fires at the nearest enemy. E interacts. P pauses. You can also tap the scene.'))
 if(typeof meteredFuel!=='undefined')$('#keys').textContent+=T(' F alterna getto breve (25) e lungo (50).',' F switches between short (25) and long (50) bursts.')
 text('#flare',T('Fuoco','Flame'));text('#save',T('Salva','Save'));text('#load',T('Carica','Load'));text('#new',T('Ricomincia','Restart'));text('label',T('Pellicola ','Reel '))
 text('#exit',T('Ritirati','Withdraw'));text('#notice','')
 $('#seed').value=game.seed
 $('form').hidden=embedded;$('#exit').hidden=!embedded||!!game.done
 update()
}
