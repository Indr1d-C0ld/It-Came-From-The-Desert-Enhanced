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
  function step(s){
   const o=options(s)
   return decide(s,s.phase===1?10+s.answers[chapter(s)]:o.includes(7)?7:o.includes(51)?51:o.includes(33)?33:o[0])
  }
  const tally={cases:0,correct:0,incorrect:0,star:0,copy:0,intercept:0,lab:0,private:0,coerce:0,changed:0,shortcuts:0,photos:0}
  const icons=new Set()
  for(let i=0;i<38;i++)icons.add(icon038(i).toDataURL())
  check(icons.size===38,'icons')
  for(const a of visibleSites)for(const b of visibleSites){
   const route=route038(a,b),path=[a,...route.via,b]
   check(path.slice(1).reduce((sum,v,j)=>sum+journeyTable[path[j]][v],0)===route.min,'route')
   if(route.via.length)tally.shortcuts++
   for(const k of visibleSites)check(route.min<=route038(a,k).min+route038(k,b).min,'minimum')
  }
  let example
  for(let seed=0;seed<190;seed++){
   const s=startGame(seed),i=seed%38,r=s.town[i],base=100000+i*10
   if(!go(s,townWhere(s,i))||!decide(s,800+i)||!decide(s,1600+i))continue
   for(let j=0;j<20&&!s.visit&&!s.day;j++)check(step(s),'morning')
   if(!s.visit)continue
   const missing=seed%3
   for(let k=0;k<3;k++)if(k!==missing)check(decide(s,1700+k),'visit')
   check(decide(s,1703),'exit')
   tally.cases++
   const f=r.file
   check(f&&!!f.letter===(missing!==2)&&!!f.photo===(missing!==1),'file')
   if(!f.letter){
    const c=structuredClone(s)
    if(go(c,townWhere(c,r.story.partner))&&decide(c,base+1)){verify(c);tally.copy++}
   }
   if(!f.photo||!f.letter){
    if(!go(s,33)||!decide(s,base+(f.photo?2:0)))continue
    if(f.photo==='star')tally.star++;else tally.intercept++
    check(!decide(s,base)&&!decide(s,base+2),'duplicate')
   }
   const ok=valid038(s,i)
   const wrong=structuredClone(s)
   if(decide(wrong,base+(ok?5:4))){
    check(!wrong.town[i].file.solved,'wrong')
    tally.incorrect++;verify(wrong)
   }
   if(!decide(s,base+(ok?4:5)))continue
   check(f.solved&&!decide(s,base+4)&&!decide(s,base+5),'alibi');tally.correct++
   if(!go(s,r.story.clue)||!decide(s,base+3))continue
   check(!decide(s,base+3)&&f.item.place===s.place,'item');tally.photos++
   if(!example&&!ok)example=structuredClone(s)
   for(const k of [6,7,8]){
    const c=structuredClone(s),p=k===6?26:townWhere(c,k===7?i:r.story.partner)
    if(!go(c,p))continue
    const before=structuredClone(c)
    if(!decide(c,base+k))continue
    check(!orders038(c,i).length&&!decide(c,base+k),'closed')
    verify(c)
    if(k===6){
     tally.lab++
     kbugTick(before,20);kbugTick(c,20)
     if(before.colony.wave.result===2&&c.colony.wave.result===1)tally.changed++
    }
    if(k===7)tally.private++
    if(k===8){check(!ok&&c.ammo===before.ammo+1&&c.wire.at(-1).kind==='pressure038','pressure');tally.coerce++}
   }
  }
  check(tally.lab&&tally.changed&&tally.private&&tally.coerce&&tally.copy&&tally.star&&tally.intercept,'coverage '+JSON.stringify(tally))
  state=example;draw();archive038()
  return tally
 }))
 await p.screenshot({path:'reperto038.png'})
 await p.locator('#files038 header button').click()
 const before=await p.evaluate(()=>JSON.stringify(state))
 await p.click('#save');await p.reload();await p.click('#load')
 assert.equal(await p.evaluate(()=>JSON.stringify(state)),before)
 await p.setViewportSize({width:375,height:740})
 await p.evaluate(()=>{it=false;draw();archive038()})
 assert(await p.evaluate(()=>portal.scrollWidth<=portal.clientWidth+1))
 assert.deepEqual(errors,[])
 }finally{await b.close()}
})()
