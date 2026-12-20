const $=q=>document.querySelector(q),cfg=window.frontConfig,ctx=$('canvas').getContext('2d')
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let selected=-1,s,action,t=0,last=0,terrain
const T=(a,b)=>it?a:b
const palette=units['tiles.pic'].palette
for(const [name,a] of Object.entries(units)){
 const c=document.createElement('canvas'),g=c.getContext('2d')
 c.width=a.w;c.height=a.h
 const buf=g.createImageData(a.w,a.h),raw=atob(a.data)
 for(let i=0;i<raw.length;i++){
  const p=raw.charCodeAt(i)
  if(name==='tiles.pic'||p!==a.key)buf.data.set([...palette.slice(3*p,3*p+3),255],4*i)
 }
 g.putImageData(buf,0,0);a.c=c
}
function reset(seed){
 s=invasion(seed,cfg?.region,cfg?.storm??!!(seed%2));action=null;t=0
 if(cfg?.recon)s.jets++
 const g=document.createElement('canvas').getContext('2d')
 g.canvas.width=320;g.canvas.height=200
 maps[s.sector].forEach((col,x)=>col.forEach((id,y)=>g.drawImage(units['tiles.pic'].c,Math.floor(id/18)*16,id%18*10,16,10,x*16,y*10,16,10)))
 terrain=g.getImageData(0,0,320,200)
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0
  const shade=Math.min(6,Math.floor(Math.abs(x-159)/58+Math.abs(y-99)/50)+((x+y)%2)+(s.storm?1:0))
  for(let k=0;k<3;k++)terrain.data[i*4+k]*=1.09-shade*.077
 }
 ui();paint()
}
function sprite(key,i,x,y){
 const c=units[key+(i?' #'+(i+1):'')].c
 ctx.drawImage(c,Math.round(x-c.width/2),Math.round(y-c.height/2))
}
function rect(x,y,w,h,color){ctx.fillStyle=color;ctx.fillRect(Math.round(x),Math.round(y),w,h)}
function shadow(x,y,w){
 for(let j=-5;j<=5;j++)for(let i=-w;i<=w;i++)if(i*i/w/w+j*j/26<1&&(i+j)%2)rect(x+i,y+j,1,1,'#371d29')
}
const pos=d=>40+47*d
function paint(){
 ctx.putImageData(terrain,0,0)
 const a=action,progress=a?a.frame/20:0
 for(let i=0;i<3;i++){
  const y=38+i*62,v=s.lines[i],fired=a&&a.id%3===i
  if(i)for(let x=0;x<320;x+=8)rect(x,y-31,4,1,'#ffd899')
  shadow(37,y+9,21)
  sprite('TANK',2,36,y)
  sprite('TCAN',s.hp[i]?2:8,42-(fired&&progress<.3?3:0),y)
  rect(13,y+15,46,6,'#261626')
  for(let j=0;j<s.hp[i]/5;j++)rect(14+j*9,y+16,8,4,s.hp[i]>10?'#71efc8':'#ff533c')
  for(let j=0;j<v.length;j++){
   const d=v[j],hit=fired&&(a.id>=3||j===0)
   let x=pos(d)
   if(hit&&progress>=(a.id>=3?x/410:.25)){
    sprite('SMOK',Math.min(12,Math.floor(progress*14)),x,y);continue
   }
   if(a&&!hit&&progress>.65)x-=Math.min(1,(progress-.65)/.35)*47*(d>j+1-(fired?1:0)&&d>1?1:0)
   if(selected%3===i&&(selected>=3||j===0)){
    for(const a of [-1,1])for(const b of [-1,1]){
     rect(x+a*21-(a>0?5:0),y+b*19,6,1,'#71efc8')
     rect(x+a*21,y+b*19-(b>0?5:0),1,6,'#71efc8')
    }
   }
   shadow(x,y+12,17)
   sprite('ANTS',28+((t>>2)+j+i)%4,x,y+Math.round(1.5*Math.sin(t*.25+i)))
   if(d===1){rect(x-9,y-22,18,3,'#ff5539');rect(x-9,y-23,18,1,'#fff2bd')}
  }
  if(fired){
   if(a.id>=3)sprite('JETS',2,410*progress-30,y-7)
   else if(progress<.25)rect(55+(pos(v[0])-55)*progress*4,y-1,11,3,'#fff2bd')
  }
 }
 if(s.storm)for(let i=0;i<65;i++)rect((i*73+3*t)%320,i*57%200,2+i%4,1,'#f1ae6d')
}
function ui(){
 document.documentElement.lang=T('it','en')
 document.title=$('h1').textContent=T('Fronte di sabbia','Sand Front')
 $('#motion').textContent=T('Moto ','Motion ')+(moving?'ON':'OFF')
 $('#sound').textContent='Audio '+(audio?'ON':'OFF')
 $('#lang').textContent=T('English','Italiano')
 $('#new').textContent=T('Nuova pellicola','New reel')
 $('footer').hidden=!!cfg
 $('#stats').textContent=T(['Fattorie','Centro','Acquedotto'],['Farms','Town','Waterworks'])[s.region]+' · '+T('Turno ','Turn ')+s.round+'/8 · Jet × '+s.jets
 $('#call').textContent=s.done?T('Rapporto finale','Final report'):T('Un ordine per turno','One order per turn')
 selected=-1
 const nav=$('#orders');nav.replaceChildren()
 const lanes=T(['Nord','Centro','Sud'],['North','Center','South'])
 if(!s.done)for(let i=0;i<3;i++)for(let j=0;j<2;j++){
  const id=i+3*j,b=document.createElement('button'),small=document.createElement('small')
  b.textContent=(id+1)+' · '+(j?'Jet':T('Carro','Tank'))+' '+lanes[i]
  small.textContent=j?T('Bersagli ','Targets ')+s.lines[i].length:T('Corazza ','Armor ')+s.hp[i]+'/25'
  b.onmouseenter=b.onfocus=()=>{if(!b.disabled){selected=id;paint()}}
  b.onmouseleave=b.onblur=()=>{selected=-1;paint()}
  b.append(small);b.disabled=!!action||!orders(s).includes(id);b.onclick=()=>order(id);nav.append(b)
 }
 $('#forecast').textContent=s.done?T(['Tutti salvi. Raid fermato.','Un carro perso. Danni ridotti di uno.','Due carri persi. Il raid passa.'],['All safe. Raid stopped.','One tank lost. Damage reduced by one.','Two tanks lost. The raid gets through.'])[s.done-80]:s.round===8?T('Ultima ondata','Final wave'):T('In arrivo — ','Incoming — ')+s.waves[s.round-1].map(i=>lanes[i]).join(' + ')
 $('#line').textContent=T('Il carro colpisce la formica più vicina sulla sua linea. Un jet elimina l’intera fila.','A tank hits the nearest ant in its lane. A jet clears the entire lane.')
 $('#help').textContent=(s.storm?T('Tempesta. I rinforzi arrivano più vicini. ','Storm. Reinforcements arrive closer. '):'')+T('Dopo il tuo ordine le formiche avanzano. Quelle già segnate in rosso infliggono 10 danni se restano vive. Difendi tutti e tre i carri.','Ants advance after your order. Those already marked in red deal 10 damage if they survive. Defend all three tanks.')
 $('#exit').disabled=!!action
 $('#exit').textContent=cfg?s.done?T('Torna al distretto','Return to district'):s.log.length?T('Ritirata • il raid passa','Retreat • raid gets through'):T('Annulla','Cancel'):T('Riprova','Replay')
}
function order(id){
 if(action||!orders(s).includes(id))return
 if(audio)new Audio('data:audio/wav;base64,'+fx[id>=3?'jet':'tank']).play().catch(()=>{})
 if(moving)action={id,frame:0}
 else command(s,id)
 ui();paint()
}
function animate(now){
 if(now-last>=40&&(moving||action)){
  last=now;t++
  if(action&&++action.frame>=20){command(s,action.id);action=null;ui()}
  paint()
 }
 requestAnimationFrame(animate)
}
$('#motion').onclick=()=>{moving=!moving;ui()}
$('#sound').onclick=()=>{audio=!audio;ui()}
$('#lang').onclick=()=>{it=!it;ui()}
$('#exit').onclick=()=>cfg?parent.finishFront(window,s.done||(s.log.length?82:0),it,audio):reset(s.seed)
$('form').onsubmit=e=>{e.preventDefault();reset(+$('input').value)}
onkeydown=e=>{if(!e.repeat&&e.target.tagName!=='INPUT'&&/^[1-6]$/.test(e.key))order(+e.key-1)}
reset(cfg?.seed??195707);requestAnimationFrame(animate)
