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
 console.log(await p.evaluate(()=>{
  function check(v,msg){if(!v)throw Error(msg)}
  function verify(s){check(JSON.stringify(recover({seed:s.seed,log:s.log,version:2}))===JSON.stringify(s),'replay '+s.seed)}
  function step(s){
   const o=options(s)
   return decide(s,s.phase===1?10+s.answers[chapter(s)]:o.includes(7)?7:o.includes(51)?51:o.includes(33)?33:o[0])
  }
  function drive(s,j){return s.dark.at===j||decide(s,1802+j)}
  const counts={nights:0,phone:0,warn:0,tip:0,tail:0,exposed:0,private:0,publish:0,ants:0,refuel:0,final:0}
  for(let seed=0;seed<60;seed++){
   const s=startGame(seed)
   for(let d=0;d<(seed<5?15:1);d++){
    check(s.day===d,'day')
    for(let x=0;x<18&&!s.dark;x++){
     if(!s.out042&&valleyReady(s))check(decide(s,1800),'plan')
     check(step(s),'step')
    }
    check(s.dark&&s.dark.time===0&&!decide(s,7)&&!decide(s,1800),'isolation '+seed+' '+d)
    counts.nights++
    const n=s.dark
    if(decide(s,1811)){counts.phone++;check(!decide(s,1811),'phone repeat')}
    if(n.at!==n.risk){
     const u=structuredClone(s)
     if(decide(u,1806+n.risk)){check(u.dark.extra===30,'ants');counts.ants++}
    }
    for(const [j,pair] of n.pairs.entries()){
     const phone=structuredClone(s)
     if(decide(phone,1817+j)){
      check(!decide(phone,1817+j)&&guests042(phone.dark.pairs[j],pair.arrive).length===0,'cancel')
      counts.warn++;verify(phone)
     }
     const u=structuredClone(s)
     if(drive(u,pair.to)){
      while(u.dark.time<pair.arrive)check(decide(u,1810),'wait')
      if(decide(u,1813)&&u.dark.pairs[j].exposed){counts.exposed++;verify(u)}
     }
     const v=structuredClone(s)
     if(!drive(v,pair.from)||!decide(v,1812))continue
     counts.tail++
     check(v.dark.time===pair.arrive&&v.dark.at===pair.to,'arrival')
     check(decide(v,1813)&&!decide(v,1813)&&v.dark.pairs[j].heard,'overhear')
     const w=structuredClone(v)
     check(decide(v,1820+j)&&!decide(v,1820+j)&&!decide(v,1830+j),'private')
     counts.private++;verify(v)
     if(drive(w,1)&&decide(w,1830+j)){
      check(!decide(w,1820+j)&&w.wire.at(-1).kind==='press042','publish')
      counts.publish++;verify(w)
      if(s.day<14&&s.day%5!==4){
       check(decide(w,1801)&&decide(v,1801),'close')
       check(w.nights.at(-1).tip&&w.kbug.watch.power===v.kbug.watch.power+2,'watch')
       counts.tip++;verify(w)
      }
     }
    }
    if(n.pairs[0])drive(s,n.pairs[0].to)
    if(decide(s,1816))counts.refuel++
    while(decide(s,1810))check(n.time<=180,'midnight')
    const cost=tired042(n)
    check(decide(s,1801)&&!s.dark,'exit')
    if(s.phase===1)check(step(s),'chapter')
    if(d===14){check(s.phase===2,'last');counts.final++}
    else check(s.day===d+1&&valleyTime(s)*60===cost,'fatigue '+valleyTime(s)+' '+cost)
   }
   verify(s)
  }
  check(Object.values(counts).every(Boolean),'coverage '+JSON.stringify(counts))
  return counts
 }))
 await p.locator('nav button').filter({hasText:'Gente del posto'}).click()
 await p.locator('.directory button').filter({hasText:'Norma'}).click()
 await p.locator('#town-book .tools button').filter({hasText:'Sulla mappa'}).first().click()
 await p.locator('#field button').filter({hasText:/Dirett|Vai •/}).first().click()
 if(await p.locator('#chart').isVisible())await p.click('#leave')
 const choose=t=>p.locator('nav button').filter({hasText:t}).first().click()
 await choose('Gente del posto')
 await p.locator('.directory button').filter({hasText:'Norma'}).click()
 await p.click('[data-town="808"]')
 await p.click('[data-town="1608"]')
 await p.locator('#town-book header button').last().click()
 await p.click('#save')
 await p.reload()
 await p.click('#load')
 await choose('Fai decollare')
 await choose('Aspetta')
 await choose('Aspetta')
 await p.waitForSelector('#room037')
 await p.click('#afterVisit042')
 await p.locator('#room037 .row button').first().click()
 await p.locator('#room037 .row button').nth(1).click()
 await p.locator('#room037 aside button').click()
 await p.waitForSelector('#street042')
 assert.equal(await p.evaluate(()=>state.dark.time),40)
 await p.click('[data-after="1811"]')
 await p.screenshot({path:'notte042.png'})
 await p.click('#nightSave042')
 const old=await p.evaluate(()=>JSON.stringify(state))
 await p.reload();await p.click('#load')
 assert.equal(await p.evaluate(()=>JSON.stringify(state)),old)
 await p.click('[data-after="1812"]')
 await p.click('[data-after="1813"]')
 await p.screenshot({path:'segreto042.png'})
 await p.setViewportSize({width:375,height:740})
 await p.getByText('Lingua • EN').click()
 assert(await p.evaluate(()=>portal.scrollWidth<=portal.clientWidth+1))
 await p.click('[data-after="1801"]')
 assert(await p.evaluate(()=>state.day===1&&state.town[8].home.items.length===2))
 await choose('Night notebook')
 await p.waitForSelector('#street042')
 assert.deepEqual(errors,[])
 }finally{await b.close()}
})()
