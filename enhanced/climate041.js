// The same forecast drives schedules, sky, windows and the evening ledger.
function weather041(s,h=s.hour){
 const slot=h<15?0:h<21?1:2
 const n=townRoll(s,7,844)
 const front=shift(s).storm
 const peak=n%3
 if(front&&slot===peak)return n%5===0?2:3
 if(front)return (n>>>(5+slot))%3?1:2
 return (n>>>(4+slot*3))%5===0?1:0
}
function sky041(w){
 return T(['Sereno','Vento','Polvere','Temporale'],['Clear','Wind','Dust','Thunderstorm'])[w]
}
function outlook041(s){
 return [9,15,21].map(h=>h+'h '+sky041(weather041(s,h))).join(' · ')
}
function dawn041(s){
 const afternoon=weather041(s,15)
 s.town.forEach((r,i)=>{
  const p=r.mind??={stress:0,nerve:r.story.nerve,care:r.story.social}
  // Only free work trips can be rescheduled. Never divert a rescue or watch.
  if(i<6||i===11||r.purpose!=='work'||r.leg.to===r.leg.from)return
  if(p.stress>=3&&p.nerve<=3&&clear039(s,r.leg.from)){
   redirect039(s,i,r.leg.from,'rest')
   townRemember(s,i,'rest041',null,r.leg.from)
  }else if(afternoon>=2){
   const delay=5*(afternoon===3?5:3)
   r.leg.start+=delay;r.leg.end+=delay
   townRemember(s,i,'delay041',null,r.leg.from)
  }
 })
}
function dusk041(s){
 const rough=weather041(s,15)>=2
 for(const [i,r] of s.town.entries()){
  const p=r.mind,today=new Set(r.diary.filter(n=>n.day===s.day).map(n=>n.what))
  const any=(...keys)=>keys.some(k=>today.has(k))
  const shock=any('flight','loss040','lost035','betrayed','missing040')
  const helped=any('help','rescue','call037','crew035','alive040')
  const supported=any('received','support037','aid','care040','kept040','rest')
  const strain=rough&&r.leg.to!==r.leg.from&&r.purpose!=='shelter'
  const stress=p.stress+2*shock+Number(strain)+Number(any('clash','rift'))-2*supported-Number(!shock&&!strain&&!any('clash','rift')&&s.day%2===0)
  p.stress=Math.min(6,Math.max(0,stress))
  const growth=any('crew035','rescue','save035')||helped&&p.stress>=3
  p.nerve=Math.max(1,Math.min(6,p.nerve+Number(growth)-Number(shock&&p.stress>=4)))
  p.care=Math.max(1,Math.min(5,p.care+Number(any('call037','crew035','rescue')||today.has('received')&&today.has('help'))-Number(any('rift','betrayed','clash'))))
  r.story.nerve=p.nerve;r.story.social=p.care
  if(p.stress>=4)r.mood=townLimit(r.mood-1)
 }
}
function mind041(r){
 const p=r.mind
 return T('Tensione ','Stress ')+p.stress+'/6 · '+T('Coraggio ','Courage ')+p.nerve+'/6 · '+T('Solidarietà ','Solidarity ')+p.care+'/5'
}
function visitText041(s,i){
 const r=s.town[i],n=r.diary.filter(x=>x.day>r.home.day)
 const last=key=>n.some(x=>x.what===key)
 if(s.legacies.some(f=>f.heir===i&&f.stage==='dead'))return T('Ho lasciato il suo posto a tavola. Non riesco a togliere il piatto.','I still set a place at the table. I can’t bring myself to take the plate away.')
 if(last('lost035'))return T('La cenere è arrivata fin qui. Stamattina ho lavato i vetri due volte.','The ash reached this far. I washed the windows twice this morning.')
 if(last('done'))return townText(i,3)
 if(last('flight'))return T('Da quando ho visto quelle mandibole tengo la valigia accanto alla porta.','Ever since I saw those jaws I keep a bag by the door.')
 if(r.mind.stress>=4)return T('Mi sveglio a ogni camion di passaggio. Per un attimo sembra che il pavimento si muova.','Every passing truck wakes me up. For a second I feel the floor move.')
 if(last('help'))return T('Ho passato il pomeriggio a dare una mano. È bello che qualcuno conti su di me.','I spent the afternoon lending a hand. It feels good to be needed.')
 return T('Ti ricordi cosa volevo fare? ','Remember my plan? ')+townText(i,0)+'.'
}
function listen041(s){
 const v=s.visit,r=s.town[v.i]
 if(!r.home||v.listen||v.items.length>=2)return false
 s.log.push(1704);v.listen=true
 r.mind.stress=Math.max(0,r.mind.stress-2)
 r.mood=townLimit(r.mood+1)
 townRemember(s,v.i,'listen041',null,v.place)
 return true
}
function forecast041(s){
 const bar=$('#forecast041')
 bar.hidden=!!aiming
 bar.replaceChildren()
 const add=(parent,tag,text)=>{
  const e=document.createElement(tag);e.textContent=text;parent.append(e);return e
 }
 add(bar,'b','KBUG')
 for(const h of [9,15,21]){
  const w=weather041(s,h),e=add(bar,'span',String(h).padStart(2,'0')+' '+sky041(w))
  if(h===s.hour)e.className='current'
  const icon=document.createElement('canvas')
  icon.width=18;icon.height=14;e.prepend(icon)
  const g=icon.getContext('2d')
  function rect(x,y,a,b,color){g.fillStyle=color;g.fillRect(x,y,a,b)}
  if(!w){
   for(let j=0;j<8;j++){
    const angle=Math.PI*j/4
    rect(8+Math.round(6*Math.cos(angle)),6+Math.round(6*Math.sin(angle)),2,2,'#d7894f')
   }
   rect(5,5,8,4,'#ffb747');rect(7,3,4,8,'#ffb747');rect(6,4,5,4,'#ffe491')
  }else if(w===3){
   rect(2,5,14,3,'#7c84a8');rect(5,2,7,5,'#c7cfe0');rect(3,4,12,2,'#b7bedd')
   for(let j=0;j<6;j++)rect(8-j+(j>=3?3:0),7+j,3,1,'#ffd966')
  }else{
   const hue=w===1?'#98decd':'#edaa5b'
   for(let j=0;j<3;j++)rect(1+j,4+j*3,13-j,1,hue)
   rect(12,2,2,3,hue);rect(10,1,3,1,hue)
   if(w===2)for(let j=0;j<11;j++)rect(j*7%17,j*11%13,2,1,hue)
  }
 }
 bar.onclick=()=>{
  if(portal.open||s.visit)return
  const page=document.createElement('section')
  page.style.cssText='max-width:760px;margin:auto;padding:22px;color:#ffe0ae;background:#201e2e'
  const close=()=>{portal.close();portal.replaceChildren()}
  add(page,'button',T('Chiudi','Close')).onclick=close
  add(page,'h2',T('KBUG • Bollettino della valle','KBUG • Valley forecast'))
  add(page,'p',outlook041(s))
  const w=weather041(s,15)
  add(page,'p',w>=2?T('Ritardo sulle partenze di lavoro interessate • ','Delay for affected work trips • ')+(w===3?25:15)+' min':T('Nessun ritardo previsto per il maltempo.','No weather delays expected.'))
  add(page,'b',T('Cambi di programma','Changed plans'))
  let count=0
  s.town.forEach((r,i)=>{
   const n=r.diary.find(x=>x.day===s.day&&['delay041','rest041'].includes(x.what))
   if(!n)return
   count++
   const link=add(page,'button',residents[i].name+' · '+(n.what==='rest041'?T('Riposo','Rest'):roadClock(r.leg.start/60))+' · '+site(r.leg.from))
   link.style.cssText='display:block;width:100%;margin-top:8px;white-space:normal'
   link.onclick=()=>{close();openTown(i)}
  })
  if(!count)add(page,'p',T('Nessun cambio segnalato.','No changes reported.'))
  portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
 }
}
