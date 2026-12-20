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
  const counts={fires:0,warning:0,missing:0,friend:0,loss:0,doc:0,radio:0,comfort:0,private:0,printed:0,feuds:0}
  window.examples=[]
  for(let seed=0;seed<40;seed++){
   const s=startGame(seed)
   for(const a of s.alarms){
    const k=a.room,base=120000+10*k
    moveDay(s,a.day+1)
    const w=structuredClone(s)
    check(decide(w,1102),'warning')
    moveDay(w,a.day+2)
    check(w.legacies[k].how==='call','safe')
    counts.fires++
    moveDay(s,a.day+2)
    const f=s.legacies[k]
    if(f.stage==='missing'){
     counts.missing++
     if(w.alarms.find(x=>x.room===k).result==='lost035')counts.warning++
     const d=structuredClone(s)
     if(go(d,f.home)&&decide(d,base)){
      check(d.legacies[k].how==='doc'&&!decide(d,base),'saved');counts.doc++;verify(d)
     }
     const u=structuredClone(s)
     if(decide(u,base+1)){
      check(u.legacies[k].how==='radio'&&u.valley.stock===s.valley.stock-1,'radio')
      counts.radio++;verify(u)
     }
     moveDay(s,a.day+3)
     if(f.stage==='dead')counts.loss++
     else {check(f.how==='friend','rescue');counts.friend++}
    }
    const c=structuredClone(s)
    if(go(c,townWhere(c,f.heir))&&decide(c,base+3)){verify(c);counts.comfort++}
    const h=structuredClone(s)
    if(!go(h,f.home))continue
    const before=structuredClone(h)
    if(!decide(h,base+2))continue
    check(!decide(h,base+2),'duplicate item')
    if(!examples[k]||f.stage==='dead'&&examples[k].legacies[k].stage!=='dead')examples[k]=before
    for(const n of [4,5]){
     const v=structuredClone(h)
     if(go(v,n===4?townWhere(v,f.heir):33)&&decide(v,base+n)){
      check(!decide(v,base+n)&&!orders040(v,v.legacies[k]).length,'repeat')
      counts[n===4?'private':'printed']++;verify(v)
     }
    }
   }
   moveDay(s,16);verify(s)
   check(s.town.map((_,i)=>epilogue040(s,i)).every(t=>t&&!t.includes('undefined')),'credits')
   counts.feuds+=s.legacies.filter(f=>f.feud).length
   window.finale=s
  }
  check(examples.filter(Boolean).length===3&&counts.loss+counts.friend===counts.missing,'coverage')
  check(rooms040.every(x=>x.palette.length===256&&atob(x.data).length===64000),'art')
  check(Object.values(counts).every(n=>n>0),'branch coverage')
  return counts
 }))
 for(const k of [0,1,2]){
  await p.evaluate(k=>{state=structuredClone(examples[k]);draw();open040(k)},k)
  await p.screenshot({path:'stanza040-'+k+'.png'})
  const canvas=p.locator('#night040 canvas'),bounds=await canvas.boundingBox()
  await canvas.click({position:{x:bounds.width*[.29,.62,.53][k],y:bounds.height*[.78,.87,.79][k]}})
  assert.equal(await p.locator('[data-legacy="2"]').count(),0)
  assert(await p.evaluate(k=>!!state.legacies[k].taken,k))
  await p.screenshot({path:'ricordo040-'+k+'.png'})
  await p.click('#night040 header button')
 }
 await p.evaluate(()=>sessionStorage.setItem("final040",JSON.stringify(finale)))
 const before=await p.evaluate(()=>JSON.stringify(state))
 await p.click('#save');await p.reload();await p.click('#load')
 assert.equal(await p.evaluate(()=>JSON.stringify(state)),before)
 await p.evaluate(()=>{state=JSON.parse(sessionStorage.getItem("final040"));draw()})
 await p.locator('nav button').filter({hasText:'Epiloghi del paese'}).click()
 assert.equal(await p.locator('.credits aside').count(),38)
 await p.screenshot({path:'epiloghi040.png'})
 await p.setViewportSize({width:375,height:740})
 await p.evaluate(()=>{portal.close();it=false;draw();open040(0)})
 assert(await p.evaluate(()=>portal.scrollWidth<=portal.clientWidth+1))
 assert.deepEqual(errors,[])
 }finally{await b.close()}
})()
