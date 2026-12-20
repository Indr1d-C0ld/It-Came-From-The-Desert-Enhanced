const kbugStories=[
 ['Tre colpi dal fondo del pozzo. Un uomo è ancora vivo.','Three knocks from below. A man is still alive.'],
 ['Gli argani girano a vuoto. Una gabbia è sospesa nel buio.','The winches spin freely. A lift hangs in the dark.'],
 ['Un operaio è scomparso dietro un muro di sabbia.','A worker vanished behind a wall of sand.'],
 ['La mandria ha sfondato il recinto. C’è un bambino nel campo.','The herd broke through the fence. A child is in the field.'],
 ['Il fienile trema. La famiglia è barricata in cantina.','The barn is shaking. The family is trapped in the cellar.'],
 ['Il pozzo del bestiame ribolle. Bisogna isolare la cisterna.','The livestock well is boiling. Shut off the tank.'],
 ['L’acqua sa di rame. Due tecnici non rispondono.','The water tastes of copper. Two technicians are silent.'],
 ['La terra si apre sotto la strada. Un camion è in bilico.','The road is splitting open. A truck hangs over the edge.'],
 ['Tre lampi verdi. Un escursionista chiama nel buio.','Three green flashes. A hiker calls out in the dark.'],
 ['I telefoni squillano tutti insieme. Dal centralino esce fumo.','Every phone rings at once. The switchboard is smoking.'],
 ['Un autobus è fermo di traverso. Nessuno osa scendere.','A bus blocks the road. Nobody dares step off.'],
 ['Lo stesso grido si ripete alla radio. Bisogna trovare la fonte.','The same scream repeats on the radio. Find the source.'],
 ['Un’ambulanza senza fari. Il conducente non riesce a uscire.','An ambulance with no lights. The driver is trapped.']
,
 ['La lampada del capoturno oscilla sul ciglio. Qualcuno tira il cavo.','The foreman’s lamp sways on the edge. Something pulls the cable.'],
 ['Le casse di dinamite scivolano verso il fuoco.','Crates of dynamite slide towards the fire.'],
 ['Una frana ha tagliato la via di ritorno ai minatori.','A rockslide cut off the miners’ way back.'],
 ['La sirena non si ferma. Dalla polvere escono uomini accecati.','The siren keeps wailing. Blinded men emerge from the dust.'],
 ['Un casco sporco di sangue rotola tra i binari.','A bloodied hard hat rolls between the rails.'],
 ['Una cavalla scalcia contro una porta inchiodata da fuori.','A mare kicks at a door nailed shut from outside.'],
 ['Fili ad alta tensione sono caduti su un abbeveratoio.','Live power lines have fallen across a water trough.'],
 ['Dal silos arriva la voce del garzone. Il grano sale.','A farmhand calls from the silo. The grain is rising.'],
 ['Il trattore gira in tondo. Il conducente è svenuto.','A tractor circles the yard. Its driver has passed out.'],
 ['Api in fuga dal frutteto. Un uomo a terra tra le arnie.','Bees flee the orchard. A man lies among the hives.'],
 ['La piena trascina una jeep con due persone a bordo.','A flash flood carries off a jeep with two people inside.'],
 ['La bussola impazzisce. Due geologi girano in tondo.','Compasses spin wildly. Two geologists are walking in circles.'],
 ['Vapore acre esce da una crepa. Il vento gira verso gli operai.','Bitter steam rises from a crack. The wind shifts towards the workers.'],
 ['Un razzo di soccorso arde tra le rocce.','A distress flare burns among the rocks.'],
 ['Manca un uomo alla squadra che rileva le scosse.','The seismic survey crew is one man short.'],
 ['Un cane da soccorso gratta le assi di una botola.','A rescue dog scratches at a trapdoor.'],
 ['Cavi spezzati sferzano il tetto di un furgone.','Snapped cables lash the roof of a van.'],
 ['La folla si accalca all’unica uscita rimasta.','A crowd surges towards the last open exit.'],
 ['Un bambino segue la voce della madre da un tombino.','A child follows his mother’s voice coming from a drain.'],
 ['Uno scuolabus ha perso una ruota davanti a una voragine.','A school bus lost a wheel at the edge of a sinkhole.'],
 ['Le porte si sono bloccate. Qualcuno scrive AIUTO sul vetro.','The doors are jammed. Someone writes HELP on the glass.'],
 ['Un camion cisterna lascia una scia di benzina.','A tanker is trailing gasoline.'],
 ['Tutte le luci si spengono. Nel buio si sentono mandibole.','Every light goes out. Mandibles click in the dark.']
]
const kbugWork=[['Verifica le fonti','Check sources'],['Traccia una rotta','Plot a route'],['Organizza la ronda','Plan a patrol'],['Ripara il furgone','Fix the van'],['Esamina i campioni','Study samples']]
function kbugLog(kind,place,who,n){
 if(kind===6)return site(place)+' • '+kbugWork[who][it?0:1]+' • '+namesCast[who]+' +1'
 if(kind===4)return site(place)+T(' • Soccorsi mancati',' • No rescue')+(n?' • '+area(who)+' −1':'')
 const name=namesCast[who]
 if(kind===5)return name+T(' rientra. Hai già risolto tutto.',' turns back. You handled both calls.')
 return site(place)+' • '+[name+T(' cambia rotta',' rerouted'),T('Intervento riuscito','Rescue complete')+(n?' • '+name+' +1':''),name+T(' ha risolto l’emergenza',' handled the call'),name+T(' interviene di sua iniziativa • fiducia −1',' steps in • trust −1')][kind]
}
function kbugStatus(q,i){
 const result=q.done[i]
 if(result==='local')return residents[q.local].name+' ✓'
 if(result)return ({crew:namesCast[q.crew]+' ✓',player:T('Tu ✓','You ✓'),relief:namesCast[q.relief]+' ✓',lost:T('Perso','Lost')})[result]
 const route=q.done[q.priority]?1-q.priority:q.priority
 if(!q.arrived&&route===i)return namesCast[q.crew]+' • '+q.eta+':00'
 return T('In attesa','Waiting')+(q.crisis?' • '+area(q.district[i])+' −1':'')
}
function kbugMap(s,id,line,action,e){
 const q=s.kbug
 if(q.watch?.place===id)watchActions(s,(tag,txt,fn)=>{
  if(!fn)return line(tag,txt)
  const b=document.createElement('button');b.textContent=txt;b.onclick=fn;e.append(b)
 },code=>{if(decide(s,code)){draw();selectPlace(id)}})
 line('strong','KBUG • '+(q.ended?T('Bilancio','Results'):T('Scadenza ','Deadline ')+q.deadline+':00'))
 q.sites.forEach((place,i)=>{
  const b=document.createElement('button');b.textContent=site(place)+' • '+kbugStatus(q,i)
  b.onclick=()=>selectPlace(place);e.append(b)
  const [x,y]=centre(place)
  pen.strokeStyle=q.done[i]==='lost'?'#ff5338':q.done[i]?'#82ffbb':'#fff79d';pen.lineWidth=2;pen.beginPath();pen.arc(x,y,13,0,Math.PI*2);pen.stroke()
 })
 for(let who=0;who<5;who++)if(kbugWhere(s,who)===id){
  line('small',namesCast[who]+' • '+kbugWork[who][it?0:1])
  if(s.place===id&&q.met==null)action(553+who,T('Collabora • ','Team up • ')+namesCast[who]+' +1 • 1 h')
 }
 const i=q.sites.indexOf(id)
 if(i>=0&&!q.done[i]){
  line('small',(q.echo!=null?echoStory(s,i):kbugStories[q.stories[i]][it?0:1]))
  if(s.place===id)action(551,T('Intervieni • 1 h','Intervene • 1 h'))
 }
 if(kbugChoices(s).includes(550))action(550,T('Devia ','Redirect ')+namesCast[q.crew]+T(' verso ',' to ')+site(q.sites[1]))
}
function kbugPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=s.roads?T('Strade di polvere','Dust Roads'):T('La valle in onda','Valley on Air')
 if(s.phase===3){
  const c=s.county,p=document.createElement('p')
  p.textContent=T('KBUG • Interventi personali ','KBUG • Personal rescues ')+c.help+T(' • Volontari ',' • Volunteers ')+c.backups+T(' • Emergenze irrisolte ',' • Unresolved ')+c.lost
  $('#line').append(p)
 }
 if(!valleyReady(s)||aiming)return
 const q=s.kbug
 button(T('KBUG • In diretta','KBUG • On air'),q.ended?T('Bollettino serale','Evening news'):q.sites.filter((_,i)=>!q.done[i]).length+T(' richieste • entro le ',' calls • by ')+q.deadline+':00',openKbug,true)
 $('nav').prepend($('nav').lastChild)
 if(!q.ended)$('#brief').textContent+=' • KBUG '+q.sites.map((p,i)=>site(p)+' ('+kbugStatus(q,i)+')').join(' / ')
}
function kbugPortrait(canvas){
 const ctx=canvas.getContext('2d',{alpha:false}),actors=[kbugActor],backs=[kbugBg]
 let scene=0,t=0,layerKey=1
 /*ACTORS*/
 const bg=backs[0],raw=atob(bg.data),img=ctx.createImageData(320,200)
 for(let i=0;i<64000;i++){
  const j=raw.charCodeAt(i)*3,x=i%320,y=i/320|0
  const shade=Math.max(0,5-Math.floor((Math.abs(x-166)+Math.abs(y-88))/40)+((x^y)&1))
  for(let c=0;c<3;c++)img.data[4*i+c]=bg.palette[j+c]*(.51+.08*shade)
  img.data[i*4+3]=255
 }
 return ()=>{
  ctx.putImageData(img,0,0);animateActor(0)
  ctx.fillStyle='#160f20';ctx.fillRect(8,173,78,20)
  for(let i=0;i<16;i++){
   const h=2+Math.round(10*Math.abs(Math.sin(.21*t+i*.8)*Math.cos(.15*t+i*.43)))
   ctx.fillStyle=i<12?'#8bdeb7':'#fc9652';ctx.fillRect(12+i*4,190-h,3,h)
  }
  ctx.fillStyle=t%20<16?'#ff563e':'#8c323a';ctx.fillRect(77,179,6,6);t++
 }
}
function openKbug(){
 if(portal.open||aiming||!valleyReady(state))return
 const s=state,q=s.kbug,h=s.hour+valleyTime(s)
 const root=document.createElement('div')
 root.style.cssText='max-width:880px;margin:auto;padding:16px;color:#ffe9bb;font:16px/1.45 monospace'
 root.innerHTML='<header><strong>KBUG • '+(s.day+1)+' / 15 • '+(s.roads?roadClock(h):h+':00')+'</strong><button id="offAir"></button></header><canvas width="320" height="200" style="image-rendering:pixelated;width:min(100%,55vh);display:block;margin:10px auto"></canvas>'
 const add=(tag,txt,fn)=>{
  const e=document.createElement(tag);e.textContent=txt;if(fn)e.onclick=fn
  e.style.margin='5px';root.append(e);return e
 }
 function close(){portal.close();portal.replaceChildren()}
 const back=root.querySelector('button');back.textContent=T('Chiudi','Close');back.onclick=close
 q.sites.forEach((p,i)=>{
  const status=kbugStatus(q,i)
  add('p',site(p)+' • '+status+' — '+(q.echo!=null?echoStory(s,i):kbugStories[q.stories[i]][it?0:1]))
  if(!q.done[i])add('button',T('Mappa • ','Map • ')+site(p),()=>{close();showMap.click();selectPlace(p)})
 })
 if(!q.ended){
  if(s.ties){
   add('p',T('Intervieni sul posto in 1 h entro le ','Help on site in 1 h by ')+q.deadline+':00 • '+tieStatus(s))
   add('button',T('Legami e favori','Bonds and favors'),()=>{close();openTies()})
  }else add('p',T('Intervieni sul posto in 1 h entro le ','Help on site in 1 h by ')+q.deadline+':00. '+namesCast[q.relief]+T(' può coprire un’emergenza con fiducia ≥2 (−1). Ora ',' can cover one call with trust ≥2 (−1). Now ')+s.trust[q.relief]+T('. Senza aiuto, domani niente lavori locali.','. Without help, local jobs close tomorrow.'))
  if(kbugChoices(s).includes(550))add('button',T('Devia ','Redirect ')+namesCast[q.crew]+T(' verso ',' to ')+site(q.sites[1]),()=>{close();act(550);openKbug()})
 }
 if(s.watches)watchRadio(s,root,add,close)
 if(q.closed)add('p',site(q.closed)+T(' • Chiuso per i danni di ieri.',' • Closed after yesterday’s damage.'))
 const people=add('details','')
 const head=document.createElement('summary')
 head.textContent=T('Dove sono gli altri?','Where is everyone?')
 people.append(head)
 for(const [i,name] of namesCast.entries()){
  const stop=kbugWhere(s,i)||s.roads.legs[i].to
  const b=document.createElement('button')
  b.textContent=s.roads?roadContact(s,i):name+' • '+site(stop)
  b.onclick=()=>{close();showMap.click();selectPlace(stop)}
  people.append(b)
 }
 const tip=document.createElement('p')
 tip.textContent=T('Sul posto puoi collaborare con una persona al giorno in orario di apertura. Un’ora vale un punto di fiducia.','Team up on site with one person per day during opening hours. One hour earns one trust point.')
 people.append(tip)
 const a=kbugArchive[it?0:1][s.day]
 const details=add('details','')
 for(const [tag,txt] of [['summary',T('Archivio Amiga • Dusty','Amiga archive • Dusty')],['p',a]]){
  const el=document.createElement(tag);el.textContent=txt;details.append(el)
 }
 portal.replaceChildren(root);portal.showModal();portal.scrollTop=0
 const paint=kbugPortrait(root.querySelector('canvas'));paint()
 let last=0
 function loop(now){
  if(!root.isConnected||!portal.open||!moving)return
  if(now-last>85){paint();last=now}
  requestAnimationFrame(loop)
 }
 if(moving)requestAnimationFrame(loop)
}
