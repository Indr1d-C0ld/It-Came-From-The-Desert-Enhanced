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
  function go(s,to){return to&&(to===s.place||decide(s,(roadRoute(s,to).via?600:500)+to))}
  window.moveDay=(s,d)=>{
   for(let j=0;j<110;j++){
    if(d===16?s.phase===2:s.day+1===d&&valleyReady(s))return
    const o=options(s)
    const patrol=o.find(i=>i>150&&i<=405&&patrolRun(patrolPlan(s.seed,s.day),i-150).groups.every(g=>g.target))
    check(decide(s,s.phase===1?10+s.answers[chapter(s)]:patrol??(o.includes(7)?7:o.includes(51)?51:o.includes(33)?33:o[0])),'advance')
   }
   throw Error('unreachable '+d)
  }
  const tally={cases:0,lie:0,scout:0,public:0,private:0,away:0,restored:0,open:0,talk:0,doc:0,peace:0}
  let example
  for(let seed=0;seed<90;seed++){
   const s=startGame(seed),f=s.shadows[0]
   check(decide(s,options(s)[0]),"opening")
   const u=structuredClone(s)
   if(go(u,townWhere(u,f.a))&&decide(u,110002)&&decide(u,110002)){
    check(!decide(u,110002),'question limit');verify(u);tally.talk++
   }
   const c=structuredClone(s)
   if(go(c,f.place)&&decide(c,110000)&&go(c,33)&&decide(c,110001)){
    const d=structuredClone(c)
    if(go(d,townWhere(d,f.target))&&decide(d,110004)){
     verify(d);check(!decide(d,110003),'settled');tally.peace++
    }
    const pre=structuredClone(c)
    if(decide(c,110003)){
     check(!decide(c,110003)&&!decide(c,110004),'double');verify(c);tally.doc++
     if(f.lie&&!example)example=pre
    }
   }
   moveDay(s,16)
   check(s.shadows.length===3,'arcs')
   for(const v of s.shadows){
    tally.cases++;if(v.lie)tally.lie++
    if(v.refuge)tally.away++
    if(v.log?.by===v.scout)tally.scout++
    if(v.closed){
     check(v.closed.by===v.scout&&v.log&&v.copy,'investigator')
     tally[v.closed.k===3?'public':'private']++
     if(v.restored===v.closed.day+1)tally.restored++
    }else tally.open++
   }
   if(seed%10===0)verify(s)
  }
  check(example&&tally.talk&&tally.peace&&tally.private&&tally.public,'coverage '+JSON.stringify(tally))
  state=example;draw()
  return tally
 }))
 await p.locator('nav button').filter({hasText:'Le ombre'}).first().click()
 await p.screenshot({path:'inchiesta039.png'})
 await p.click('[data-shadow="3"]')
 assert(await p.locator('#files038 aside').innerText().then(x=>x.includes('CHIUSA')))
 await p.click('#files038 header button')
 const before=await p.evaluate(()=>JSON.stringify(state))
 await p.click('#save');await p.reload();await p.click('#load')
 assert.equal(await p.evaluate(()=>JSON.stringify(state)),before)
 await p.setViewportSize({width:375,height:740})
 await p.evaluate(()=>{it=false;draw();archive038(-1)})
 assert(await p.evaluate(()=>portal.scrollWidth<=portal.clientWidth+1))
 assert.deepEqual(errors,[])
 }finally{await b.close()}
})()
