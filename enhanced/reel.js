const $=q=>document.querySelector(q),T=(a,b)=>it?a:b
let it=true,sound=false,moving=!matchMedia('(prefers-reduced-motion: reduce)').matches
const slot='onda-v1'
function script(seed){
 let x=seed+1
 function roll(n){x=(Math.imul(x,1664525)+1013904223)>>>0;return Math.floor(x*n/4294967296)}
 for(let i=0;i<5;i++)roll(2)
 let nest=roll(3),other=[0,1,2].filter(i=>i!==nest)
 if(roll(2))other.reverse()
 const roles=other.slice();roles.splice(roll(3),0,3)
 return {seed,nest,roles,base:1+roll(7),drift:roll(2)?1:-1,delay:roll(3),witness:roll(3),pilot:['Nora','Joe','Betty','Ray'][roll(4)],deadline:12+roll(3),storm:roll(2)}
}
function initial(seed){return {...script(seed),hour:9,actions:[],phase:0,aim:0,dial:4}}
function seen(s,i){return s.actions.includes(i)}
function sources(s){return [...new Set(s.actions.filter(i=>i<4).map(i=>i===3?s.witness:i))]}
function cost(s,i){return i===s.delay?3:i===4&&radio[s.hour]===1?1:2}
function available(s,i){
 return s.phase===0&&!seen(s,i)&&s.hour+cost(s,i)<=19&&(i!==3||s.hour<s.deadline&&(!s.storm||s.hour>=11))&&(i!==4||sources(s).length>=2&&radio[s.hour]>=0)
}
function visit(s,i){
 if(!available(s,i))return false
 s.hour+=cost(s,i);s.actions.push(i)
 if(![0,1,2,3,4].some(j=>available(s,j)))s.phase=1
 return true
}
function frequency(s){return s.base+(s.hour>=15?s.drift:0)}
function outcome(s){return s.aim!==s.nest?0:s.dial!==frequency(s)?1:seen(s,3)&&seen(s,4)?4:seen(s,4)?3:2}
function restore(raw){
 const r=JSON.parse(raw)
 if(!Number.isInteger(r.seed)||r.seed<0||r.seed>999999||!Array.isArray(r.actions)||![0,1,2].includes(r.phase)||![0,1,2].includes(r.aim)||!Number.isInteger(r.dial)||r.dial<0||r.dial>8)throw Error()
 const s=initial(r.seed)
 for(let i of r.actions)if(![0,1,2,3,4].includes(i)||!visit(s,i))throw Error()
 if(r.phase<s.phase)throw Error()
 return {...s,phase:r.phase,aim:r.aim,dial:r.dial}
}
let state=initial(195707)
function places(){return T(['Fattoria','Cava','Vulcano','Aeroporto','Radio KBUG','Casa','Bar','Municipio'],['Farm','Quarry','Volcano','Airfield','KBUG Radio','Home','Bar','Town Hall'])}
function hz(i){return (540+i*10)+' kHz'}
function tip(s,i){
 const role=s.roles[i]
 if(role===3)return T('Portante alle 09:00','Carrier at 09:00')+' · '+hz(s.base)+T('. Dalle 15:00 ','. From 15:00 ')+(s.drift>0?'+10':'−10')+' kHz.'
 return T('Nido escluso','Ruled out')+' — '+places()[role]+'.'
}
function text(s){
 const i=s.actions.at(-1),p=places()
 if(s.phase===2){
  const success=outcome(s)>1
  const story=T(['Il raggio ha colpito una galleria vuota. La regina è sotto la città.','Le antenne si piegano per un istante. Poi le formiche sfondano la porta.','Il segnale chiude il nido. Le case in periferia sono già in fiamme.','Gli autobus lasciano la valle mentre il segnale seppellisce la regina.','Gli autobus superano il passo. Dal biplano arriva un ultimo messaggio. «Nessun movimento. Offro io da bere.»'],['The beam hit an empty tunnel. The queen is under the town.','Their antennae bend for a moment. Then the ants break down the door.','The signal seals the nest. The outskirts are already burning.','The buses leave the valley as the signal buries the queen.','The buses clear the pass. One last message from the biplane. “No movement. Drinks are on me.”'])[outcome(s)]
  return story+(!success&&seen(s,4)?T(' Gli sfollati sono al sicuro.',' The evacuees are safe.'):'')+(seen(s,3)?' '+s.pilot+T(' è in salvo.',' is safe.'):' '+s.pilot+T(' non risponde più.',' has gone silent.'))+' · '+p[s.nest]+' / '+hz(frequency(s))
 }
 if(i===undefined)return T('Alle nove la terra ha cominciato a cantare. Poi le formiche hanno trascinato un toro sotto la strada. Alle 19 lo sciame arriverà in città. Ho un trasmettitore e un solo tentativo.','At nine the ground started singing. Then the ants dragged a bull under the road. The swarm reaches town at 19:00. I have a transmitter and one shot.')
 if(i===3)return (s.storm?T('La sabbia si dirada. ','The dust clears. '):'')+s.pilot+T(' mi afferra la mano. «Il carrello è rotto, ma ho salvato il nastro del sorvolo.» Rilievo recuperato — ',' grabs my hand. “Landing gear’s shot, but I saved the flight recording.” Recovered survey — ')+p[s.witness]+'.'
 if(i===4)return s.hour===19&&s.actions.slice(0,-1).reduce((h,j)=>h+cost(s,j),9)===18?T('Studio deserto. Inserisco il nastro di emergenza. Gli autobus partono.','Empty studio. I load the emergency tape. The buses roll out.'):T('«Qui KBUG. Lasciate le case e raggiungete gli autobus.» Dalla piazza rispondono tre clacson.','“KBUG calling. Leave your homes and board the buses.” Three horns answer from the square.')
 const clue=s.roles[i]===3?T('La bobina ha registrato il canto della regina. Il calore ne cambia la frequenza.','The reel caught the queen’s song. Heat changes its frequency.'):T('Confronto gli echi con la carta geologica. Posso cancellare un luogo.','I check the echoes against the geological survey. I can cross one place off.')
 return T(['Sotto il silo, un vitello trema in una pozza di latte.','Una fila di caschi vuoti oscilla sul filo del telefono.','Lo zolfo brucia gli occhi. Una muta gigantesca si sfalda al vento.'],['A calf shivers in a pool of milk under the silo.','A row of empty hard hats sways on the phone line.','Sulphur stings my eyes. A giant husk crumbles in the wind.'])[i]+' '+clue
}
function locationOf(s){return s.phase===2?(outcome(s)===4?6:outcome(s)>1?7:s.nest):s.actions.at(-1)??5}
function inform(msg){$('#status').textContent=msg}
function reset(seed){state=initial(seed);$('#seed').value=seed;inform('');draw()}
function draw(){
 const s=state,p=places(),end=s.phase===2,tx=s.phase===1
 document.documentElement.lang=T('it','en')
 document.title=$('h1').textContent=T('L’ultima onda','The Last Wave')
 $('#stamp').textContent=T('SEGNALE 57   /   ARIZONA   •   18 LUG 1957','SIGNAL 57   /   ARIZONA   •   JUL 18 1957')
 $('#lang').textContent=T('English','Italiano')
 $('#motion').textContent=moving?T('Ⅱ Pausa','Ⅱ Pause'):T('▶ Anima','▶ Motion')
 $('#sound').textContent=T('Audio ','Sound ')+(sound?'ON':'OFF')
 $('figcaption').textContent=p[locationOf(s)]+'  /  '+String(s.seed).padStart(6,'0')
 $('#time').textContent=String(s.hour).padStart(2,'0')+':00'
 $('#limit').textContent=T('ARRIVO SCIAME','SWARM ETA')+' 19:00'
 $('#clock').innerHTML=Array.from({length:10},(_,i)=>i+9<s.hour?'<i class="past"></i>':'<i></i>').join('')
 $('h2').textContent=end?T(['La strada sbagliata','Fuori sintonia','Vittoria amara','La città vuota','L’ultimo volo'],['Wrong Turn','Off Frequency','Bitter Victory','The Empty Town','The Last Flight'])[outcome(s)]:s.actions.length?p[s.actions.at(-1)]:T('Il canto della terra','The Ground Sings')
 $('#line').textContent=text(s)
 let notes=sources(s).map(i=>p[i]+' · '+tip(s,i))
 if(seen(s,4))notes.push(T('Evacuazione avviata.','Evacuation underway.'))
 if(seen(s,3))notes.push(s.pilot+T(' in salvo.',' rescued.'))
 else if(s.hour>=s.deadline)notes.push(s.pilot+T(' ha smesso di trasmettere.',' has gone silent.'))
 $('#notes').replaceChildren(...notes.map(t=>{let l=document.createElement('li');l.textContent=t;return l}))
 $('#brief').textContent=end?T('FINE   /   Segnale inviato','THE END   /   Signal sent')+' · '+p[s.aim]+' · '+hz(s.dial):tx?T('Punta il fascio sul nido e regola la frequenza per l’ora attuale.','Aim at the nest and tune to the frequency for the current hour.'):T('Trova il nido per esclusione e misura la frequenza. Due rilievi diversi sbloccano l’evacuazione.','Eliminate sites and find the frequency. Two distinct surveys unlock evacuation.')
 $('nav').replaceChildren()
 if(!s.phase)for(let i=0;i<5;i++){
  const b=document.createElement('button'),tag=document.createElement('small')
  b.textContent=p[i];b.disabled=!available(s,i)
  tag.textContent=seen(s,i)?'✓':i===3&&s.storm&&s.hour<11?T('Dalle 11 alle ','11 to ')+s.deadline+' · 2 h':i===3&&s.hour>=s.deadline?T('Disperso','Missing'):i===4&&sources(s).length<2?sources(s).length+'/2':s.hour+cost(s,i)>19?T('Troppo tardi','Too late'):(i===3?T('Prima delle ','Before ')+s.deadline+' · ':i===4?T('Evacua · ','Evacuate · '):'')+cost(s,i)+' h'
  b.append(tag);b.onclick=()=>{if(visit(s,i)){play(['ants','compair','met','biplane','elbell'][i]);inform('');draw();topOnMobile()}}
  $('nav').append(b)
 }
 $('#rx').hidden=!tx
 $('#aim').textContent=T('Bersaglio','Target')
 $('#target').replaceChildren(...p.slice(0,3).map((v,i)=>new Option(v,i)));$('#target').value=s.aim
 $('#tune').textContent=T('Sintonia','Tuning');$('#dial').value=s.dial
 $('output').textContent=hz(s.dial)
 $('#send').textContent=end?T('Rivedi la stessa pellicola','Replay this reel'):tx?T('Trasmetti • un solo tentativo','Transmit • one shot'):T('Prepara la trasmissione →','Set up transmitter →')
 const more=[0,1,2,3,4].some(i=>available({...s,phase:0},i))
 $('#back').hidden=!tx||!more;$('#back').textContent=T('← Indaga ancora','← Keep searching')
 $('#hint').textContent=s.phase?'':(s.storm&&s.hour<11?T('Pista chiusa fino alle 11. ','Runway closed until 11. '):'')+(s.storm?T('Tempesta di sabbia','Sandstorm'):T('Ponte crollato','Bridge down'))+' · '+p[s.delay]+T(' costa 1 h in più. ',' takes 1 extra hour. ')+(!seen(s,3)&&s.hour<s.deadline?s.pilot+T(' chiede aiuto. Rilievo a bordo — ',' needs help. Flight survey — ')+p[s.witness]+'. ':'')+T('Dalle 18 la radio automatica richiede solo 1 h.','From 18:00 automated radio takes just 1 h.')
 $('summary').textContent=T('Diario di bordo','Field log')+'  /  '+s.actions.length
 const log=initial(s.seed)
 $('#log div').replaceChildren(...s.actions.map(i=>{let el=document.createElement('p'),start=log.hour;visit(log,i);el.textContent=start+'–'+log.hour+' h · '+p[i]+' / '+text(log);return el}))
 $('footer label').textContent=T('Pellicola','Reel')
 for(const [id,a,b] of [['restart','Ricomincia','Restart'],['new','Nuova pellicola','New reel'],['save','Salva','Save'],['load','Carica','Load']])$('#'+id).textContent=T(a,b)
 project()
}
function play(name){if(sound){const a=new Audio('data:audio/wav;base64,'+sounds[name]);a.volume=.34;a.play().catch(()=>inform(T('Audio non disponibile','Audio unavailable')))}}
function topOnMobile(){if(innerWidth<=760)$('figure').scrollIntoView()}
$('#send').onclick=()=>{
 if(state.phase===2)return reset(state.seed)
 state.phase++
 play(state.phase===1?'click':outcome(state)>1?'wooosh':'exp');draw()
 if(state.phase===2)topOnMobile()
}
$('#back').onclick=()=>{state.phase=0;draw()}
$('#lang').onclick=()=>{it=!it;inform('');draw()}
$('#sound').onclick=()=>{sound=!sound;play('click');draw()}
$('#motion').onclick=()=>{moving=!moving;draw()}
$('#target').onchange=e=>{state.aim=+e.target.value}
$('#dial').oninput=e=>{state.dial=+e.target.value;$('output').textContent=hz(state.dial);wave()}
$('form').onsubmit=e=>{e.preventDefault();reset(Number($('#seed').value))}
$('#new').onclick=()=>reset(Math.floor(Math.random()*1000000))
$('#save').onclick=()=>{try{localStorage.setItem(slot,JSON.stringify(state));inform(T('Partita salvata in questo browser.','Saved in this browser.'))}catch{inform(T('Salvataggio non disponibile.','Cannot save here.'))}}
$('#load').onclick=()=>{try{state=restore(localStorage.getItem(slot));$('#seed').value=state.seed;draw();inform(T('Partita caricata.','Game loaded.'))}catch{inform(T('Nessuna partita valida.','No valid save.'))}}
