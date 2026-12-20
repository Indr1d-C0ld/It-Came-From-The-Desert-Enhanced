const chart=document.createElement('dialog'),showMap=document.createElement('button')
chart.id='chart';document.body.append(chart);$('header .row').prepend(showMap)
chart.innerHTML='<div class="row"><h2></h2><button id="leave"></button></div><canvas width="640" height="400"></canvas><div class="row" id="keys"></div><select></select><p></p><div id="go" class="row"></div>'
const css=document.createElement('style')
css.textContent='#chart{width:min(96vw,860px);border:1px solid #aa7760;background:#191724;color:#ffe4b2;padding:14px;max-height:96svh}#chart::backdrop{background:#0b0a15da}#chart canvas{cursor:crosshair;margin:10px auto;max-height:55vh;width:min(100%,88vh)}#chart select{width:100%;margin:12px 0 0}#chart #keys{justify-content:flex-start}#keys button{font-size:14px;border-left:6px solid;padding:7px}#chart #go{justify-content:flex-start}#chart #go button{color:#8ce1d2}'
document.head.append(css)
const mapCanvas=$('#chart canvas'),pen=mapCanvas.getContext('2d')
const topo=pen.createImageData(640,400),rawMap=atob(mapData)
const inks=['191324','412337','eeb875','c38856','704738','8c4c34','ab623e','426a72'].map(x=>x.match(/../g).map(c=>parseInt(c,16)))
for(let j=0;j<rawMap.length;j++)topo.data.set([...inks[rawMap.charCodeAt(j)],255],4*j)
const visibleSites=Object.keys(placeTable).map(Number).filter(i=>placeTable[i].rect[2])
function centre(i){
 const [x,y,u,v]=placeTable[i].rect
 return [Math.round((x+u)/2),Math.round((y+v)/2)]
}
function targets(){
 const s=state,d=shift(s),guard=[6,37,13],weak=s.blocks.indexOf(Math.min(...s.blocks))
 return [[d.site,T('Pista','Lead'),'#63e1d1',[0]],[guard[d.region],T('Raid','Raid'),'#fd6944',[1,8,5]],[[28,21,32,24,26][d.contact],namesCast[d.contact],'#ffc967',[2]],[22,T('Cariche','Charges'),'#c8afed',[3]],[guard[weak],T('Ripara','Repair'),'#e5e5e1',[4]]]
}
function selectPlace(id){
 const p=placeTable[id],s=state,d=shift(s)
 $('#chart select').value=id
 pen.putImageData(topo,0,0)
 if(it){
  pen.fillStyle='#eeb875';pen.fillRect(580,352,48,37)
  pen.fillStyle='#412337';pen.font='8px monospace'
  ;['Asfalto','Sterrato','Ferrovia','Oleodotto'].forEach((v,j)=>pen.fillText(v,582,360+j*9))
 }
 const marks=targets()
 function ring(i,color,size){
  const [x,y]=centre(i)
  for(const [w,c] of [[5,'#281828'],[3,color]]){
   pen.lineWidth=w;pen.strokeStyle=c;pen.strokeRect(x-size,y-size,size*2,size*2)
  }
 }
 if(!s.phase)marks.forEach(([i,l,c],j)=>{if(j!==4||s.blocks.some(n=>n<4))ring(i,c,8+j)})
 ring(id,'white',15)
 const [x,y]=centre(id)
 pen.fillStyle='#23192b';pen.fillRect(x-3,y-3,7,7)
 pen.fillStyle='#f6edd5';pen.fillRect(x-2,y-2,5,5)
 const hours=p.start===0&&p.end>=24?T('Sempre aperto','Open all day'):String(p.start).padStart(2,'0')+':00 – '+String(p.end).padStart(2,'0')+':00'
 const explain=active(s)?T('Concludi il dialogo per agire.','Finish the conversation to take action.'):s.phase?T('Carta in consultazione.','Map for reference.'):id===d.site&&schedule[s.day][id][s.hour]<0?T('Pista alle 15.','Lead at 15:00.'):''
 $('#chart p').textContent=site(id)+' · '+hours+'   '+explain
 const go=$('#go');go.replaceChildren()
 const labels=T(['Indaga','Presidia','Aiuta','Rifornisci','Ripara','Mina la strada','','','Mira tu'],['Investigate','Guard','Help','Resupply','Repair','Mine the road','','','Take aim'])
 for(const [i,,color,ids] of marks)if(i===id)for(const action of ids)if(options(s).includes(action)){
  const b=document.createElement('button');b.textContent=labels[action];b.onclick=()=>{
   chart.close()
   if(action===8){tries=3;aiming=true;draw();$('figure').scrollIntoView({block:'center'})}
   else act(action)
  };go.append(b)
 }
 if(typeof valleyMap==='function')valleyMap(id)
}
// Travel controls share the original atlas and place selector.
showMap.onclick=()=>{
 $('#chart h2').textContent='Lizard Breath   /   '+T('giorno ','day ')+(state.day+1)+' · '+state.hour+':00'
 $('#leave').textContent=T('Chiudi','Close')
 $('#chart select').setAttribute('aria-label',T('Luogo','Location'))
 $('#chart select').replaceChildren(...visibleSites.map(i=>new Option(site(i),i)))
 const keys=$('#keys');keys.replaceChildren()
 if(!state.phase)for(const [i,label,col] of targets().slice(0,state.blocks.some(n=>n<4)?5:4)){
  let b=document.createElement('button');b.textContent=label;b.style.borderLeftColor=col;b.onclick=()=>selectPlace(i);keys.append(b)
 }
 selectPlace(typeof valleyMap==='function'&&visibleSites.includes(state.place)?state.place:state.phase||active(state)?currentPlace(state):shift(state).site)
 chart.showModal()
}
$('#leave').onclick=()=>chart.close()
$('#chart select').onchange=e=>selectPlace(+e.target.value)
mapCanvas.onclick=e=>{
 const b=mapCanvas.getBoundingClientRect(),x=(e.clientX-b.left)*640/b.width,y=(e.clientY-b.top)*400/b.height
 const dist=i=>{
  const [l,t,r,v]=placeTable[i].rect
  return Math.hypot(Math.max(l-x,0,x-r),Math.max(t-y,0,y-v))
 }
 const near=visibleSites.filter(i=>dist(i)<13).sort((a,b)=>dist(a)-dist(b))
 if(near.length)selectPlace(near[(near.indexOf(+$('#chart select').value)+1)%near.length])
}
