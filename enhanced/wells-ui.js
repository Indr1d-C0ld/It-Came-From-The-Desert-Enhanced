const $=q=>document.querySelector(q),ctx=$('canvas').getContext('2d',{alpha:false})
const cfg=window.labConfig,card=cfg||{match:1,pattern:5,omit:-1,geez:120,frequency:580}
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let slide=card.slide??-1,stage=slide>=0?'report':'trail',scene=0,layerKey=0,t=0,last=0
const T=(a,b)=>it?a:b
/*ACTORS*/
const frames=backs.map(bg=>{
 const raw=atob(bg.data),img=ctx.createImageData(320,200)
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0,j=raw.charCodeAt(i)*3
  const shade=6-Math.floor((Math.abs(x-144)+Math.abs(y-80))/48)+((x^y)&1)
  for(let c=0;c<3;c++)img.data[4*i+c]=bg.palette[j+c]*(.59+.057*shade)
  img.data[i*4+3]=255
 }
 return img
})
function play(src){if(audio){const a=new Audio('data:audio/wav;base64,'+src);a.volume=.3;a.play().catch(()=>{})}}
const ink='0c0d19 201b28 402734 754037 a25d3f d89858 ffda87 fff2b0 0d222b 12404a 186061 259083 65d2a4 b4ffcb 852d2b f55633'.split(' ').map(s=>'#'+s)
function rect(x,y,w,h,c){ctx.fillStyle=ink[c];ctx.fillRect(x,y,w,h)}
function screw(x,y){
 rect(x-3,y-2,7,6,1);rect(x-2,y-3,5,6,5);rect(x-2,y-3,4,1,7)
 for(let i=-2;i<=2;i++)rect(x+i,y-i,1,1,2)
}
function rim(x,y,w,h){
 rect(x,y,w,h,0);rect(x+1,y+1,w-2,h-2,3);rect(x+2,y+2,w-5,h-5,6);rect(x+3,y+3,w-7,h-7,4);rect(x+5,y+5,w-10,h-10,1)
}
function lens(x,pattern,amber){
 const c=amber?2:8
 rim(x-68,24,136,150)
 for(let j=-64;j<=64;j++){
  const w=Math.round(Math.sqrt(4096-j*j))
  rect(x-w,99+j,w*2+1,1,j<0?5:3)
  for(let i=-w+3;i<=w-3;i++){
   const r=i*i+j*j
   let v=r<2450?2:r<3260?1:0
   if((i%12===0||j%12===0)&&r<3210)v++
   if(((i*97+j*21+i*j*3)&127)===13)v++
   rect(x+i,99+j,1,1,c+v)
  }
 }
 // Three impressions. Each lateral spur is a single binary feature.
 for(let k=0;k<3;k++){
  const y=71+28*k,side=(pattern>>k&1)?1:-1
  for(let j=-12;j<=12;j++){
   const w=Math.round((10+k*2)*Math.sqrt(1-(j/13)**2))
   rect(x-w-2,y+j,2*w+5,1,c+4)
   rect(x-w,y+j,2*w+1,1,c)
   if(w>5)rect(x-w+3,y+j,w-4,1,c+1)
   if(j%4===0)rect(x+1,y+j,w-2,1,c+2)
  }
  for(let i=0;i<23;i++){
   const xx=x+side*(i+8),yy=y+3-(i*i/34|0)
   rect(xx-1,yy-2,3,Math.max(3,10-(i>>1)),c+5)
   rect(xx,yy,1,Math.max(1,7-(i>>1)),0)
  }
 }
 for(const d of [-1,1])for(let i=0;i<11;i++)rect(x+d*(i+1),57-i,2,4,c+5)
 for(let i=-4;i<=4;i++)for(const d of [-1,1])rect(x+i*10,99+d*46,1,i%2?3:6,c+4)
 const scan=moving?t%118-59:59
 const w=Math.floor(Math.sqrt(3600-scan*scan))
 rect(x-w,99+scan,2*w,1,c+5)
}
function table(){
 for(let y=0;y<200;y++)rect(0,y,320,1,y%9===0?1:y%9===1?3:2)
 rim(3,3,314,194)
 for(const x of [12,307])for(const y of [12,187])screw(x,y)
 for(let j=0;j<2;j++)for(let i=0;i<17;i++)rect(30+i*6+158*j,12,4,5,i<10?5:3)
 const delta=(slide-card.match+3)%3
 lens(81,card.pattern,true)
 lens(239,card.pattern^[0,3,5][delta],false)
 for(let i=0;i<3;i++){
  rim(204+i*27,178,19,12)
  rect(209+i*27,182,9,4,i===slide?12:3)
 }
 for(let i=0;i<23;i++)rect(31+i*5,180,3,8,i%5?3:5)
 for(let i=0;i<13;i++)rect(155,30+11*i,10,5,3)
}
function paint(){
 if(stage==='slides')table()
 else{
  scene=stage==='trail'?2:stage==='report'?1:0
  ctx.putImageData(frames[scene],0,0)
  animateActor(scene)
 }
 t++
}
function change(name){
 stage=name;t=0;layerKey++
 if(stage==='slides'&&slide<0)slide=card.omit===0?1:0
 paint();ui()
}
function ui(){
 document.documentElement.lang=T('it','en')
 $('#lang').textContent=T('EN','IT')
 $('#motion').textContent=moving?T('Ferma','Still'):T('Anima','Animate')
 $('#audio').textContent='Audio '+(audio?'ON':'OFF')
 $('#back').textContent=cfg?T('Chiudi','Close'):T('Ricomincia','Restart')
 const nav=$('nav');nav.replaceChildren()
 const line=i=>labLines[i][it?0:1]
 function action(id,label,fn){
  const b=document.createElement('button');b.id=id;b.textContent=label;b.onclick=fn;nav.append(b);return b
 }
 $('b').textContent=stage==='trail'?'GEEZ':stage==='slides'?T('CALCO  /  LASTRA ','CAST  /  PLATE ')+'ABC'[slide]:T('DOTT. WELLS','DR WELLS')
 if(stage==='slides'){
  const lead=card.geez===121?T('Elvira ha scartato una pista. ','Elvira ruled out one trail. '):card.geez===120?T('La carta di Geez ci ha portati al cratere. ','Geez’s map led us to the crater. '):''
  $('p').textContent=lead+T('Confronta gli uncini a sinistra con quelli a destra, uno per riga. Trova la lastra con tutti e tre gli uncini orientati come nel calco.','Match the three hooks on the right to the cast on the left. Check the direction of each hook.')
  for(let i=0;i<3;i++){
   const b=action('plate'+i,'ABC'[i],()=>{slide=i;play(click);ui();paint();$('#plate'+i).focus()})
   b.disabled=i===card.omit;b.className=i===slide?'selected':'';b.setAttribute('aria-pressed',String(i===slide))
  }
  action('submit',T('Invia la lastra ','Send plate ')+'ABC'[slide]+T(' • Referto il giorno 7',' • Report on day 7'),()=>{
   if(cfg)parent.closeLab(window,130+slide,it,audio)
   else{play(bell);change('report')}
  })
 }else if(stage==='report'){
  const verdict=slide===card.match?T('La lastra coincide. Escludi ','Plate confirmed. Rule out ')+card.frequency+' kHz.':T('Hai scelto la lastra ','You selected plate ')+'ABC'[slide]+T('. Quella giusta era la ','. The match was ')+'ABC'[card.match]+T('. Nessun dato sulla frequenza.','. No frequency data.')
  $('p').textContent=line(1)+' '+verdict
  action('finish',cfg?T('Torna in città','Back to town'):T('Riprova','Try again'),()=>$('#back').click())
 }else{
  $('p').textContent=line(stage==='trail'?2:0)
  action('next',stage==='trail'?T('Vai al laboratorio','Visit the lab'):T('Accendi il visore','Switch on viewer'),()=>{play(click);change(stage==='trail'?'lab':'slides')})
 }
}
$('#back').onclick=()=>{if(cfg)parent.closeLab(window,0,it,audio);else{slide=-1;change('trail')}}
$('#lang').onclick=()=>{it=!it;ui()}
$('#motion').onclick=()=>{moving=!moving;paint();ui()}
$('#audio').onclick=()=>{audio=!audio;ui();play(click)}
function loop(now){
 if(moving&&now-last>=85){last=now;paint()}
 requestAnimationFrame(loop)
}
change(stage);requestAnimationFrame(loop)
