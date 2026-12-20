// Stable ids, one eight-row bitmap per challenge. No translated strings in saves.
const badges034=[
 ['183c7eff81422418','Sotto la cenere','Under the ashes','Spegni l’incendio','Put out the fire'],
 ['18183c3c7eff7e3c','Una goccia basta','One last drop','Vinci con la sola acqua','Win using water alone'],
 ['3c427e5a5a7e7e3c','Ultima bombola','Last cylinder','Usa tre cariche di estintore e vinci','Win after three extinguisher hits'],
 ['00066cf81f366000','Aria fresca','Fresh air','Dirada una nube opaca','Clear a dense cloud'],
 ['0810307e0c081020','Alta tensione','High voltage','Vinci dopo una scossa','Win after a shock'],
 ['3c425aa5a55a423c','Circuito aperto','Open circuit','Isola la rete e vinci senza scosse','Disconnect and win without shocks'],
 ['8142241818244281','Nel mirino','On target','Vinci usando la mira libera','Win using free aim'],
 ['3c187e99918d423c','Contro il tempo','Against time','Vinci in tempo reale','Win in real time'],
 ['00345abdbd7e3c18','Cuore di brace','Burning heart','Domina tre nuove accensioni e vinci','Win after three new ignitions'],
 ['7e425e425e427e00','Carta carbone','Carbon copy','Salva il quaderno di Biff','Save Biff’s notebook'],
 ['183c7e18183c7e00','Buon vicinato','Good neighbor','Aiuta tre abitanti','Help three residents'],
 ['3c42423c183c1818','Acqua in bocca','Mum’s the word','Mantieni una confidenza','Keep a confidence'],
 ['00183c7eff7e2400','Lingua lunga','Loose lips','Rivela una confidenza','Betray a confidence'],
 ['00ffc3a5998181ff','Posta a mano','Hand delivered','Consegna un messaggio','Deliver a note'],
 ['0066ffff7e3c1800','Pace fatta','Olive branch','Consegna tre messaggi','Deliver three notes'],
 ['8142663c3c664281','Stretta di mano','Handshake','Ottieni un patto per chi hai aiutato','Help someone who makes a pact'],
 ['1122448811224488','Crepa nel vetro','Cracked glass','Ascolta entrambe le parti di una rottura','Listen to both sides of a rift'],
 ['18187e1818183c42','Onde corte','Shortwave','Un abitante soccorre la squadra','A local comes to the rescue'],
 ['03070e9c78f0e040','Sogni di provincia','Small town dreams','Aiuta un progetto che va a buon fine','Help a project succeed'],
 ['3c42818181423c07','Occhio privato','Private eye','Raccogli cinque indizi','Collect five clues'],
 ['18187eff7e181818','Fuori reparto','Checked out','Lascia l’ospedale','Leave the hospital'],
 ['ff8181c3663c1800','Sentinella','Sentinel','Tre notti senza danni','Three damage-free nights'],
 ['007699ff99760000','Sulla strada','On the road','Viaggia verso sei località diverse','Travel to six different sites'],
 ['ff8181ff818181ff','Ultimo rullo','Last reel','Concludi la campagna','Finish the campaign'],
 ['185aff3c3cff5a18','Lizard Breath','Lizard Breath','Conquista la fiducia dei cinque compagni (2+)','Reach trust 2+ with all five companions'],
 ['1818181818001800','Testimone','Witness','Ascolta dieci abitanti nella stessa partita','Listen to ten residents in one run']
]
const trophyKey034='lizard-034-medals-1',trophyQueue034=[]
let trophyBusy034=false,durable034=true
const won034=new Set()
try{for(const n of JSON.parse(localStorage.getItem(trophyKey034)||'[]'))if(Number.isInteger(n)&&n>=0&&n<badges034.length+residents.length)won034.add(n)}catch{durable034=false}
function medalInfo034(id){
 const a=badges034[id]
 if(a)return [T(a[1],a[2]),T(a[3],a[4])]
 const name=residents[id-badges034.length].name
 return [name,T('Scopri la pista segreta di ','Learn the secret lead of ')+name]
}
function pin034(id){
 const c=document.createElement('canvas'),g=c.getContext('2d')
 c.width=c.height=24;c.style.cssText='width:60px;height:60px;image-rendering:pixelated;flex:none'
 const rect=(x,y,w,h,col)=>{g.fillStyle=col;g.fillRect(x,y,w,h)}
 const gold=id<0?'#80747b':'#ffc878',light=id<0?'#ac9591':'#fff1c1'
 const ink='#170f20',shade=['#984342','#276d77','#534b87','#a85a37','#38624e'][id%5]||'#433746'
 for(let y=0;y<24;y++){
  const m=Math.max(0,4-Math.min(y,23-y))
  rect(m,y,24-2*m,1,y<12?light:'#803f39')
  rect(m+1,y,22-2*m,1,gold)
  if(y>1&&y<22)rect(m+2,y,20-2*m,1,ink)
  if(y>2&&y<21)rect(m+3,y,18-2*m,1,shade)
 }
 if(id<badges034.length){
  const mask=id<0?'3c4242ffdbdbffff':badges034[id][0]
  for(let y=0;y<8;y++)for(let x=0;x<8;x++)if(parseInt(mask.slice(2*y,2*y+2),16)&128>>x){
   rect(4+x*2,5+y*2,2,2,ink);rect(4+x*2,4+y*2,2,2,y<4?light:gold)
  }
 }else{
  const k=id-badges034.length
  const hair=['#47232c','#de883f','#301828','#e9c983','#926255','#aaa3a1'][k%6]
  rect(5,18,14,3,ink);rect(8,16,8,4,light);rect(10,15,4,4,'#c87051')
  rect(6,6,12,10,hair);rect(8,5,8,2,hair)
  rect(7,8,10,7,'#efab72');rect(8,15,8,2,'#dc885f')
  rect(14,8,3,6,'#cf7954');rect(7,7,3+k%7,2,hair)
  for(const x of [8,13]){rect(x,10,3,2,light);rect(x+1,10,1,2,ink)}
  if(k%3===0)rect(7,9,10,1,ink)
  if(k%4===0)rect(9,13,6,1,hair)
  rect(10,14,4,1,'#923d42')
  for(let j=0;j<6;j++)rect(4+3*j,20,2,1,k+1&1<<j?light:shade)
 }
 return c
}
function toast034(){
 if(trophyBusy034||!trophyQueue034.length)return
 const id=trophyQueue034.shift(),box=document.createElement('div')
 trophyBusy034=true
 box.id='unlock034';box.setAttribute('role','status')
 box.style.cssText='position:fixed;right:10px;bottom:10px;max-width:92vw;z-index:9999;background:#221627;color:#ffdb91;border:3px double #f4a052;box-shadow:4px 4px #0f0b16;display:flex;align-items:center;padding:8px;gap:12px;pointer-events:none;font:bold 16px monospace;white-space:pre-line'
 box.append(pin034(id),T('OBIETTIVO SBLOCCATO','ACHIEVEMENT UNLOCKED')+'\n'+medalInfo034(id)[0])
 document.body.append(box)
 setTimeout(()=>{box.remove();trophyBusy034=false;toast034()},2400)
}
function award034(id){
 if(won034.has(id))return
 won034.add(id);trophyQueue034.push(id)
 try{localStorage.setItem(trophyKey034,JSON.stringify([...won034]))}catch{durable034=false}
 toast034()
}
function fireMedals034(f){
 const win=f.done===110
 ;[win,win&&!f.foamShots,win&&f.used>=3,f.cleared,win&&f.shock,win&&!f.power&&!f.shock,win&&f.precise,win&&f.real,win&&f.spread>=3].forEach((v,i)=>{if(v)award034(i)})
}
function medals034(s,button){
 const n=s.town,count=k=>n.filter(r=>r[k]!=null).length
 const checks=[s.fire===112,count('aid')>=3,count('kept'),count('betrayed'),count('delivered'),count('delivered')>=3,
 n.some(r=>r.aid!=null&&r.story.outcome==='pact'),n.some(r=>r.chat!=null&&r.story.outcome==='rift'&&n[r.story.partner].chat!=null),
 n.some(r=>r.diary.some(e=>e.what==='rescue')),n.some(r=>r.aid!=null&&r.done!=null),s.intel.flat().length>=5,
 s.log.some(id=>id>=50&&id<=52)&&!admitted(s),s.guards>=3,new Set(s.log.filter(id=>id>500&&id<640&&id%100<40&&id%100>0).map(id=>id%100)).size>=6,
 s.phase===3,s.trust.every(v=>v>=2),count('chat')>=10]
 checks.forEach((v,i)=>{if(v)award034(i+9)})
 n.forEach((r,i)=>{if(r.shared!=null)award034(i+badges034.length)})
 if(!aiming){
  button(T('Obiettivi','Achievements'),won034.size+' / '+(badges034.length+n.length),album034,true)
  $('nav').prepend($('nav').lastChild)
 }
}
function album034(){
 if(portal.open)return
 const page=document.createElement('section'),grid=document.createElement('div'),back=document.createElement('button')
 page.id='album034';page.style.cssText='background:#18121e;color:#ffe5ba;min-height:100%;padding:16px;font:16px monospace;overflow:auto;max-height:94svh'
 grid.style.cssText='display:grid;grid-template-columns:repeat(auto-fit,minmax(min(240px,100%),1fr));gap:7px;margin-top:16px'
 back.textContent=T('Chiudi','Close');back.onclick=()=>{portal.close();portal.replaceChildren()}
 page.append(back,'  '+T('OBIETTIVI','ACHIEVEMENTS')+'  '+won034.size+' / '+(badges034.length+residents.length))
 if(!durable034)page.append(T(' • Solo sessione',' • Session only'))
 page.append(grid)
 const ids=Array.from({length:badges034.length+residents.length},(_,i)=>i)
 for(const i of ids.sort((a,b)=>Number(won034.has(b))-Number(won034.has(a)))){
  const box=document.createElement('div'),txt=document.createElement('div'),title=document.createElement('b'),ok=won034.has(i)
  box.style.cssText='display:flex;align-items:center;gap:10px;padding:8px;background:#2c202d;border-bottom:2px solid #794441'
  title.style.color=ok?'#ffbf68':'#b8a2a3'
  title.textContent=ok?medalInfo034(i)[0]:'#'+String(i+1).padStart(2,'0')+'  ???'
  txt.append(title)
  if(ok)txt.append(document.createElement('br'),medalInfo034(i)[1])
  box.append(pin034(ok?i:-1),txt);grid.append(box)
 }
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
