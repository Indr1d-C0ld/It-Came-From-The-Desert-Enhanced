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
  const met=new Set(),examples={}
  let booked=0,visited=0,canceled=0,guest=0,last=0
  for(let seed=0;seed<55;seed++){
   const s=startGame(seed)
   for(let d=0;d<15;d++){
    const i=(seed+7*d)%38,r=s.town[i]
    if(valleyReady(s)){
     const here=townWhere(s,i)
     if(here!==s.place)decide(s,(roadRoute(s,here).via?600:500)+here)
     decide(s,800+i)
     if(decide(s,1600+i)){
      booked++
      check(!decide(s,1600+i),'repeat')
     }
    }
    for(let n=0;n<60&&s.day===d&&s.phase!==2;n++){
     if(s.visit){
      visited++;met.add(i);if(s.visit.guest)guest++
      if(d===14)last++
      if(i===1||i===23||i===8||i===14||i===36||i===37)examples[i]??=structuredClone(s)
      if(visited<10)replay(s)
      const k=(d+seed)%3
      check(decide(s,1700+k)&&!decide(s,1700+k)&&!decide(s,7),'item')
      check(decide(s,1700+(k+1)%3)&&!decide(s,1700+(k+2)%3),'limit')
      check(decide(s,1703)&&!s.visit&&r.home.items.length===2,'exit')
     }else{
      const o=options(s)
      check(decide(s,s.phase===1?10+s.answers[chapter(s)]:o.includes(7)?7:o.includes(51)?51:o.includes(33)?33:o[0]),'step '+d)
     }
    }
    if(r.diary.some(x=>x.day===d&&x.what==='rain037'))canceled++
   }
   check(s.phase===2,'end');replay(s)
  }
  check(met.size===38&&visited+canceled===booked&&last>0,'coverage '+met.size+' '+booked+' '+visited+' '+canceled)
  window.show037=i=>{if(portal.open)portal.close();state=structuredClone(examples[i]);draw()}
  return {booked,visited,canceled,guest,last,met:met.size}
 }))
 for(const i of [1,8,14,23,36,37]){
  await p.evaluate(i=>show037(i),i)
  await p.locator('#room037 .row button').first().click()
  await p.waitForSelector('#room037 blockquote')
  await p.getByText('Guarda il ritratto alla parete').click()
  assert(await p.locator('#portrait039').isVisible())
  await p.screenshot({path:'visita041-'+i+'.png'})
  await p.locator('#room037 article canvas').first().click({position:{x:335,y:351}})
  await p.locator('#room037 aside button').click()
  assert(!await p.locator('#room037').count())
 }
 await p.setViewportSize({width:375,height:720})
 await p.evaluate(()=>{it=false;show037(8)})
 await p.locator('#room037 .row button').last().click()
 assert(await p.evaluate(()=>portal.scrollWidth<=portal.clientWidth+1))
 assert.deepEqual(errors,[])
 }finally{await b.close()}
})()
