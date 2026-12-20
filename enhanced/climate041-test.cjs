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
  function replay(s){check(JSON.stringify(recover({seed:s.seed,log:s.log,version:2}))===JSON.stringify(s),'replay '+s.seed)}
  function go(s,to){return to&&(to===s.place||decide(s,(roadRoute(s,to).via?600:500)+to))}
  function step(s){
   const o=options(s)
   return decide(s,s.phase===1?10+s.answers[chapter(s)]:o.includes(7)?7:o.includes(51)?51:o.includes(33)?33:o[0])
  }
  const tally={weather:[0,0,0,0],repeat:0,calm:0,delay:0,rest:0,nerve:0,care:0}
  let sample
  for(let seed=0;seed<76;seed++){
   const s=startGame(seed),i=seed%38,r=s.town[i]
   const traits=s.town.map(v=>({...v.mind}))
   const overnight=()=>{
    const d=s.day
    for(let n=0;n<40&&!s.visit&&s.day===d;n++)check(step(s),'advance')
   }
   for(let d=0;d<6;d++){
    for(const h of [9,15,21])tally.weather[weather041(s,h)]++
    if(!r.home||r.home.items.length<3){
     if(go(s,townWhere(s,i))){
      if(!r.rapport)decide(s,800+i)
      decide(s,1600+i)
     }
    }
    overnight()
    if(s.visit){
     if(!r.home){
      check(decide(s,1700)&&decide(s,1701)&&decide(s,1703),'first')
     }else{
      const before=structuredClone(s),old=structuredClone(r.file),stress=r.mind.stress
      check(!decide(s,1700)&&!decide(s,1701),'no duplicate')
      check(decide(s,1704)&&!decide(s,1704),'listen')
      check(r.mind.stress===Math.max(0,stress-2),'pressure')
      check(decide(s,1702)&&decide(s,1703),'finish')
      check(r.home.visits===2&&r.home.items.length===3&&r.file.letter==='home','collect')
      check(r.file.start===old.start&&r.file.end===old.end&&r.file.to===old.to,'timeline')
      replay(s);tally.repeat++;if(stress)tally.calm++
      if(!sample||stress>sample.town[sample.visit.i].mind.stress)sample=before
     }
    }
   }
   s.town.forEach((v,j)=>{
    tally.nerve+=Number(v.mind.nerve!==traits[j].nerve)
    tally.care+=Number(v.mind.care!==traits[j].care)
    tally.delay+=v.diary.filter(n=>n.what==='delay041').length
    tally.rest+=v.diary.filter(n=>n.what==='rest041').length
   })
  }
  check(tally.weather.every(Boolean)&&tally.repeat&&tally.calm&&tally.nerve&&tally.care&&tally.delay&&tally.rest,JSON.stringify(tally))
  state=sample;moving=true;draw()
  return tally
 }))
 const canvas=p.locator('#room037 article canvas').first()
 const snapshot=()=>canvas.evaluate(c=>c.toDataURL())
 const start=await snapshot()
 await p.waitForTimeout(420)
 assert.notEqual(await snapshot(),start)
 await p.screenshot({path:'ritorno041.png'})
 await p.getByText('Resta ad ascoltare',{exact:false}).click()
 await p.locator('#room037 .row button').last().click()
 await p.locator('#room037 aside button').click()
 const old=await p.evaluate(()=>JSON.stringify(state))
 await p.click('#save');await p.reload();await p.click('#load')
 assert.equal(await p.evaluate(()=>JSON.stringify(state)),old)
 await p.evaluate(()=>scrollTo(0,0));await p.screenshot({path:'meteo041.png'})
 await p.click('#forecast041');assert(await p.locator('dialog[open]').getByText('KBUG • Bollettino della valle').isVisible())
 assert.deepEqual(errors,[])
 }finally{await b.close()}
})()
