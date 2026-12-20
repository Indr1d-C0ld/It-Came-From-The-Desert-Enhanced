// Historic travel times, before the invasion. The all-pairs table is shared by all reels.
let routes038
function route038(from,to){
 if(!routes038){
  const paths={}
  for(const a of visibleSites){
   paths[a]={}
   for(const b of visibleSites)paths[a][b]={min:journeyTable[a][b],via:[]}
  }
  for(const k of visibleSites)for(const a of visibleSites)for(const b of visibleSites){
   const u=paths[a][k],v=paths[k][b]
   if(u.min+v.min<paths[a][b].min)paths[a][b]={min:u.min+v.min,via:[...u.via,k,...v.via]}
  }
  routes038=paths
 }
 return routes038[from][to]
}
function file038(s,i){
 const r=s.town[i],h=r.home,from=r.story.clue
 const pool=visibleSites.filter(p=>p!==from&&route038(from,p).min>=15)
 const draw=k=>townRoll({seed:s.seed,day:h.day},i,410+k)
 const to=pool[draw(0)%pool.length],start=780+5*(draw(1)%49)
 const route=route038(from,to),offset=[-15,-10,-5,0,5,15][draw(2)%6]
 r.file={to,start,end:start+route.min+offset,photo:h.items.includes(1)?'home':null,
  letter:h.items.includes(2)?'home':null,attempts:0}
}
function valid038(s,i){
 const {file:f,story}=s.town[i]
 return f.end-f.start>=route038(story.clue,f.to).min
}
function orders038(s,i){
 const r=s.town[i],f=r?.file,w=s.kbug.watch
 if(!f||f.closed||s.visit||!pressReady036(s))return []
 const ids=[],here=s.place,at=p=>here===p&&!s.colony.held.includes(p)&&s.kbug.closed!==p&&!closure035(s,p)
 const meet=townCanMeet(s,r.story.partner,30)
 if(!f.photo&&at(33))ids.push(0)
 if(!f.letter){
  if(meet)ids.push(1)
  if(at(33))ids.push(2)
 }
 if(f.photo&&!f.item&&at(r.story.clue)&&valleyTime(s)<=4)ids.push(3)
 if(f.photo&&f.letter&&!f.solved)ids.push(4,5)
 if(f.solved&&f.item){
  if(at(26)&&w&&w.need>1&&!w.result&&roadNow(s)+30<=1080)ids.push(6)
  if(townCanMeet(s,i,30))ids.push(7)
  if(!valid038(s,i)&&meet&&s.ammo<4)ids.push(8)
 }
 return ids
}
function move038(s,id){
 const i=Math.floor((id-100000)/10),k=id%10
 if(!orders038(s,i).includes(k))return false
 const r=s.town[i],p=r.story.partner,b=s.town[p],f=r.file,w=s.kbug.watch
 const end=roadNow(s)+(k===3?60:30)
 kbugTick(s,(end-1)/60);valleyLedger(s).spent=(end-s.hour*60)/60
 s.log.push(id)
 if(k===0){f.photo='star';r.story.photo=true}
 if(k===1){f.letter='witness';b.rapport++}
 if(k===2){
  f.letter='intercept';r.rapport=Math.max(0,r.rapport-1);b.mood=townLimit(b.mood-1)
  source036(s,i,'leak038',p,s.place)
 }
 if(k===3){f.item={day:s.day,place:s.place};r.progress+=Number(r.done==null)}
 if(k===4||k===5){
  f.attempts++
  f.solved=(k===4)===valid038(s,i)
 }
 if(k>=6){
  f.closed=k;f.finished=s.day
  if(k===6){
   f.target=w.place;f.bonus=12+(r.home.items.includes(0)?3:0)
   w.need=Math.max(1,w.need-f.bonus)
   f.after=w.need
   s.colony.safe[w.place]=Math.max(s.colony.safe[w.place]||0,s.day+2)
  }
  if(k===7){
   townBond(s,i,p,2);townBond(s,p,i,2)
   r.rapport+=2;r.jealous=false;b.rapport++
   if(r.done==null)r.progress+=2
   if(b.done==null)b.progress++
  }
  if(k===8){
   s.ammo++;b.mood=-3;b.rapport=0;r.mood=townLimit(r.mood-1)
   townBond(s,p,i,-2);townBond(s,i,p,-1)
   source036(s,p,'pressure038',i,s.place)
  }
 }
 const what=['print038','talk038','intercept038','take038',f.solved?'proof038':'retry038',f.solved?'proof038':'retry038','well038','give038','threat038'][k]
 townRemember(s,i,what,p,s.place)
 event(s,'town',i,r.diary.length-1)
 kbugTick(s,end/60)
 return true
}
function archiveButton038(s,button){
 if(aiming)return
 const files=s.town.filter(r=>r.file)
 button(T('Archivio prove','Evidence files'),files.filter(r=>!r.file.closed).length+T(' aperti • ',' open • ')+files.length+T(' fascicoli',' files'),()=>archive038(),true)
 $('nav').prepend($('nav').lastChild)
}
