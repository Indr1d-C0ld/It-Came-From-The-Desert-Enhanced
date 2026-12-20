const generators=[6,37,13]
function fuelChoices(s){
 if(!valleyReady(s)||valleyTime(s)>4.5)return []
 const day=s.day+1,range=fuelWindows[day],now=roadNow(s)
 if(s.place===31&&s.elmer&&range&&!s.fuelClub?.days.includes(day)&&now>=range[0]*60&&now+30<=range[1]*60)return [570]
 const i=generators.indexOf(s.place)
 return i>=0&&s.fuelClub?.left&&s.blocks[i]<4?[571+i]:[]
}
function fuelMove(s,id){
 if(!fuelChoices(s).includes(id))return false
 const v=valleyLedger(s),f=s.fuelClub??={days:[],left:0},until=roadNow(s)+30
 kbugTick(s,(until-1)/60)
 let n=50
 if(id===570){f.days.push(s.day+1);f.left++}
 else{
  const i=id-571
  n=Math.min(2,4-s.blocks[i]);s.blocks[i]+=n;f.left--
 }
 s.log.push(id);v.spent=(Math.round(v.spent*60)+30)/60
 event(s,'fuel',id,n)
 kbugTick(s,until/60)
 return true
}
function fuelLog(id,n){
 return id===570?T('Elmer • Nuova tanica da 50 unità.','Elmer • New 50-unit can.'):T('Generatore • ','Generator • ')+area(id-571)+' +'+n
}
function fuelPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La riserva di Elmer','Elmer’s Reserve')
 const left=s.fuelClub?.left||0,range=fuelWindows[s.day+1]
 if(s.phase===2)$('#brief').textContent+=T(' Serbatoio iniziale • ',' Starting tank • ')+(400+50*left+100*s.wins.filter(Boolean).length)+T(' unità, di cui ',' units, including ')+50*left+T(' da Elmer.',' from Elmer.')
 if(aiming||!valleyReady(s))return
 if(s.elmer&&range&&!s.fuelClub?.days.includes(s.day+1)){
  button(T('Passa da Elmer','Visit Elmer'),range[0]+':00–'+range[1]+':00 • 30 min',()=>{showMap.click();selectPlace(31)},true)
 }
 if(left)$('#report').textContent+=T(' • Taniche ',' • Cans ')+left
}
function fuelMap(s,id,line,e){
 const left=s.fuelClub?.left||0,day=s.day+1,range=fuelWindows[day]
 function link(txt,fn,enabled=true){
  const b=document.createElement('button');b.textContent=txt;b.disabled=!enabled;b.onclick=fn;e.append(b)
 }
 if(id===31&&s.elmer){
  if(range){
   line('strong',T('Tanica da 50 • ','50-unit can • ')+range[0]+':00–'+range[1]+':00')
   if(s.fuelClub?.days.includes(day))line('small',T('Scorta di oggi ritirata.','Today’s can collected.'))
   else if(s.place===id)link(T('Parla con Elmer • 30 min','Talk to Elmer • 30 min'),openFuel,fuelChoices(s).includes(570))
  }
  line('small',T('Consegne nei giorni 10, 11, 12 e 14. Tieni la tanica per il nido o alimenta un generatore.','Pickups on days 10, 11, 12 and 14. Keep a can for the nest or power a generator.'))
 }
 if(!left)return
 line('small',T('Taniche • ','Cans • ')+left+T(' • Generatori, 1 tanica e 30 min',' • Generators, 1 can and 30 min'))
 generators.forEach((place,i)=>{
  const n=Math.min(2,4-s.blocks[i])
  if(place!==s.place||id!==place)link(area(i)+' +'+n,()=>selectPlace(place))
  else link(T('Alimenta ','Power ')+area(i)+' +'+n,()=>{if(decide(s,571+i)){play('click');draw();selectPlace(place)}},fuelChoices(s).includes(571+i))
 })
}
function openFuel(){
 if(portal.open||!fuelChoices(state).includes(570))return
 const root=document.createElement('section')
 root.style.cssText='max-width:680px;margin:auto;padding:16px;color:#ffe5af;font:16px/1.5 monospace'
 root.innerHTML='<header><strong>ELMER • '+roadClock(roadNow(state))+'</strong></header><canvas width="320" height="200" style="image-rendering:pixelated;width:min(100%,68vh);margin:auto;display:block"></canvas><p></p><small></small><nav><button id="takeCan"></button><button id="noCan"></button></nav>'
 const day=state.day+1
 root.querySelector('p').textContent=fuelLines[it?0:1][day]
 root.querySelector('small').textContent=T('Una tanica vale un getto lungo o due brevi. Un generatore ripristina fino a due punti di difesa.','One can provides one long burst or two short ones. A generator restores up to two defence points.')
 const take=root.querySelector('#takeCan'),back=root.querySelector('#noCan')
 take.textContent=T('Ritira • 30 min','Collect • 30 min');back.textContent=T('Più tardi','Later')
 function close(){
  portal.close();portal.replaceChildren();draw();showMap.click();selectPlace(31)
 }
 take.onclick=()=>{if(decide(state,570))play('elbell');close()}
 back.onclick=close
 chart.close();portal.replaceChildren(root);portal.showModal();portal.scrollTop=0
 const paint=fuelPortrait(root.querySelector('canvas'));paint()
 let last=0
 function loop(now){
  if(!root.isConnected||!portal.open||!moving)return
  if(now-last>95){paint();last=now}
  requestAnimationFrame(loop)
 }
 if(moving)requestAnimationFrame(loop)
}
function fuelPortrait(canvas){
 const ctx=canvas.getContext('2d',{alpha:false}),actors=[fuelActor],backs=[fuelBg]
 let scene=0,t=0,layerKey=1
 /*ACTORS*/
 const bg=backs[0],raw=atob(bg.data),img=ctx.createImageData(320,200)
 for(let i=0;i<64000;i++){
  const j=raw.charCodeAt(i)*3,x=i%320,y=i/320|0
  const shade=Math.max(0,5-Math.floor((Math.abs(x-160)+Math.abs(y-80))/38)+((x^y)&1))
  for(let c=0;c<3;c++)img.data[4*i+c]=bg.palette[j+c]*(.53+.075*shade)
  img.data[i*4+3]=255
 }
 return ()=>{ctx.putImageData(img,0,0);animateActor(0);t++}
}
