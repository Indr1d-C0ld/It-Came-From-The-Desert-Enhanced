// Each line is a matched Italian and English pair. Choice 0 stays with the
// witness. Choice 1 releases the witness's material to the town.
const scripts=[
{
 title:['La voce di domani','The Voice of Tomorrow'],
 ask:['Ho appena sentito la mia voce annunciare la strage di domani. Il disco è ancora caldo. Sul lato B c’è inciso il tuo nome.','I just heard my own voice announce tomorrow’s massacre. The record is still warm. Your name is scratched into side B.'],
 path:[['Trasmetti un falso allarme','Broadcast a decoy warning'],['Consegna il disco ai militari','Give the record to the army']],
 return:[
 ['Il falso allarme ha spostato lo sciame. Ma ora dal ripetitore risponde una bambina. Dice di essere me, a otto anni.','The decoy drew the swarm away. Now a little girl is answering from the relay tower. She says she’s me at eight years old.'],
 ['I soldati hanno suonato il lato B. La tua voce ha ordinato di aprire il deposito. Posso cancellarla prima che torni in onda.','The soldiers played side B. Your voice ordered them to open the depot. I can erase it before it airs again.']],
 close:[['Spegni il ripetitore','Cut the relay'],['Manda in onda la prova','Air the evidence']],
 result:[['Dusty stacca l’ultima valvola. Nel silenzio, per la prima volta, ride.','Dusty pulls the last tube. In the silence she laughs for the first time.'],['Tutti hanno sentito la voce. Dusty strappa il cavo del microfono e mi lascia il disco.','Everyone heard the voice. Dusty tears out the microphone cord and hands me the record.']],
 credit:[['Dusty ha conservato una sola registrazione. Trentadue secondi di silenzio.','Dusty kept one recording. Thirty-two seconds of silence.'],['Da allora KBUG apre le trasmissioni con la mia voce. Io non ci sono mai tornato.','KBUG still signs on with my voice. I never went back.']]
},
{
 title:['Il volo senza pilota','The Pilotless Flight'],
 ask:['Il mio biplano è atterrato da solo. Guarda il sedile. C’è la mia giacca e dentro la tasca un biglietto per il funerale di domani. Il mio.','My biplane just landed on its own. My jacket was on the seat. Inside the pocket, an invitation to my funeral. Tomorrow.'],
 path:[['Fai decollare un’esca','Launch a decoy'],['Recupera il carico','Recover the cargo']],
 return:[
 ['L’esca ha funzionato. Ho seguito la scia fino al lago salato. C’è un secondo aereo laggiù e qualcuno batte sul vetro.','The decoy worked. I followed its wake to the salt flats. There’s a second plane down there. Someone is pounding on the glass.'],
 ['Le casse erano piene di uova. Ne manca una. La sento rotolare sotto il pavimento dell’hangar.','The crates were full of eggs. One is missing. I can hear it rolling under the hangar floor.']],
 close:[['Segui Louie sulla pista','Join Louie on the runway'],['Sigilla l’aeroporto','Seal the airfield']],
 result:[['Louie torna con un pezzo di fusoliera. Sul metallo si legge la data di oggi, fra vent’anni.','Louie brings back a strip of fuselage. Stamped on the metal is today’s date, twenty years from now.'],['Chiudiamo la pista. Sulla carta di volo è rimasta una rotta che nessuno dei due ha tracciato.','We close the runway. The flight chart shows a course neither of us plotted.']],
 credit:[['Louie vola ancora. Prima di salire a bordo controlla sempre che il sedile sia vuoto.','Louie still flies. Before he climbs aboard he always checks that the seat is empty.'],['Ogni sera alla stessa ora una luce sorvola la pista chiusa.','Every evening at the same hour a light crosses the closed runway.']]
},
{
 title:['La pattuglia fantasma','The Phantom Patrol'],
 ask:['La numero sette chiede rinforzi. L’ho vista sprofondare ieri col ponte. Eppure alla radio sanno la parola d’ordine di stamattina.','Car Seven wants backup. I watched it go down with the bridge yesterday. Yet they know this morning’s password.'],
 path:[['Devia la pattuglia','Reroute the patrol'],['Apri l’armeria','Unlock the armoury']],
 return:[
 ['La sette ha seguito la deviazione. I fari sono arrivati fin qui. Sotto il cofano ci sono gusci vuoti e una fede nuziale.','Seven took the detour. Its headlights came right up to the station. Under the hood we found empty shells and a wedding ring.'],
 ['Qualcuno ha firmato il registro col mio nome. Ho ritrovato il fucile di servizio nella macchina sommersa. Era asciutto.','Someone signed my name in the ledger. I found my service rifle in the submerged car. It was dry.']],
 close:[['Copri Ken durante la ricerca','Cover Ken while he searches'],['Pubblica il registro','Release the ledger']],
 result:[['Ken apre il bagagliaio. L’agente scomparso è vivo. Non riesce a smettere di contare fino a sei.','Ken opens the trunk. The missing officer is alive. He can’t stop counting to six.'],['Il giornale stampa i nomi. La gente alza barricate e Ken lascia il distintivo sulla scrivania.','The paper prints the names. The townsfolk build barricades and Ken leaves his badge on the desk.']],
 credit:[['La sette resta al deposito. Il contachilometri avanza ogni notte.','Seven stays in the impound lot. Its odometer ticks up every night.'],['La nuova ordinanza vieta alle pattuglie di rispondere alla propria voce.','The new ordinance forbids patrols to answer their own voices.']]
},
{
 title:['I ragazzi del drive-in','The Drive-In Kids'],
 ask:['Nel film di ieri sera si vede casa mia. Ho rallentato la pellicola. In ogni fotogramma alla finestra c’è un ragazzo in meno.','Our house was in last night’s movie. I slowed the film down. In every frame there’s one less kid at the window.'],
 path:[['Proietta il film nel deserto','Screen it in the desert'],['Smonta il proiettore','Strip the projector']],
 return:[
 ['Le formiche si sono fermate davanti allo schermo. Un ragazzo ha attraversato il telo. È mio fratello. È scomparso tre estati fa.','The ants stopped in front of the screen. A kid stepped through the canvas. My brother. He vanished three summers ago.'],
 ['Dietro la lente c’era una bobina da otto millimetri. Mio fratello guarda in camera e indica la porta. Lo sento bussare.','Behind the lens was an eight-millimetre reel. My brother looks at the camera and points at the door. I can hear knocking.']],
 close:[['Vai con Biff','Go with Biff'],['Sviluppa gli ultimi fotogrammi','Develop the final frames']],
 result:[['Biff prende il ragazzo per mano. Nessuno dei due lascia impronte fino al cancello.','Biff takes the boy’s hand. Neither leaves a footprint until they reach the gate.'],['La pellicola rivela un passaggio sotto le case. Quando torno al drive-in la prima fila è vuota.','The film reveals a passage under the houses. When I return, the front row is empty.']],
 credit:[['Nella foto di famiglia i due fratelli hanno di nuovo la stessa età.','In the family photograph the brothers are the same age again.'],['Fra i titoli di coda compare un nome scritto a mano. Biff.','A handwritten name appears in the closing credits. Biff.']]
},
{
 title:['Il cuore nel barattolo','The Heart in the Jar'],
 ask:['Il campione batte allo stesso ritmo del mio cuore. Poco fa ho trattenuto il fiato. Anche tutte le formiche fuori dal laboratorio si sono fermate.','The specimen beats in time with my heart. I just held my breath. Every ant outside the lab stopped moving.'],
 path:[['Collegalo a un metronomo','Hook it to a metronome'],['Cedi il campione alla Guardia','Give it to the Guard']],
 return:[
 ['Il metronomo le ha portate lontano. Ora il cuore nel barattolo accelera. Il mio gli va dietro.','The metronome led them away. Now the heart in the jar is racing. Mine is following it.'],
 ['Mi hanno riportato il barattolo vuoto. Dallo stetoscopio sento due battiti diversi. Uno è dietro di me.','They returned the empty jar. Through my stethoscope I hear two different heartbeats. One is behind me.']],
 close:[['Interrompi l’esperimento','Stop the experiment'],['Registra il segnale','Record the signal']],
 result:[['Il vetro si rompe. Wells si accascia, poi mi chiede una sigaretta. Non ha mai fumato.','The glass breaks. Wells collapses, then asks for a cigarette. He’s never smoked.'],['Sul tracciato compare una sequenza regolare. Wells se ne va senza salutarmi.','A steady pattern emerges on the chart. Wells leaves without saying goodbye.']],
 credit:[['Wells ha chiuso il laboratorio. Ogni suo orologio è fermo alla stessa ora.','Wells closed the lab. Every watch he owns stopped at the same time.'],['Il nastro di Wells è in cassaforte. Da fuori si sente ancora battere.','The Wells recording is locked in a safe. You can still hear it beating.']]
}]
function pair(t){return T(...t)}
function threadLog(s,a,k,j){
 const q=s.threads[a],f=scripts[q.who]
 return namesCast[q.who]+' · '+pair(k==='pact'?f.path[j]:f.result[j])
}
function direct(s,button){
 showMap.textContent=T("Mappa","Map");showMap.disabled=aiming
 const q=active(s),a=chapter(s)
 document.title=$('h1').textContent=T('La voce di domani','The Voice of Tomorrow')
 $('#stamp').textContent=T('SEGNALE 57   /   QUINDICI GIORNI','SIGNAL 57   /   FIFTEEN DAYS')
 if(!q){
  if(s.phase===3)for(const arc of s.threads){
   const p=document.createElement('p');p.textContent=arc.answer===2?namesCast[arc.who]+T(' • La chiamata rimase senza risposta.',' • The call went unanswered.'):pair(scripts[arc.who].credit[arc.answer]);$('#line').append(p)
  }
  if(!s.phase&&s.day%5<2&&s.threads[a].answer!==2){
   const arc=s.threads[a]
   $('#hint').textContent+=T(' • Ritorna il giorno ',' • Back on day ')+(a*5+3)+' — '+namesCast[arc.who]+(arc.helped?T(' · favore assicurato',' · favour secured'):T(' · riserva una carica',' · keep a charge'))
  }
  return
 }
 const f=scripts[q.who],opening=q.path===null,person=namesCast[q.who]
 $('h2').textContent=person+'   /   '+pair(f.title)
 $('#line').textContent=pair(opening?f.ask:f.return[q.path])
 $('#report').textContent=opening?T('Chiamata riservata','Private call'):T('Due giorni dopo','Two days later')
 $('#brief').textContent=opening?T('Scegli come rispondere. Il raid di domani dipende da te.','Choose your reply. Tomorrow’s raid depends on you.'):pair(f.path[q.path])+' · '+(q.helped?T('Hai mantenuto la promessa.','You kept your promise.'):T('Cariche disponibili — ','Charges available — ')+s.ammo)
 const tags=opening?[T('Devia e riduci il raid a 1','Divert raid and reduce it to 1'),T('+1 carica · raid da 2','+1 charge · raid of 2')]:[q.helped?T('Fiducia +1','Trust +1'):T('−1 carica · fiducia +1','−1 charge · trust +1'),T('Indizio · ripara 1 · fiducia −1','Clue · repair 1 · trust −1')]
 for(let id of options(s))button(pair((opening?f.path:f.close)[id%2]),tags[id%2],()=>act(id))
 $('#hint').textContent=opening?T('Nessun turno consumato. Aiuta oggi questo contatto per evitare di spendere una carica fra due giorni.','No turn spent. Help this contact today to avoid spending a charge in two days.'):T('La prima opzione limita il raid di oggi a 1. La seconda rivela la pista di oggi e modifica il raid di domani.','The first option caps today’s raid at 1. The second reveals today’s lead and changes tomorrow’s raid.')
 if(!opening&&!q.helped&&!s.ammo)$('#hint').textContent=T('Senza il favore o una carica resta una sola via. Otterrai la pista di oggi.','Without a favour or a charge only one option remains. You receive today’s lead.')
 const tomorrow=s.days[s.day+1]
 $('#last').textContent=T('Domani • ','Tomorrow • ')+area(tomorrow.region)+' −'+tomorrow.damage+T(' prima della tua decisione.',' before your decision.')
 if(opening)$('#hint').textContent+=T(' Con la prima scelta il bersaglio diventa ',' The first choice redirects the raid to ')+area((tomorrow.region+1)%3)+'.'
 else if(q.helped||s.ammo)$('#hint').textContent+=q.path?T(' Il prossimo raid sarà di forza 2.',' Tomorrow’s raid will have strength 2.'):T(' Il prossimo bersaglio sarà ',' Tomorrow’s target will be ')+area(shift(s).region)+'.'
 Array.from($('#crew').children).forEach((el,j)=>el.classList.toggle('active',j===q.who))
}
