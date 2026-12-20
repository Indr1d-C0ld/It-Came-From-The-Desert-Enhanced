function canBook037(s,i){
 const r=s.town[i]
 return !!r&&!s.invite&&!s.visit&&r.home==null&&!r.betrayed&&r.rapport>0&&townCanMeet(s,i,30)
}
function book037(s,i){
 if(!canBook037(s,i))return false
 const end=roadNow(s)+30
 kbugTick(s,(end-1)/60);valleyLedger(s).spent=(end-s.hour*60)/60
 s.invite={i,place:s.place};s.log.push(1600+i)
 townRemember(s,i,'book037',null,s.place)
 kbugTick(s,end/60)
 return true
}
function begin037(s){
 const {i,place}=s.invite,r=s.town[i]
 delete s.invite
 if(r.betrayed||r.diary.some(n=>n.day===s.day&&['flight','lost035'].includes(n.what))){
  townRemember(s,i,'rain037',null,place)
  event(s,'town',i,r.diary.length-1)
  return false
 }
 const j=r.story.partner
 s.visit={i,place,items:[],guest:townWhere(s,i)===townWhere(s,j)&&townLike(s,i,j)>0&&townLike(s,j,i)>=0&&s.town[j].energy>=2&&!s.colony.held.includes(townWhere(s,i))}
 return true
}
function nightChoice037(s,id){
 const v=s.visit
 if(!v||!Number.isInteger(id)||id<1700||id>1703)return false
 const k=id-1700,r=s.town[v.i],j=r.story.partner
 if(k!==3&&(v.items.length===2||v.items.includes(k)))return false
 s.log.push(id)
 if(k===3){
  if(v.items.length)r.home={day:s.day,items:v.items,guest:v.guest}
  townRemember(s,v.i,v.items.length?'visit037':'leave037',null,v.place)
  event(s,'town',v.i,r.diary.length-1)
  delete s.visit
  return finishNight037(s)
 }
 v.items.push(k)
 if(k===0){
  r.rapport++;r.mood=townLimit(r.mood+1)
  if(r.done==null)r.progress++
  r.jealous=false
 }
 if(k===1)r.story.photo=true
 if(k===2){
  townBond(s,v.i,j,2);townBond(s,j,v.i,1)
  if(!r.story.outcome&&r.story.day>s.day+1)r.story.day=s.day+1
  if(v.guest){s.town[j].rapport++;townRemember(s,j,'guest037',v.i,v.place)}
 }
 townRemember(s,v.i,['journal037','photo037','letter037'][k],k===2?j:null,v.place)
 return true
}
function document037(s,i,k){
 const r=s.town[i],f=r.story
 if(k===0)return T(...diary037[i].slice(1))
 if(k===1)return T('Sul retro della fotografia, a matita, ','On the back of the photo, in pencil, ')+site(f.clue)+' • '+T(...keepsakes034[i])+'.'
 return T('Una lettera firmata da ','A letter signed by ')+residents[f.partner].name+'. '+plotSecret034(f,i)
}
function openHome037(){
 if(portal.open||!state.visit)return
 const s=state,v=s.visit,i=v.i,r=s.town[i],room=rooms037[+diary037[i][0]]
 const page=document.createElement('section')
 page.id='room037'
 function add(parent,tag,txt,fn){
  const n=document.createElement(tag);n.textContent=txt;parent.append(n)
  if(fn)n.onclick=fn
  return n
 }
 add(page,'style',`
 #room037{background:#16121e;color:#ffe1b5;font:16px/1.45 monospace;min-height:100%;padding:clamp(10px,2vw,25px)}
 #room037 header{display:flex;flex-wrap:wrap;align-items:center;gap:12px;padding:8px 0;border-block:2px solid #98654b}
 #room037 h2{color:#ffb575;font:italic bold clamp(24px,4vw,48px) Georgia;margin:0 auto 0 0}
 #room037 article{display:grid;grid-template-columns:1.75fr 1fr;gap:18px;margin-top:16px}
 #room037 canvas{width:100%;max-height:none;image-rendering:pixelated;display:block}
 #room037 aside{background:#291e2b;border-top:3px solid #d7834d;padding:12px}
 #room037 button{background:#442737;color:#ffdca0;border:1px solid #b47154;padding:8px;font:inherit;white-space:normal}
 #room037 button:enabled:hover{background:#83402f}
 #room037 b{color:#95d8c6}#room037 blockquote{margin:8px 0 14px;font:italic 20px/1.35 Georgia;color:#ffe5bd}
 #room037 .row{display:grid;grid-template-columns:repeat(3,1fr);margin:8px auto;gap:6px}
 #room037 .row button{padding:7px 2px}
 @media(max-width:740px){#room037 article{display:block}#room037 aside canvas{width:40%;float:right;margin-left:12px}#room037 aside{overflow:hidden}}
 `)
 const header=add(page,'header','')
 add(header,'h2',T('A casa di ','At home with ')+residents[i].name)
 add(header,'b',T('GIORNO ','DAY ')+(s.day+1)+' · 21:'+String(v.items.length*20).padStart(2,'0'))
 add(header,'button',T('Lingua • EN','Language • IT'),()=>{it=!it;portal.close();openHome037()})
 const row=add(page,'article',''),left=add(row,'div',''),right=add(row,'aside','')
 const c=add(left,'canvas','');c.width=320;c.height=200
 const g=c.getContext('2d'),img=g.createImageData(320,200),raw=atob(room.data)
 for(let p=0;p<64000;p++)img.data.set([...room.palette[raw.charCodeAt(p)],255],4*p)
 g.putImageData(img,0,0)
 const menu=add(left,'div','');menu.className='row'
 const names=T(['Diario','Fotografia','Lettera'],['Diary','Photo','Letter'])
 function pick(k){
  if(!nightChoice037(s,1700+k))return
  portal.close();portal.replaceChildren()
  if(k===3)draw();else openHome037()
 }
 const btns=names.map((name,k)=>{
  const b=add(menu,'button',(v.items.includes(k)?'✓ ':'')+name,()=>pick(k))
  b.disabled=v.items.length===2||v.items.includes(k);return b
 })
 function target(e){
  const b=c.getBoundingClientRect(),x=(e.clientX-b.left)*320/b.width,y=(e.clientY-b.top)*200/b.height
  if(y<144||y>195)return -1
  return x<110?0:x>220?2:x>130&&x<198?1:-1
 }
 c.onmousemove=e=>{const k=target(e);c.style.cursor=k>=0&&!btns[k].disabled?'pointer':'default'}
 c.onclick=e=>{const k=target(e);if(k>=0)btns[k].click()}
 add(left,'p',T('Puoi esaminare due oggetti prima del coprifuoco. Il diario rafforza la fiducia. La foto rivela una pista. La lettera può avvicinare due persone.','Examine two items before curfew. The diary builds trust. The photo reveals a lead. The letter can bring two people closer.'))
 if(v.guest)add(left,'b',residents[r.story.partner].name+T(' è qui con voi.',' is here too.'))
 const pc=add(right,'canvas','');pc.width=320;pc.height=200
 const paint=townPhoto(pc,i)
 function frame(){if(!pc.isConnected||!portal.open)return;paint();if(moving)setTimeout(()=>requestAnimationFrame(frame),88)}
 requestAnimationFrame(frame)
 if(!v.items.length)add(right,'blockquote','«'+voice035(s,i)+'»')
 for(const k of v.items){
  add(right,'b',names[k].toUpperCase());add(right,'blockquote',document037(s,i,k))
 }
 add(right,'button',v.items.length?T('Saluta e prosegui','Say goodbye and continue'):T('Rinuncia alla visita','Skip visit'),()=>pick(3))
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
// Fixed family circles and work ties, plus one pre-existing affair per reel.
// These links are authored for this edition and independent of the plot partner.
function circles037(s){
 const affair=[[1,36],[7,30],[28,29],[18,35]][townRoll({seed:s.seed,day:0},0,924)%4]
 return [[[5,6],[25,26,27]],[[0,29],[1,16],[2,21],[3,4],[7,8],[9,12],[10,37],[11,35],[12,13],[14,15,16],[17,30],[18,19],[20,25],[22,23,24],[28,29],[31,32,33],[34,4],[36,8]],[affair]]
}
function circleLinks037(s,i){
 const links=[]
 circles037(s).forEach((groups,k)=>{
  for(const g of groups)if(g.includes(i))for(const j of g)if(i!==j)links.push({j,k})
 })
 return links
}
function nightCircle037(s){
 const places=s.town.map((r,i)=>townWhere(s,i))
 const shaken=s.town.map(r=>r.diary.some(n=>n.day===s.day&&['lost035','flight','soot','worry036'].includes(n.what)))
 const plans=[]
 for(const [i,r] of s.town.entries()){
  if(shaken[i])r.shaken=s.day
  if(r.shaken!=null&&s.day>r.shaken)r.mood=townLimit(r.mood-1)
  if(shaken[i]||r.energy<2||['radio','watch','stranded'].includes(r.purpose))continue
  const links=circleLinks037(s,i).filter(({j})=>shaken[j]&&townLike(s,i,j)>=0)
  if(links.length)plans.push([i,links[0].j,'call037'])
 }
 // Private support travels by telephone. A rendezvous requires physical presence.
 for(const [i,j,what] of plans){
  s.town[i].energy--;s.town[j].mood=townLimit(s.town[j].mood+1)
  townBond(s,j,i,1)
  townRemember(s,i,what,j,places[i])
  townRemember(s,j,'support037',i,places[j])
 }
 const [a,b]=circles037(s)[2][0]
 if(places[a]&&places[a]===places[b]&&![a,b].some(i=>shaken[i]||s.invite?.i===i||s.town[i].energy<1||['watch','radio'].includes(s.town[i].purpose))){
  for(const [i,j] of [[a,b],[b,a]]){
   const like=townLike(s,i,j)
   townRemember(s,i,like<0?'cold037':'date037',j,places[i])
   townBond(s,i,j,like<0?-1:1)
  }
 }
}
