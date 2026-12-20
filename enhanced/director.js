// One interruption per act. Reconstruction uses the same decision log as the campaign.
const reels=[
 [39,['Il sedile vuoto','The Empty Seat'],
 ['Al drive-in le auto sono vuote. Sullo schermo i proprietari battono i pugni contro il vetro. Il proiezionista alza le forbici.','Every car at the drive-in is empty. On screen, the drivers pound on the glass. The projectionist raises his scissors.'],
 ['Lascia girare la bobina','Keep the reel running'],['Taglia la pellicola','Cut the film'],
 ['Sul fotogramma bruciato compare un pozzo. Dal parcheggio parte una colonna di auto senza conducente.','A shaft appears on a scorched frame. A convoy of driverless cars leaves the lot.'],
 ['Il telo si strappa. Ventisei persone cadono nella polvere e corrono a presidiare la strada.','The screen tears. Twenty-six people tumble into the dust and run to guard the road.']],
 [30,['Reparto zero','Ward Zero'],
 ['Dal reparto murato arriva il pianto di un neonato. Il fonografo del medico lo ripete mezzo secondo prima.','A baby cries behind a sealed ward door. The doctor’s phonograph plays each cry half a second early.'],
 ['Incidi il pianto','Record the crying'],['Isola il reparto','Seal the ward'],
 ['A velocità ridotta il pianto è un ordine di attacco. Qualcosa sotto il reparto risponde.','Slowed down, the crying is an attack order. Something beneath the ward answers.'],
 ['Le infermiere spengono i microfoni. Lo sciame gira a vuoto nel cortile.','The nurses cut the microphones. The swarm circles the yard in confusion.']],
 [21,['Volo fantasma','Ghost Flight'],
 ['La torre riceve un SOS dal volo 6. Il relitto è sulla pista da undici anni. Ora gira l’elica.','The tower picks up an SOS from Flight Six. Its wreck has been on the runway for eleven years. The propeller starts turning.'],
 ['Guida il volo a terra','Talk the plane down'],['Spegni i fari','Kill the beacons'],
 ['Il pilota detta una serie di numeri. Le luci della pista spariscono una alla volta sotto la sabbia.','The pilot reads a string of numbers. One by one the runway lights sink into the sand.'],
 ['Il motore tace. I meccanici portano i riflettori alle barricate.','The engine dies. Mechanics take the searchlights to the barricades.']],
 [32,['L’uomo di latta','The Tin Man'],
 ['Il vice consegna le chiavi dell’armeria a uno sconosciuto. La sua ombra ha sei zampe.','The deputy hands the armory keys to a stranger. His shadow has six legs.'],
 ['Segui lo scambio','Tail the stranger'],['Blocca il vice','Stop the deputy'],
 ['Le chiavi aprono una cassa di nastri. Un fischio sul primo nastro richiama le sentinelle.','The keys open a box of tapes. A whistle on the first recording summons the sentries.'],
 ['Il vice crolla. Dall’orecchio gli cade una minuscola antenna. Le chiavi tornano alla guardia.','The deputy collapses. A tiny antenna falls from his ear. The guard gets the keys back.']],
 [26,['Neve in provetta','Snow in a Test Tube'],
 ['Il campione di cenere si muove verso il calore. La lancetta del contatore batte in sincrono col tuo cuore.','The ash sample crawls toward heat. The meter needle ticks in time with your heart.'],
 ['Scalda il campione','Heat the sample'],['Congela il vetrino','Freeze the slide'],
 ['La cenere disegna una spirale perfetta. Dai condotti esce una fila di larve.','The ash traces a perfect spiral. Larvae crawl out of the air ducts.'],
 ['Il freddo immobilizza le larve. Il laboratorio spedisce ghiaccio secco al posto di blocco.','The cold stops the larvae. The lab sends dry ice to the checkpoint.']],
 [33,['Edizione della notte','Late Edition'],
 ['La rotativa stampa i nomi dei dispersi di domani. In fondo alla colonna c’è spazio per un ultimo nome.','The press prints tomorrow’s missing persons. There is room for one more name at the bottom.'],
 ['Stampa un’altra copia','Run one more copy'],['Ferma la rotativa','Stop the press'],
 ['La copia reca la tua firma. Tra i caratteri di piombo trovi il disegno di una galleria. La città si svuota.','The copy bears your signature. A tunnel plan lies among the lead type. People flee town.'],
 ['Il tipografo avverte le famiglie in tempo. Le camionette del giornale evacuano la zona.','The printer warns the families in time. Newspaper trucks evacuate the area.']]
]
function interruption(s){return !s.phase&&s.day%5===1&&s.hour===15&&s.cuts.length===chapter(s)}
function reelIndex(s){
 const a=chapter(s),arc=s.threads[a]
 const pool=reels.map((_,i)=>i).filter(i=>!s.cuts.some(c=>c.id===i))
 let roll=(s.seed+17)>>>0
 for(const n of [a,arc.path,Number(arc.helped),s.guards,...s.cuts.map(c=>c.choice)])roll=(Math.imul(roll,1664525)+1013904223+n*971)>>>0
 for(let i=0;i<3;i++)roll=(Math.imul(roll,1664525)+1013904223)>>>0
 return pool[Math.floor(roll*pool.length/4294967296)]
}
function cut(s,choice){
 const a=chapter(s),id=reelIndex(s),raid=s.days[a*5+3]
 raid.delta=choice?-1:1
 raid.damage+=raid.delta
 s.cuts.push({id,choice})
 s.place=reels[id][0]
 event(s,'cut',id,choice)
}
function tapes(s){return s.cuts.filter(c=>!c.choice).length}
function secret(s){return tapes(s)===3&&s.expedition===1&&s.rescues===3}
function displayCut(s,button){
 const arc=active(s)
 if(arc&&arc.path===1&&arc.answer===null&&s.day%5===2&&(arc.helped||s.ammo)){
  $('#hint').textContent=T('La prima opzione limita il raid di oggi a 1. La seconda rivela la pista di oggi. Forza del raid di domani con la seconda opzione — ','The first option caps today’s raid at 1. The second reveals today’s lead. Tomorrow’s strength with the second option — ')+(2+s.days[s.day+1].delta)
 }
 $('#help p').textContent+=T(' Alle 15 dei giorni 2, 7 e 12 scegli se registrare o contenere un’anomalia. L’effetto si somma alla forza del raid due giorni dopo.','At 15:00 on days 2, 7 and 12, record or contain an anomaly. Its effect modifies raid strength two days later.')
 const n=tapes(s),last=s.cuts.at(-1),i=it?0:1
 document.title=$('h1').textContent=T('La quarta bobina','The Fourth Reel')
 $('#stamp').textContent=T('SEGNALE 57   /   NASTRI ','SIGNAL 57   /   TAPES ')+n+'/3'
 if(interruption(s)){
  showMap.disabled=true
  const a=chapter(s),r=reels[reelIndex(s)],d=s.days[a*5+3]
  $('h2').textContent=r[1][i];$('#line').textContent=r[2][i]
  $('#report').textContent=T('Interferenza KBUG','KBUG interference')
  $('#brief').textContent=T('Giorno ','Day ')+(a*5+4)+' · '+area(d.region)+T(' · Forza prevista ',' · Projected strength ')+d.damage
  $('nav').replaceChildren()
  button(r[3][i],T('Nastro +1 · attacco +1','Tape +1 · raid +1'),()=>act(40))
  button(r[4][i],T('Attacco −1','Raid −1'),()=>act(41))
  $('#hint').textContent=T('La scelta non consuma tempo. Tre nastri, un uomo salvo e una radio accesa aprono la quarta bobina se torni vivo.','No time passes. Three tapes, one rescue and a live transmitter unlock the fourth reel if you return alive.')
 }else if(last&&last.choice!==2&&!s.phase&&s.day%5===1&&s.hour===15){
  const r=reels[last.id]
  $('h2').textContent=r[1][i];$('#line').textContent=r[5+last.choice][i]
 }else if(last&&last.choice!==2&&!s.phase&&s.day%5===3){
  $('#brief').textContent+=' · '+reels[last.id][1][i]+(last.choice?T(' · attacco −1',' · raid −1'):T(' · attacco +1',' · raid +1'))
 }
 if(secret(s)){
  $('h2').textContent=T('La quarta bobina','The Fourth Reel')
  const p=document.createElement('p');p.style.color='#91e6cf'
  p.textContent=T('Il minatore monta i tre nastri sulla stessa macchina. Dalla radio sepolta arriva una quarta traccia. È il rumore di un proiettore. Sul muro appare la sala dove siete seduti. In ultima fila, qualcosa cambia la bobina.','The miner threads all three tapes through one machine. The buried radio picks up a fourth track. A projector rattles. On the wall you see the room you are sitting in. In the back row, something changes the reel.')
  $('#line').prepend(p)
 }
}
// Tape deck in the existing indexed accent palette. Two reels with constant tape speed.
function recorder(t,post){
 const box=(x,y,w,h,c)=>dot(83+x,112+y,w,h,c)
 function disc(x,y,r,c){
  for(let i=-r;i<=r;i++){
   const w=Math.floor(Math.sqrt(r*r-i*i))
   box(x-w,y+i,2*w+1,1,c)
  }
 }
 box(1,2,156,58,9);box(0,0,154,58,15);box(1,1,152,56,10);box(2,2,150,54,4)
 for(let x of [3,146]){
  box(x,2,5,54,11);box(x,2,1,54,6)
  for(let y=4;y<55;y+=7)box(x+2,y,1,4,10)
 }
 box(9,3,136,51,5);box(9,3,136,1,9)
 for(let x of [31,122]){
  disc(x,25,20,9);disc(x,24,19,15);disc(x,24,18,10)
  const r=x===31?14:11
  disc(x,24,r,4);disc(x,24,r-1,9)
  for(let j=0;j<3;j++){
   const a=t*1.35/r+j*2*Math.PI/3
   for(let k=4;k<=16;k++)box(x+Math.cos(a)*k-1,23+Math.sin(a)*k,3,3,k<15?15:13)
  }
  disc(x,24,4,13);disc(x,24,2,5);box(x,23,1,2,8)
 }
 box(31,46,92,1,6)
 for(let x of [31,122]){disc(x,45,3,15);disc(x,45,2,9)}
 box(53,6,47,25,13);box(54,7,45,23,9)
 for(let x=55;x<99;x+=5)box(x,8,1,21,5)
 for(let x=0;x<43;x++){
  const y=18+Math.sin((x+t)*.55)*Math.cos(.13*x-.12*t)*9
  box(55+x,y,1,2,post?1:2)
 }
 for(let i=0;i<6;i++){box(54+i*8,34,6,7,9);box(54+i*8,34,6,5,i===0?(t%30<20?12:11):15)}
 for(let i=0;i<(post?4:chapter(state)+1);i++)box(68+i*5,49,3,2,7)
}
