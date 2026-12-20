const $=q=>document.querySelector(q),ctx=$('#pic').getContext('2d',{alpha:false})
const cfg=window.patrolConfig,card=cfg||{day:8,seed:195707,hit:2,ammo:2}
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let scene=0,layerKey=0,t=0,last=0,mode='intro',code=0,unit=0,hour=0
const T=(a,b)=>it?a:b
/*ACTORS*/
const bg=backs[0],raw=atob(bg.data),office=ctx.createImageData(320,200)
for(let i=0;i<64000;i++){
 const j=raw.charCodeAt(i)*3,x=i%320,y=i/320|0
 const f=.66+.07*(5-Math.floor((Math.abs(x-178)+Math.abs(y-88))/55)+((x^y)&1))
 for(let c=0;c<3;c++)office.data[i*4+c]=bg.palette[j+c]*f
 office.data[i*4+3]=255
}
function play(src){if(audio){const a=new Audio('data:audio/wav;base64,'+src);a.volume=.24;a.play().catch(()=>{})}}
let plan=patrolPlan(card.seed,card.day)
const pen=$('#map').getContext('2d',{alpha:false}),topo=pen.createImageData(640,400)
const inks=['191324','412337','eeb875','c38856','704738','8c4c34','ab623e','426a72'].map(x=>x.match(/../g).map(c=>parseInt(c,16)))
const base=atob(map)
for(let i=0;i<base.length;i++)topo.data.set([...inks[base.charCodeAt(i)],255],4*i)
const sprites=icons.map(s=>{
 const c=document.createElement('canvas');c.width=s.w;c.height=s.h
 const g=c.getContext('2d'),buf=g.createImageData(s.w,s.h),raw=atob(s.data)
 for(let i=0;i<raw.length;i++){
  const v=raw.charCodeAt(i)
  if(v!==s.key)buf.data.set([...bg.palette.slice(v*3,v*3+3),255],4*i)
 }
 g.putImageData(buf,0,0);return c
})
function center(id){
 const [x,y,u,v]=places[id].rect
 return [(x+u)>>1,(y+v)>>1]
}
const name=id=>places[id][it?'it':'en'],target=i=>(code>>(2*i))&3
function dot(x,y,w,h,c){pen.fillStyle=c;pen.fillRect(Math.round(x),Math.round(y),w,h)}
const black='#191324',gold='#ffd679',mint='#85ffd1',red='#ff5937'
const font=['111101101101111','010110010010111','111001111100111','111001111001111']
function number(n,x,y,c){
 for(let j=0;j<15;j++)if(font[n][j]==='1')dot(x+2*(j%3),y+2*(j/3|0),2,2,c)
}
function render(){
 if(mode==='intro'){ctx.putImageData(office,0,0);animateActor(0);t++;return}
 pen.putImageData(topo,0,0)
 if(it){
  dot(580,352,48,37,'#eeb875');pen.fillStyle='#412337';pen.font='8px monospace'
  ;['Asfalto','Sterrato','Ferrovia','Oleodotto'].forEach((v,j)=>pen.fillText(v,582,360+j*9))
 }
 const [a,b]=center(32),r=patrolRun(plan,code,mode==='plan'?6:hour)
 for(let i=0;i<4;i++){
  if(!target(i))continue
  const [x,y]=center(plan.sites[target(i)-1].id)
  const len=Math.max(1,Math.hypot(a-x,b-y)/7|0)
  for(let j=0;j<len;j++){
   const v=(j+(t%8)/8)/len
   dot(a+(x-a)*v,b+(y-b)*v,4,4,black);dot(a+(x-a)*v+1,b+(y-b)*v+1,2,2,mint)
  }
  const f=mode==='plan'?.38+.15*i:Math.min(1,hour/3)
  pen.drawImage(sprites[i],Math.round(a+(x-a)*f-24+i*12),Math.round(b+(y-b)*f-26))
 }
 dot(a-6,b-6,13,13,black);dot(a-4,b-4,9,9,mint);dot(a-2,b-2,5,5,black)
 plan.sites.forEach(({id,need},j)=>{
  const [x,y]=center(id),c=r?.scores[j]>=need?mint:red
  const radius=14+(t%12)
  for(const d of [-1,1])for(const e of [-1,1]){
   dot(x+d*radius-(d>0?6:0),y+e*radius,7,2,black)
   dot(x+d*radius,y+e*radius-(e>0?6:0),2,7,black)
  }
  dot(x-10,y-10,21,21,black);dot(x-8,y-8,17,17,c);number(j+1,x-3,y-5,black)
  const offset=mode==='run'?hour*3:0
  if(c!==mint)pen.drawImage(sprites[4],x+27-offset,y-9+(t%4<2?1:0))
 })
 t++
}
function assign(i,v){
 if(mode!=='plan')return
 code=(code&~(3<<(2*i)))|(v<<(2*i));unit=(i+1)%4;play(click);ui();render()
}
function ui(){
 document.documentElement.lang=T('it','en')
 $('strong').textContent=T('NOTTE ','NIGHT ')+(card.day+1)+'   /   '+(15+hour)+':00'
 $('#lang').textContent=T('EN','IT');$('#motion').textContent=moving?T('Ferma','Still'):T('Anima','Animate')
 $('#sound').textContent='Audio '+(audio?'ON':'OFF')
 $('#back').textContent=cfg?T('Annulla','Cancel'):T('Ricomincia','Restart')
 $('#intro').hidden=mode!=='intro';$('#board').hidden=mode==='intro'
 $('#intro b').textContent=T('SCERIFFO','SHERIFF')
 $('#intro p').textContent=call[it?0:1]
 $('#start').textContent=T('Apri la carta','Open map')
 if(mode==='intro')return
 const edit=mode==='plan',running=mode==='run'
 const r=patrolRun(plan,code,mode==='plan'?6:hour)
 $('h2').textContent=edit?T('Quattro squadre','Four squads'):running?T('Pattuglie in marcia','Patrols on the move'):T('Rapporto serale','Evening report')
 $('#instruction').textContent=edit?T('Scegli una destinazione per ogni squadra. Somma i punti per raggiungere la quota di ogni presidio. Se li difendi tutti con una squadra in riserva, recuperi una carica (max 4).','Choose destinations. Add squad points to meet each post’s quota. Hold every post with a squad in reserve to recover one charge (max 4).'):T('Ogni ora le pattuglie consumano le scorte. Segui i punti accumulati sulla carta.','Patrols use supplies each hour. Follow the scores on the map.')
 $('#places').replaceChildren()
 plan.sites.forEach(({id,need},j)=>{
  const b=document.createElement('button');b.className='site';b.textContent=(j+1)+' · '+name(id)
  const v=document.createElement('em'),score=r?.scores[j]||0
  v.textContent=score+'/'+need;v.className=score>=need?'ok':'';b.append(v)
  b.disabled=!edit;b.onclick=()=>assign(unit,j+1);$('#places').append(b)
 })
 $('#groups').replaceChildren()
 for(let i=0;i<4;i++){
  const label=document.createElement('label'),s=document.createElement('select')
  label.append(sprites[i],s);s.id='unit'+i;s.disabled=!edit
  const prefix=String.fromCharCode(65+i)+'  +'+Math.floor(5/patrolData.rates[i])+'   '
  const labels=[T('Riserva','Reserve'),...plan.sites.map(({id},j)=>(j+1)+' · '+name(id).replace('Allevamento di cavalli Cook','Cook').replace('Armeria della Guardia Nazionale','Armeria').replace('National Guard Armory','Armory'))]
  labels.forEach((v,j)=>s.add(new Option(prefix+v,j)))
  s.value=target(i);s.onchange=()=>{assign(i,+s.value);$('#unit'+i).focus()}
  $('#groups').append(label)
 }
 const forecast=patrolRun(plan,code)
 $('#result').textContent=edit?T('Prossimo clic sulla carta • Squadra ','Next map click • Squad ')+String.fromCharCode(65+unit):T('Presidi ','Posts ')+r.held+'/'+plan.sites.length
 if(forecast&&!running)$('#result').textContent+=T(' • Danni −',' • Damage −')+Math.min(card.hit,forecast.block)+(forecast.supply&&card.ammo<4?T(' • Carica +1',' • Charge +1'):'')
 $('#clear').hidden=running;$('#clear').textContent=edit?T('Azzera','Clear'):T('Modifica','Edit')
 $('#go').disabled=!code
 $('#go').textContent=edit?T('Simula 6 ore','Simulate 6 hours'):running?T('Salta','Skip'):cfg?T('Conferma ordini','Confirm orders'):T('Notte seguente','Next night')
}
function change(next){
 mode=next;hour=mode==='done'?6:0;t=0;last=performance.now();ui();render()
}
$('#map').onclick=e=>{
 if(mode!=='plan')return
 const rect=e.currentTarget.getBoundingClientRect()
 const distances=plan.sites.map(({id})=>{const [x,y]=center(id);return Math.hypot(x-e.offsetX*640/rect.width,y-e.offsetY*400/rect.height)})
 const nearest=Math.min(...distances)
 if(nearest<40)assign(unit,distances.indexOf(nearest)+1)
}
$('#start').onclick=()=>{play(click);change('plan')}
$('#go').onclick=()=>{
 play(bell)
 if(mode==='plan')change(moving?'run':'done')
 else if(mode==='run')change('done')
 else if(cfg)parent.closePatrol(window,150+code,it,audio)
 else{card.day=card.day===14?8:card.day+1;plan=patrolPlan(card.seed,card.day);code=unit=0;change('plan')}
}
$('#clear').onclick=()=>{if(mode==='plan')code=0;unit=0;change('plan')}
$('#lang').onclick=()=>{it=!it;ui();render()}
$('#motion').onclick=()=>{moving=!moving;if(!moving&&mode==='run')change('done');else ui()}
$('#sound').onclick=()=>{audio=!audio;ui();play(click)}
$('#back').onclick=()=>{if(cfg)parent.closePatrol(window,0,it,audio);else{code=unit=0;change('intro')}}
function loop(now){
 if(moving&&now-last>=85){
  last=now
  if(mode==='run'&&t%7===0){
   if(++hour===6)change('done')
   else ui()
  }
  render()
 }
 requestAnimationFrame(loop)
}
change('intro');requestAnimationFrame(loop)
