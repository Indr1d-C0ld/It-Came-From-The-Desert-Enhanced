const $=q=>document.querySelector(q),T=(a,b)=>it?a:b
let it=true,sound=false,moving=!matchMedia('(prefers-reduced-motion: reduce)').matches
let state=startGame(195707),aiming=false,tries=3
const storageKey=typeof expeditionPage!=='undefined'?'under-campaign-v3':serial?'fifteen-reel-v2':'fifteen-reel-v1',namesCast=['Dusty','Louie','Ken','Biff','Wells']
function site(i){if(serial)return placeTable[i][it?"it":"en"];return T(['','Miniera 1','Miniera 2','Miniera 3','Miniera 4','Miniera 5','Fattoria','Fonderia','Pompa 1','Pompa 2','Pompa 3','Galleria','Vulcano','Cava','Aeroporto','Arsenale','','','Cantiere','','Municipio','Radio KBUG','Bar','','','Polizia','','','Casa','Centro nord','Centro sud','Centro ovest','Centro est','Drive-in','Relitto','Deserto'],['','Mine 1','Mine 2','Mine 3','Mine 4','Mine 5','Farm','Smelter','Pump 1','Pump 2','Pump 3','Tunnel','Volcano','Quarry','Airfield','Arsenal','','','Construction site','','Town Hall','KBUG Radio','Bar','','','Police','','','Home','North End','South End','West End','East End','Drive-in','Wreck','Desert'])[i]}
function area(i){return T(['Fattorie','Centro','Acquedotto'],['Farms','Town','Waterworks'])[i]}
function objective(a){return T(['Dov’è il nido?','Che frequenza stordisce la regina?','Quanto dura la pausa fra due sciami?'],['Where is the nest?','Which frequency stuns the queen?','How long is the gap between swarms?'])[a]}
function candidate(a,i){return [site(i+1),(540+20*i)+' kHz',(5+5*i)+' s'][a]}
const chapters=[
['La neve di luglio','Snow in July','Sul parabrezza cade cenere bianca. Il meteorite ha aperto cinque pozzi. Da uno sale un ronzio.','White ash falls on the windshield. The meteor opened five shafts. One of them hums.'],
['Un toro da mezza tonnellata','Half a Ton of Beef','Una corda tesa scompare in un buco. All’altro capo, fino a ieri, c’era il toro dei Turner.','A rope runs taut into a hole. Yesterday the Turners’ bull was at the other end.'],
['Il negativo','The Negative','Il fotografo giura che il mostro è una macchia sulla pellicola. La macchia ha sei zampe.','The photographer swears it’s a stain on the film. The stain has six legs.'],
['La campana','The Bell','La campana della chiesa vibra senza vento. I bambini contano i colpi. È un conto alla rovescia.','The church bell quivers in still air. The kids count the strokes. It’s a countdown.'],
['Cinque bocche','Five Mouths','La squadra aspetta un numero da scrivere sulle casse di dinamite. Stasera si decide il pozzo.','The crew needs a number to stencil on the dynamite crates. Tonight we pick a shaft.'],
['Banda morta','Dead Air','Il disco si ferma ma la musica continua. La regina usa i cavi del telefono.','The record stops. The music keeps playing. The queen is using the phone lines.'],
['Una voce di troppo','One Voice Too Many','Dal ricevitore esce la mia voce. Mi chiede di aprire la porta della centrale.','My voice comes out of the receiver. It asks me to open the exchange door.'],
['L’ultima fila','The Back Row','Al drive-in tutti i parabrezza vibrano tranne uno. Dentro c’è una radio ancora accesa.','Every windshield at the drive-in rattles except one. Inside, a radio is still on.'],
['La prova del sale','The Salt Test','Sul banco di Wells il sale disegna anelli concentrici. Uno dei toni fa scappare le operaie.','Salt forms rings on Wells’s bench. One tone sends the workers running.'],
['In diretta','On the Air','La valvola del trasmettitore reggerà un solo impulso. Alle nove di sera Dusty apre il canale.','The transmitter tube will survive one pulse. Dusty opens the channel at nine tonight.'],
['La muta','The Moult','Sulla statale ci sono cento corazze vuote. Quello che ne è uscito è più grosso di prima.','A hundred empty shells litter the highway. Whatever crawled out has grown.'],
['Il turno di notte','Night Shift','Le formiche si danno il cambio. Fra una pattuglia e l’altra il tunnel rimane vuoto.','The ants change shifts. Between patrols the tunnel stands empty.'],
['Il cronometro','The Stopwatch','Dal fondo del pozzo arriva il ticchettio di un orologio. Poi il silenzio. Poi un altro sciame.','A watch ticks at the bottom of the shaft. Then silence. Then another swarm.'],
['Un posto sul camion','Room for One','Sul camion dei profughi resta un posto. Tengo le chiavi. Se scendo nella tana, le lascerò sul sedile.','One seat left on the refugee truck. I pocket the keys. If I go below, I’ll leave them on the seat.'],
['Prima dell’alba','Before Dawn','La regina si prepara a volare. Abbiamo una notte per fermarla o portare via chi resta.','The queen is about to fly. We have one night to stop her or get the survivors out.']]
const endings=[
['Niente da segnalare','All Clear','La radio tace per cinque secondi. Poi, da tutti e tre i distretti, qualcuno risponde.','Five seconds of radio silence. Then all three districts call in.'],
['Il prezzo dell’alba','The Price of Dawn','Il pozzo crolla sulla regina. Alla festa in piazza ci sono troppe sedie vuote.','The shaft collapses on the queen. Too many chairs stand empty at the celebration.'],
['Sotto la sabbia','Under the Sand','Un errore nei calcoli. La luce del casco si spegne. Dal buio arriva il canto.','One error in the calculations. The headlamp dies. The song rises out of the dark.'],
['Il ponte aereo','The Airlift','Gli amici tengono la pista illuminata con i fari. L’ultimo volo decolla con la città in fiamme.','Friends light the runway with their headlights. The last plane takes off as the town burns.'],
['Nessun pilota','No Pilot','Ho un aereo e nessuno disposto a correre il rischio. La pista si apre sotto le ruote.','I have a plane and no one willing to take the risk. The runway splits under the wheels.'],
['La linea tiene','Holding the Line','All’alba la colonna militare attraversa la barricata. Il paese resiste. Sotto, qualcosa scava.','At dawn an army convoy rolls through the barricade. The town holds. Something digs below.'],
['L’ultimo caricatore','Last Magazine','L’ultimo colpo risuona fra le case. Poi la strada si riempie di antenne.','The last shot echoes down the block. Antennae fill the street.']]
function request(s){
 const d=shift(s),j=d.contact,n=namesCast[j]
 const asks=T([
  ['Mi hanno tagliato il cavo. Hai un saldatore?','Il nastro si è incastrato. Coprimi mentre salgo sul tetto.','Se riattiviamo il ponte radio, ci sentiranno oltre la valle.'],
  ['Una ruota è nella sabbia. Mi dai una spinta?','Il carburante è finito. Ho visto due taniche sotto la torre.','Se mi tieni la pista libera posso portare via i feriti.'],
  ['Ho due uomini alla cava. Mi serve un autista.','La pattuglia non risponde. Vieni con me?','Accompagnami al posto di blocco. I ragazzi hanno paura.'],
  ['Il generatore tossisce. Ho bisogno di una seconda mano.','C’è una batteria nel furgone, ma lì sotto qualcosa si muove.','Il motore gira! Aiutami a collegare i fari.'],
  ['Ho un campione vivo. Mi porti del ghiaccio?','La provetta si è incrinata. Metti i guanti e vieni qui.','Spostiamo i campioni prima che arrivi la regina.']
 ],[
  ['My line was cut. Got a soldering iron?','The tape jammed. Cover me while I get on the roof.','Fix the relay with me and they’ll hear us beyond the valley.'],
  ['One wheel is stuck in sand. Give me a push?','Out of fuel. I spotted two cans under the tower.','Keep the runway clear and I can fly the wounded out.'],
  ['Two men at the quarry. I need a driver.','The patrol went silent. Will you come along?','Ride with me to the roadblock. The boys are scared.'],
  ['The generator is coughing. I need another pair of hands.','There’s a battery in the van, but something’s moving under it.','Got it running! Help me hook up the lights.'],
  ['I have a live specimen. Can you bring some ice?','The tube cracked. Put on gloves and come here.','Help me move the samples before the queen gets here.']
 ])
 if(s.mask&4)return n+(s.trust[j]?T(' • «Ti devo un favore.»',' • “I owe you one.”'):T(' • «Siamo pari.»',' • “We’re even.”'))
 if(s.mask&64)return n+T(' • «Ti ho passato la pista.»',' • “I gave you the lead.”')
 if(s.hour>=d.deadline)return n+T(' • La linea è caduta.',' • The line went dead.')
 return n+' · '+(s.trust[j]?T('«Grazie per l’altra volta. ','“Thanks for last time. '):T('«','“'))+asks[j][chapter(s)]+T('» Prima delle ','” Before ')+d.deadline+':00'
}
function lineOf([day,h,k,i,j,v,w]){
 switch(k){
 case 'pact':case 'reply':return threadLog(state,i,k,j)
 case 'wreckTape':return T('Nastro consegnato a Wells. Referto domattina.','Tape delivered to Wells. Report tomorrow morning.')
 case 'town':return residents[i].name+' • '+townLine(i,state.town[i].diary[j])
 case 'neighbor':return residents[i].name+T(' interviene a ',' steps in at ')+site(j)
 case 'echo':return echoLog(state,i,j)
 case 'case':return caseLog(state,i,j)
 case 'ties':return tieNote(state.ties.notes[i])
 case 'colony':return colonyLog(i,j)
 case 'watch':return watchLog(i,j,v)
 case 'survey':return surveyLog(state,i,j,v)
 case 'fuel':return fuelLog(i,j)
 case 'road':return roadLog(i,j,v,w)
 case 'kbug':return kbugLog(i,j,v,w)
 case 'valley':return valleyLog(i,j,v,w)
 case 'rail':return railLog(i,j)
 case 'mine':return mineLog(i,j,v)
 case 'neptune':return neptuneLog(i,j)
 case 'generalAlert':return i?alertText[it?0:1]:T('Allarme generale. Pattuglie disponibili dalle 15.','General alert. Patrols available from 15:00.')
 case 'salvage':return salvageLog(i,j,v)
 case 'patrol':return T('Pattuglie ','Patrols ')+i+'/'+j+T(' • Danni −',' • Damage −')+v+(w?T(' • Carica +1',' • Charge +1'):'')
 case 'city':return cityLog(i,j)
 case 'files':return T('Wells • Nuovi referti ricevuti. Totale ','Wells • New reports received. Total ')+i+'/4'
 case 'wells':return wellsLog(i,j)
 case 'geez':return geezLog(i,j)
 case 'fire':return fireLog(i)
 case 'breach':return T('Sciame da ','Swarm from ')+area(i)+' → '+area(j)+T(' domani. In pericolo ',' tomorrow. At risk — ')+namesCast[v]
 case 'evac':return namesCast[i]+(j===100?T(' in salvo. Fiducia +1.',' rescued. Trust +1.'):T(' • Soccorso fallito.',' • Rescue failed.'))
 case 'overrun':return area(i)+T(' perde 1 per lo sciame.',' loses 1 to the swarm.')
 case 'flight':return flightLog(i)
 case 'front':return area(j)+' · '+frontLog(i)
 case 'blade':return duelLog(i)
 case 'survey':return surveyLog(state,i,j,v)
 case 'fuel':return fuelLog(i,j)
 case 'road':return site(j)+' → '+site(v)+' · '+roadLog(i)
 case 'ward':return wardLog(i)
 case 'cut':return reels[i][1][it?0:1]+(j?T(' · Contenuto',' · Contained'):T(' · Registrato',' · Recorded'))
 case 'clue':return (v<0?site(w):namesCast[v])+T(' • Da escludere — ',' • Ruled out — ')+candidate(i,j)
 case 'night':return area(i)+(j?T(' perde ',' loses ')+j:T(' al sicuro',' safe'))
 case 'guard':return T('Difesa di ','Defending ')+area(i)
 case 'shot':return T('Centro! Raid respinto.','Direct hit! Raid repelled.')
 case 'aid':return namesCast[i]+' · '+T(['Ho rimesso in onda la radio.','Abbiamo liberato la pista.','Ho scortato la pattuglia.','Ho recuperato il generatore.','I campioni sono al sicuro.'],['The station is on air again.','We cleared the runway.','I escorted the patrol.','I recovered the generator.','The samples are safe.'])[i]+T(' Fiducia ',' Trust ')+j
 case 'silence':return namesCast[i]+T(' aspettava aiuto. Fiducia −1.',' was waiting for help. Trust −1.')
 case 'repair':return area(i)+' +1'
 case 'battery':return T('Mine posate • ','Mines set • ')+area(i)
 case 'ammo':return T('Cariche disponibili ','Charges available ')+i
 case 'wait':return T('Aspetto.','I wait.')
 case 'verdict':return candidate(i,j)+(v?T(' • Confermato. Carica recuperata.',' • Confirmed. Charge recovered.'):T(' • Errore. Danni al distretto.',' • Wrong. District damaged.'))
 case 'finish':return endings[i][it?0:1]
 }
}
function note(msg){$('#status').textContent=msg}
function play(name){if(sound){const a=new Audio('data:audio/wav;base64,'+sounds[name]);a.volume=.3;a.play().catch(()=>note(T('Audio non disponibile','Audio unavailable')))}}
function currentPlace(s){
 if(typeof admitted==='function'&&admitted(s))return 30
 if(s.cuts&&interruption(s))return reels[reelIndex(s)][0]
 if(serial&&active(s))return [28,21,32,24,26][active(s).who]
 return aiming?(serial?[6,37,13]:[6,31,8])[shift(s).region]:s.place
}
function locationOf(s){const id=currentPlace(s);return serial?placeTable[id].bg:id}
function act(id){
 if(id===20&&state.phase===2&&typeof expeditionPage!=='undefined')return typeof surveyPanel==='function'?openSurvey():launchExpedition()
 if(!decide(state,id))return
 aiming=false
 play(id>=30?'elbell':id===8?'exp':id===1?'ants':id===6?'elbell':id>=10?'met':'click')
 note('');draw()
 if(innerWidth<761)$('figure').scrollIntoView()
}
function reset(seed){state=startGame(seed);aiming=false;$('#seed').value=seed;note('');draw()}
function draw(){
 const s=state,d=shift(s),a=chapter(s),i=it?0:1,over=s.phase===3,person=namesCast[d.contact],card=over?endings[ending(s)]:chapters[s.day]
 document.documentElement.lang=T('it','en');document.title=$('h1').textContent=T('Quindici giorni','Fifteen Days')
 $('#stamp').textContent=T('SEGNALE 57   /   LA CAMPAGNA','SIGNAL 57   /   THE CAMPAIGN')
 $('#lang').textContent=T('English','Italiano')
 $('#motion').textContent=moving?T('Ⅱ Pausa','Ⅱ Pause'):T('▶ Anima','▶ Motion')
 $('#sound').textContent=T('Audio ','Sound ')+(sound?'ON':'OFF')
 $('figcaption').textContent=site(currentPlace(s))+'   /   '+String(s.seed).padStart(6,'0')
 $('#time').textContent=T('Giorno ','Day ')+(s.day+1)+' / 15'
 $('#limit').textContent=String(s.hour).padStart(2,'0')+':00 • '+T('ATTO ','ACT ')+(a+1)
 $('#clock').innerHTML=Array.from({length:15},(_,j)=>'<i class="'+(j<s.day?'past':j===s.day?'now':'')+'"></i>').join('')
 $('#stats').replaceChildren(...s.blocks.map((n,j)=>{const e=document.createElement(n<=1?'b':'span');e.textContent=area(j)+' '+n+'/4';return e}))
 $('h2').textContent=card[i];$('#line').textContent=card[i+2]
 if(over){
  const friends=namesCast.filter((_,idx)=>s.trust[idx]>0)
  const lost=s.blocks.flatMap((v,j)=>v?[]:[area(j)])
  $('#line').textContent+=(friends.length?T(' Alla radio rispondono — ',' On the radio — ')+friends.join(', ')+'.':T(' Nessuno risponde alla radio.',' No one answers the radio.'))+(lost.length?T(' Distretti perduti — ',' Districts lost — ')+lost.join(', ')+'.':'')
 }
 $('#last').textContent=s.events.slice(-4).map(e=>lineOf(e)).join('  ·  ')
 $('#crew').replaceChildren(...namesCast.map((name,j)=>{
  const div=document.createElement('div'),c=document.createElement('canvas')
  div.className=d.contact===j?'active':s.trust[j]?'friend':''
  portrait(c,people[j]);div.append(c,name+' '+s.trust[j]);return div
 }))
 $('#case').textContent=objective(a)
 $('#intel').replaceChildren(...Array.from({length:5},(_,j)=>{let b=document.createElement('span');b.textContent=candidate(a,j);if(s.intel[a].includes(j))b.className='out';return b}))
 $('#solved').textContent=s.wins.map((ok,j)=>T('Atto ','Act ')+(j+1)+(ok?' ✓':' ×')).join('   ')
 $('#report').textContent=s.phase===0?T('Attacco alle 21 · ','Attack at 21:00 · ')+area(d.region)+(damage(s)?' −'+damage(s):' ✓')+' / '+T('Cariche ','Charges ')+s.ammo:over?T('FINE','THE END'):s.phase===1?T('Prova decisiva','Decisive test'):T('L’ultima scelta','Final decision')
 $('#brief').textContent=aiming?T('Colpisci la formica prima che finisca il caricatore.','Hit the ant before the magazine runs dry.'):s.phase===0?request(s)+T(' · Turni rimasti — ',' · Turns left — ')+(s.hour===9?2:1):s.phase===1?objective(a):over?T('Notti senza danni — ','Nights without damage — ')+s.guards+'/15':T('Scegli come affrontare la notte.','Choose how to face the night.')
 if(!s.phase&&!aiming&&!s.intel[a].includes(d.clue)&&schedule[s.day][d.site][s.hour]<0)$('#brief').textContent+=T(' • Pista alle 15 — ',' • Lead at 15:00 — ')+site(d.site)
 const labels=T(['Indaga','Presidia','Aiuta '+person,'Rifornisci','Ripara','Mina la strada','Chiama '+person,'Aspetta','Mira tu'],['Investigate','Guard','Help '+person,'Resupply','Repair','Mine the road','Call '+person,'Wait','Take aim'])
 const hints=[site(d.site),T('Blocca 1','Block 1'),T('Fiducia +1','Trust +1'),T('Carica +1','Charge +1'),area(s.blocks.indexOf(Math.min(...s.blocks)))+' +1',T('−1 carica · 0 h','−1 charge · free'),T('−1 fiducia · 0 h','−1 trust · free'),T('Passa turno','Skip turn'),T('Ferma il raid','Stop the raid')]
 $('nav').replaceChildren()
 function button(text,tag,fn,free=false){
  const b=document.createElement('button'),l=document.createElement('small');b.textContent=text;l.textContent=tag;b.append(l);b.onclick=fn
  if(free)b.className='free';$('nav').append(b)
 }
 if(!aiming&&!(typeof admitted==='function'&&admitted(s))&&!(serial&&active(s))&&!(s.cuts&&interruption(s)))for(const id of options(s)){
  if(id>=60)continue
  if(id<10)button(labels[id],hints[id],()=>{
   if(id!==8)return act(id)
   tries=3;aiming=true;draw();$('figure').scrollIntoView({block:'center'})
  },id===5||id===6)
  else if(id<20){
   if(!s.intel[a].includes(id-10))button(candidate(a,id-10),T('Conferma','Confirm'),()=>act(id))
  }else button(T(['Entra nel nido','Ponte aereo','Barricate'],['Enter the nest','Airlift','Barricades'])[id-20],T(['3 prove superate','2 alleati','2 distretti e 2 cariche'],['3 tests passed','2 allies','2 districts and 2 charges'])[id-20],()=>act(id))
 }
 if(over){button(T('Nuova pellicola','New reel'),'↻',newGame);button(T('Riprova','Replay'),'#'+s.seed,()=>reset(s.seed))}
 $('#aimbar').hidden=!aiming;$('#view').className=aiming?'aim':''
 $('#aimbar b').textContent=T('Tocca la formica o spara quando attraversa il mirino. Colpi — ','Tap the ant or shoot as it crosses the sights. Shots — ')+tries
 $('#fire').textContent=T('Spara [spazio]','Fire [space]');$('#auto').textContent=T('Presidia • blocca 1','Guard • block 1')
 $('#hint').textContent=s.phase===0?T('Indaga per eliminare una risposta. Difendi il distretto prima di sera. Le azioni verdi non consumano turni.','Investigate to eliminate an answer. Defend before dark. Green actions cost no time.'):s.phase===1?T('Una risposta sbagliata costa 2 punti al distretto sotto attacco.','A wrong answer costs the threatened district 2 points.'):T('Alleati con fiducia positiva — ','Allies with positive trust — ')+s.trust.filter(v=>v>0).length
 $('#help summary').textContent=T('Come si gioca','How to play')
 $('#help p').textContent=T('Due turni al giorno, alle 9 e alle 15. Ogni cinque giorni risolvi un enigma per esclusione. La quinta pista ripete la prima. Presidia riduce i danni di 1. Mira tu può fermare tutto il raid. Una carica ferma tutto l’attacco. Ripara ripristina il distretto più debole. Aiuta un contatto per guadagnarne la fiducia. Quando torna puoi spendere un punto per ottenere la pista del giorno. Se lo ignori perde un punto la sera. Un distretto a zero può essere riparato. Alla fine scegli una via d’uscita in base alle risorse rimaste.','Two turns a day, at 9 and 15. Solve a puzzle by elimination every five days. The fifth lead repeats the first. Guard blocks 1 damage. Take aim can stop the whole raid. One charge stops the whole attack. Repair restores the weakest district. Help contacts to earn trust. On their return spend a point to obtain the daily lead. Ignoring them costs a point at night. A district at zero can be repaired. Choose an exit based on remaining resources.')
 $('#log summary').textContent=T('Diario • ','Log • ')+s.events.length
 $('#log div').replaceChildren(...s.events.slice().reverse().map(e=>{let p=document.createElement('p');p.textContent=(e[0]+1)+' / '+(s.roads?roadClock(e[1]):e[1]+' h')+'   '+lineOf(e);return p}))
 $('footer label').textContent=T('Pellicola','Reel')
 for(const [id,x,y] of [['restart','Ricomincia','Restart'],['new','Nuova pellicola','New reel'],['save','Salva','Save'],['load','Carica','Load']])$('#'+id).textContent=T(x,y)
 if(serial)direct(s,button)
 if(typeof expeditionPage!=='undefined')expeditionLabel(s)
 if(s.cuts)displayCut(s,button)
 if(typeof hospitalPanel==='function')hospitalPanel(s,button)
 if(typeof icePanel==='function')icePanel(s,button)
 if(typeof duelPanel==='function')duelPanel(s,button)
 if(typeof flightPanel==='function')flightPanel(s,button)
 if(typeof frontPanel==='function')frontPanel(s,button)
 if(typeof firePanel==='function')firePanel(s,button)
 if(typeof chasePanel==='function')chasePanel(s,button)
 if(typeof geezPanel==='function')geezPanel(s,button)
 if(typeof wellsPanel==='function')wellsPanel(s,button)
 if(typeof cityPanel==='function')cityPanel(s,button)
 if(typeof patrolPanel==='function')patrolPanel(s,button)
 if(typeof alertPanel==='function')alertPanel(s,button)
 if(typeof neptunePanel==='function')neptunePanel(s,button)
 if(typeof minePanel==='function')minePanel(s,button)
 if(typeof railPanel==='function')railPanel(s,button)
 if(typeof valleyPanel==='function')valleyPanel(s,button)
 if(typeof kbugPanel==='function')kbugPanel(s,button)
 if(typeof fuelPanel==='function')fuelPanel(s,button)
 if(typeof surveyPanel==='function')surveyPanel(s,button)
 if(typeof watchPanel==="function")watchPanel(s)
 if(s.colony)colonyPanel(s,button)
 if(s.ties)tiesPanel(s,button)
 if(s.cases)casePanel(s,button)
 if(typeof echoPanel==="function")echoPanel(s,button)
 if(s.town)townPanel(s,button)
 $('#auto').disabled=false
 if(aiming===2)closeShot.labels()
 else if(aiming&&typeof closeShot!=='undefined')$('#brief').textContent=T('Colpisci la formica in corsa, poi spezza entrambe le antenne nel primo piano.','Hit the running ant, then break both antennae in close-up.')
 $('#save').disabled=aiming;project()
}
function newGame(){reset(Math.floor(Math.random()*1000000))}
$('#new').onclick=newGame
$('#lang').onclick=()=>{it=!it;note('');draw()}
$('#motion').onclick=()=>{moving=!moving;if(aiming)layerKey=null;draw()}
$('#sound').onclick=()=>{sound=!sound;play('click');draw()}
$('form').onsubmit=e=>{e.preventDefault();reset(Number($('#seed').value))}
$('#save').onclick=()=>{try{localStorage.setItem(storageKey,JSON.stringify({seed:state.seed,version:serial?2:1,log:state.log}));note(T('Salvato in questo browser.','Saved in this browser.'))}catch{note(T('Salvataggio non disponibile.','Could not save.'))}}
$('#load').onclick=()=>{try{state=recover(JSON.parse(localStorage.getItem(storageKey)));aiming=false;$('#seed').value=state.seed;draw();note(T('Partita caricata.','Game loaded.'))}catch{note(T('Nessuna partita valida.','No valid save.'))}}
