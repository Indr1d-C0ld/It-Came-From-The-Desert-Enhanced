const assert=require('node:assert/strict')
const {chromium}=require('playwright-core')
;(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROMIUM_PATH??'/usr/bin/chromium',args:['--disable-dev-shm-usage']})
 try{
 const p=await b.newPage({viewport:{width:1140,height:755},reducedMotion:'reduce'}),errors=[]
 p.setDefaultTimeout(5000)
 p.on('pageerror',e=>{errors.push(e.message);if(errors.length<3)console.error(e.message.slice(0,200))})
 const prefix='file://'+process.cwd()+'/'
 await p.goto(prefix+'LeVociDellaNotte.html')
 assert.equal(await p.evaluate(()=>storageKey),'town042-v1')
 const stats=await p.evaluate(()=>{
  function check(k,msg){if(!k)throw Error(msg)}
  window.moveDay=(s,d)=>{
   for(let j=0;j<110;j++){
    if(d===16?s.phase===2:s.day+1===d&&valleyReady(s))return
    const o=options(s)
    const patrol=o.find(i=>i>150&&i<=405&&patrolRun(patrolPlan(s.seed,s.day),i-150).groups.every(g=>g.target))
    check(decide(s,s.phase===1?10+s.answers[chapter(s)]:patrol??(o.includes(7)?7:o.includes(51)?51:o.includes(33)?33:o[0])),'advance')
   }
   throw Error('unreachable '+d)
  }
  const counts={call037:0,date037:0,cold037:0,support037:0,local035:0,lost035:0,relay:0,rift:0,pact:0,miss:0,help:0,clash:0,flight:0,rescue:0,done:0,secret:0,betrayed:0,protect:0,sent:0}
  const dossiers=residents.map(()=>new Set()),met=new Set(),paths=residents.map(()=>new Set())
  for(let seed=0;seed<304;seed++){
   const s=startGame(seed),i=(seed+Math.floor(seed/38))%38
   s.town.forEach((v,j)=>dossiers[j].add(JSON.stringify(v.story)))
   check(s.town.every(v=>visibleSites.includes(v.story.clue)),'site');check(s.town.length===38,'cast')
   for(let d=0;d<15;d++){
    const q=s.kbug,r=s.town[i]
    if(d===0){
     const here=townWhere(s,i)
     if(here!==s.place&&roadRoute(s,here).minutes<=180)check(decide(s,(roadRoute(s,here).via?600:500)+here),'trip')
     for(const code of [800+i,850+i,900+i])if(townOrders(s,i).includes(code))check(decide(s,code)&&!decide(s,code),'action '+code)
     if(r.shared!=null)met.add(i)
    }
    if(d===1&&r.shared!=null){
     const rival=townWhere(s,r.conflict)
     if(rival!==s.place&&roadRoute(s,rival).minutes<=270)check(decide(s,(roadRoute(s,rival).via?600:500)+rival),'rival')
     if(townCanMeet(s,r.conflict,30)){
      if(seed%2===0)check(decide(s,950+i)&&!decide(s,950+i)&&r.betrayed&&!decide(s,1000+i),'betrayal')
      else check(decide(s,1000+i)&&!decide(s,1000+i)&&r.delivered===1,'letter')
     }
    }
    moveDay(s,d+2)
    if(q.done.includes('local'))check(q.local>=5&&s.town[q.local].diary.some(n=>n.day===d&&n.what==='rescue'),'volunteer')
   }
   for(const [j,r] of s.town.entries()){
    check(r.energy>=0&&r.energy<=5&&Math.abs(r.mood)<=3,'limits')
    check(r.diary.filter(n=>n.what==='done').length<=1,'duplicate')
    check(new Set(r.diary.map(n=>n.day)).size===15,'days')
    paths[j].add(r.diary.map(n=>n.place).join('-'))
    for(const n of r.diary){
     if(Object.hasOwn(counts,n.what))counts[n.what]++
     check(visibleSites.includes(n.place),'place '+n.place)
    }
   }
   check(s.alarms.length===3&&s.alarms.every(x=>x.result),'all incidents');check(decide(s,700)&&JSON.stringify(recover({seed,version:2,log:s.log}))===JSON.stringify(s),'replay '+seed)
  }
  check(dossiers.every(a=>a.size===304),'profiles');check(met.size===38&&counts.rescue>0&&counts.sent>0,'coverage')
  check(counts.protect+counts.betrayed===counts.secret,'confidences')
  reset(827);moveDay(state,6);draw();openTown(0)
  return {...counts,minDossiers:Math.min(...dossiers.map(a=>a.size)),met:met.size,minPaths:Math.min(...paths.map(p=>p.size))}
 })
 console.log(stats)
 await p.screenshot({path:'dossier037.png'})
 await p.locator('#town-book header button').filter({hasText:'Star'}).click()
 await p.screenshot({path:'star037.png'})
 await p.locator('dialog[open]').getByText('Segui ',{exact:false}).filter({visible:true}).first().click()
 assert(await p.locator('#town-book').isVisible())
 await p.evaluate(()=>{portal.close();reset(827);let i=state.town.findIndex((r,i)=>townWhere(state,i)===state.place&&r.leg.start>=660);if(i<0){i=10;act(500+townWhere(state,i))}openTown(i)})
 await p.locator('[data-town]').first().click()
 await p.locator('#town-book header button').last().click()
 const before=await p.evaluate(()=>JSON.stringify(state))
 await p.click('#save')
 await p.evaluate(()=>reset(407))
 await p.click('#load')
 assert.equal(await p.evaluate(()=>JSON.stringify(state)),before)
 await p.setViewportSize({width:390,height:740})
 await p.evaluate(()=>{it=false;draw();openTown(8)})
 assert(await p.evaluate(()=>portal.scrollWidth<=portal.clientWidth+1))
 assert.deepEqual(errors,[])
 }finally{await b.close()}
})()
