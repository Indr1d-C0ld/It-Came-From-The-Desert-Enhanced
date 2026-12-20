// Three night workers have their own timeline, independent of the scripted cast.
function dawn040(s){
 if(!s.legacies){
  const pool=s.town.map((_,i)=>i).filter(i=>i>=6&&i!==11)
  s.legacies=rooms035.map(({owner,place},k)=>{
   const pick=j=>townRoll(s,k,740+j)
   const friends=pool.filter(i=>i!==owner)
   const heir=friends[pick(0)%friends.length]
   pool.splice(pool.indexOf(heir),1)
   const rival=residents[heir].rival
   const sites=residents[heir].sites.filter(p=>p!==place&&![18,20].includes(p))
   const home=sites[pick(1)%sites.length]??24
   return {k,heir,rival,home,stage:'work'}
  })
 }
 for(const f of s.legacies){
  const r=s.town[f.heir]
  if(f.stage==='missing'){
   // An able friend may make the trip even when Doc does nothing.
   if(clear039(s,f.home)&&r.energy>=2&&r.purpose!=='shelter'){
    redirect039(s,f.heir,f.home,'seek040')
    f.trip=s.day
   }
  }
  if(f.stage==='dead'&&!f.end){
   const age=s.day-f.report
   if(age<=3)r.mood=townLimit(r.mood-1)
   if(age===4&&!f.feud){
    f.resolve=s.day
    if(r.done==null)r.progress++
    r.mood=townLimit(r.mood+1)
    remember040(s,f,'resolve040')
   }
   if(age===2&&!f.comfort&&r.story.nerve>=4){
    f.feud=s.day
    townBond(s,f.heir,f.rival,-2)
    if(clear039(s,s.town[f.rival].leg.to)&&r.energy>1&&r.purpose!=='shelter'){
     r.rival=f.rival
     redirect039(s,f.heir,s.town[f.rival].leg.to,'confront')
    }
    remember040(s,f,'grudge040')
   }
  }
 }
}
function remember040(s,f,key){
 const i=f.heir
 townRemember(s,i,key,f.rival,f.home)
 event(s,'town',i,s.town[i].diary.length-1)
}
function rescue040(s,f,how){
 f.stage='safe';f.how=how;f.report=s.day
 const r=s.town[f.heir]
 r.mood=townLimit(r.mood+2)
 if(how==='doc'||how==='radio')r.rapport++
 remember040(s,f,'alive040')
}
function dusk040(s){
 for(const f of s.legacies){
  const r=s.town[f.heir],a=s.alarms.find(x=>x.room===f.k)
  if(f.stage==='work'&&a.day===s.day){
   if(a.result!=='lost035'||a.warned)rescue040(s,f,a.warned?'call':'fire')
   else{
    f.stage='missing';f.due=s.day+1
    r.mood=townLimit(r.mood-2)
    remember040(s,f,'missing040')
   }
  }else if(f.stage==='missing'&&s.day>=f.due){
   if(townWhere(s,f.heir)===f.home&&clear039(s,f.home)&&r.energy+r.story.nerve>=5){
    r.energy=Math.max(0,r.energy-1);rescue040(s,f,'friend')
   }else{
    f.stage='dead';f.report=s.day
    r.mood=-3
    if(r.done==null)r.progress=Math.max(0,r.progress-1)
    remember040(s,f,'loss040')
   }
  }
 }
}
function orders040(s,f){
 if(!f||f.stage==='work'||f.end||s.visit||!valleyReady(s))return []
 const ids=[],minutes=300-Math.round(valleyTime(s)*60)
 if(minutes<30)return ids
 const here=s.place===f.home&&clear039(s,f.home)
 if(f.stage==='missing'){
  if(here&&minutes>=60)ids.push(0)
  if(s.valley?.stock>0)ids.push(1)
  return ids
 }
 if(!f.taken&&here)ids.push(2)
 if(townCanMeet(s,f.heir,30)){
  if(f.stage==='dead'&&!f.comfort)ids.push(3)
  if(f.taken)ids.push(4)
 }
 if(f.taken&&s.place===33&&clear039(s,33))ids.push(5)
 return ids
}
function move040(s,id){
 const f=s.legacies[Math.floor((id-120000)/10)],k=id%10
 if(!orders040(s,f).includes(k))return false
 const end=roadNow(s)+(k===0?60:30)
 kbugTick(s,(end-1)/60);valleyLedger(s).spent=(end-s.hour*60)/60
 s.log.push(id)
 const r=s.town[f.heir]
 if(k<=1){
  if(k===1)valleyLedger(s).stock--
  rescue040(s,f,k?'radio':'doc')
 }else{
  if(k===2)f.taken=s.day+1
  if(k===3){
   f.comfort=s.day+1;r.mood=townLimit(r.mood+2);r.rapport++
   if(f.feud)townBond(s,f.heir,f.rival,1)
  }
  if(k>=4){
   f.end=k;f.finished=s.day
   if(k===4){
    r.mood=townLimit(r.mood+2);r.rapport+=2
    if(r.done==null)r.progress+=2
    townBond(s,f.heir,f.rival,2)
    source036(s,f.heir,'honour040',f.rival,s.place)
   }else{
    const v=valleyLedger(s)
    f.fee=Number(v.stock<6);v.stock+=f.fee
    r.rapport=0;r.mood=-3
    townBond(s,f.heir,f.rival,-2);townBond(s,f.rival,f.heir,-1)
    source036(s,f.heir,'print040',f.rival,s.place)
   }
  }
  remember040(s,f,['','','find040','care040','kept040','printStory040'][k])
 }
 kbugTick(s,end/60)
 return true
}
