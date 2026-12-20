// A requisition has two independent traces: the gate log and the carbon copy.
// The complainant may be protecting a relative, a colleague or a lover.
function clear039(s,p){
 return !!p&&!s.colony.held.includes(p)&&s.kbug.closed!==p&&!closure035(s,p)
}
function morning039(s){
 const files=s.shadows??=[]
 const restored=files.filter(f=>f.closed?.day===s.day-1)
 if(s.kbug.watch)for(const f of restored){s.kbug.watch.power+=3;f.restored=s.day}
 const draw=k=>townRoll({seed:s.seed,day:0},0,k)
 const n=[0,4+draw(650)%2,8+draw(651)%2].indexOf(s.day)
 if(n>=0){
  const link=(draw(652)%3+n*(1+draw(653)%2))%3
  const pool=circles037(s)[link]
  const pair=pool[townRoll(s,n,602)%pool.length]
  const a=pair[townRoll(s,n,603)%pair.length],b=pair.find(j=>j!==a)
  const rank=(j,k)=>townRoll(s,j,k)%100
  const indices=s.town.map((_,j)=>j)
  const suspects=indices.filter(j=>j>=6&&j!==11&&j!==a&&j!==b)
  const target=suspects.sort((i,j)=>townLike(s,a,i)-townLike(s,a,j)||rank(i,604)-rank(j,604))[0]
  const officials=suspects.filter(j=>j!==target)
  const score=j=>s.town[j].story.nerve*15+townLike(s,j,target)*21+rank(j,605)
  const scout=officials.sort((i,j)=>score(j)-score(i))[0]
  const lie=rank(a,606)<Math.max(20,Math.min(85,55+10*townLike(s,a,b)-6*townLike(s,a,target)))
  const sites=Object.keys(placeTable).map(Number).filter(p=>placeTable[p].rect[2]).filter(p=>clear039(s,p)&&p!==33&&p!==18&&p!==20)
  const place=sites[townRoll(s,a,607)%sites.length]??33
  const f={day:s.day,link,a,b,target,scout,place,lie,kind:townRoll(s,a,608)%4,
   serial:100+townRoll(s,b,609)%900,talk:0}
  files.push(f)
  townBond(s,target,a,-1)
  townRemember(s,a,'charge039',target,place)
 }
 for(const f of files){
  if(f.closed)continue
  const {target,scout,place}=f
  const age=s.day-f.day
  // Away from home for one day after the accusation. Keep a real route so
  // that the player can still find the suspect and other residents can help.
  const away=s.town[target]
  if(age===1&&!f.truce&&away.energy>1&&away.purpose!=='shelter'){
   const refuge=residents[target].sites.find(p=>p!==away.leg.from&&clear039(s,p)&&p!==place)
   if(refuge){
    redirect039(s,target,refuge,'hide039')
    f.refuge=refuge
    townRemember(s,target,'hide039',f.a,refuge)
   }
  }
  const r=s.town[scout]
  if(!f.log&&r.purpose!=="hide039"&&clear039(s,place)&&r.energy>1&&['work','visit','avoid','confront'].includes(r.purpose))
   redirect039(s,scout,place,'search039')
 }
}
function redirect039(s,i,to,purpose){
 const r=s.town[i],l=r.leg
 l.to=to;l.end=l.start+roadCost(s,l.from,to);r.purpose=purpose
}
function deadline039(f){
 return Math.max(f.day+3,(f.copy?.day??f.day)+1)+(f.talk?1:0)
}
function evening039(s){
 for(const f of s.shadows){
  if(f.closed)continue
  const {scout,place,target,a}=f,r=s.town[scout]
  if(!f.log&&townWhere(s,scout)===place&&clear039(s,place)&&r.purpose==='search039'){
   f.log={by:scout,day:s.day}
   r.energy=Math.max(0,r.energy-1)
   townRemember(s,scout,'log039',target,place)
  }
  if(!f.copy&&f.log&&s.day>f.log.day&&clear039(s,33)){
   f.copy={by:scout,day:s.day}
   townRemember(s,scout,'copy039',a,33)
  }
  if(f.log&&f.copy&&s.day>=deadline039(f)){
   const publish=townLike(s,scout,f.lie?a:target)<=0&&r.story.nerve>=3
   finish039(s,f,publish?3:4,scout)
  }
 }
}
function finish039(s,f,k,by){
 const {a,b,target,lie}=f,culprit=lie?b:target
 f.closed={day:s.day,k,by}
 const publicRecord=k===3
 if(publicRecord){
  townBond(s,target,a,lie?-2:-1)
  if(lie)townBond(s,b,a,-2)
  s.town[culprit].mood=-3
  if(by===-1){
   source036(s,lie?target:a,'record039',culprit,33)
   s.town[lie?target:a].rapport++
   s.town[culprit].rapport=0
  }
 }else{
  townBond(s,target,a,2);townBond(s,a,target,1)
  for(const i of [target,a]){
   const r=s.town[i]
   if(by===-1)r.rapport++
   if(r.done==null)r.progress++
  }
 }
 townRemember(s,by<0?target:by,publicRecord?'recorded039':'peace039',culprit,by<0?s.place:townWhere(s,by))
}
function orders039(s,f){
 if(!f||f.closed||s.visit||!pressReady036(s)||!clear039(s,s.place))return []
 const ids=[]
 if(!f.log&&s.place===f.place)ids.push(0)
 if(!f.copy&&s.place===33)ids.push(1)
 if(f.talk<2&&townCanMeet(s,f.a,30))ids.push(2)
 if(f.log&&f.copy){
  if(s.place===33)ids.push(3)
  if(townCanMeet(s,f.target,30))ids.push(4)
 }
 return ids
}
function move039(s,id){
 const f=s.shadows[Math.floor((id-110000)/10)],k=id%10
 if(!orders039(s,f).includes(k))return false
 const end=roadNow(s)+30
 kbugTick(s,(end-1)/60);valleyLedger(s).spent=(end-s.hour*60)/60
 s.log.push(id)
 if(k<2)f[k?'copy':'log']={by:-1,day:s.day}
 if(k===2){
  f.talk++
  if(f.talk===2){townBond(s,f.a,f.target,1);f.truce=true}
 }
 if(k>=3)finish039(s,f,k,-1)
 else townRemember(s,f.a,['log039','copy039','talk039'][k],f.target,s.place)
 const i=k>=3?f.target:f.a
 event(s,'town',i,s.town[i].diary.length-1)
 kbugTick(s,end/60)
 return true
}
