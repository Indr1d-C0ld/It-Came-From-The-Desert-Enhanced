function portrait(c,s){
 c.width=s.w;c.height=s.h
 const g=c.getContext('2d'),buf=g.createImageData(s.w,s.h),raw=atob(s.data)
 for(let i=0;i<raw.length;i++){
  const v=raw.charCodeAt(i)
  if(v!==s.key)buf.data.set([...portraitPalette.slice(3*v,3*v+3),255],4*i)
 }
 g.putImageData(buf,0,0)
}
let targetX=160,targetY=125
function fire(x=160,y=125){
 if(!aiming)return
 if(aiming===2)return closeShot.fire(...arguments)
 if(Math.abs(x-targetX)<34&&Math.abs(y-targetY)<19)return typeof closeShot==='undefined'?act(8):closeShot.start()
 if(--tries<=0)return act(1)
 play('gunshot');draw()
}
$('#view').onclick=e=>{
 const b=e.currentTarget.getBoundingClientRect()
 fire((e.clientX-b.left)*320/b.width,(e.clientY-b.top)*200/b.height)
}
$('#fire').onclick=()=>fire()
$('#auto').onclick=()=>act(1)
onkeydown=e=>{if(aiming&&e.code==='Space'&&!e.repeat&&e.target.tagName!=='INPUT'){e.preventDefault();fire()}}
function project(advance=false){
 const actor=serial&&active(state)
 const key=[actor?actor.who:-1,state.seed,state.day,state.hour,locationOf(state),state.phase,aiming,state.cuts?.length].join('/')
 if(key!==layerKey){layerKey=key;prepare();ant=obj(film.entry);t=0;advance=true}
 if(!advance)return
 ctx.putImageData(image,0,0)
 if(state.cuts&&(interruption(state)||secret(state))){recorder(t++,secret(state));return}
 if(actor){animateActor(actor.who);t++;return}
 if(aiming===2)return closeShot.paint()
 if(aiming){
  targetX=moving?Math.round(160+101*Math.sin(.056*t+1.25)):160
  targetY=Math.round(125+9*Math.sin(t*.09))
  ctx.save();ctx.translate(targetX-56,targetY-30);ctx.scale(.75,.75);ctx.imageSmoothingEnabled=false
  for(let j=-4;j<=4;j++)dot(20+j*j,85+j,109-j*j*2,1,5)
  tick(ant,0,0);ctx.restore()
  for(let d of [-1,1]){
   dot(160+d*11-4,124,9,3,9);dot(159,125+d*11-4,3,9,9)
   dot(160+d*11-4,125,9,1,2);dot(160,125+d*11-4,1,9,2)
  }
  dot(159,124,3,3,3)
 }else if(scene===28){
  ctx.save();ctx.beginPath()
  for(let x of [174,222])ctx.rect(x,56,40,47)
  ctx.clip();ctx.translate(Math.floor(265-(t%360)*.85),73)
  ctx.scale(.3,.3);ctx.imageSmoothingEnabled=false;tick(ant,0,0);ctx.restore()
 }else if(scene<=18||scene>=29){
  if(scene!==11){
   for(let j=0;j<(shift(state).storm?38:9);j++)dot(323-(j*173+t*2)%330,136+j*19%62+Math.sin(j+t*.12)*2,2+j%3,1,6)
   for(let j=0;j<3;j++)blit({id:-[1,2,3,2][Math.floor(t/3+j)%4]},(t+j*22)%450-48,20+j*3+Math.round(Math.sin(t*.045+j)*6))
  }
  if(scene!==14&&state.phase!==3){
   ctx.save();ctx.translate(Math.round(339-(t*1.3+125)%485),104)
   ctx.scale(.62,.62);ctx.imageSmoothingEnabled=false
   for(let j=-3;j<=3;j++)dot(18+j*j*2,85+j,110-j*j*4,1,5)
   tick(ant,0,0);ctx.restore()
  }
 }else if(scene===21){
  for(let j=0;j<6;j++)dot(9+j*12,154,5,1+(j+t)%4,t%21>8?3:2)
 }
 t++
}
function animate(now){if((moving||aiming===2)&&now-prev>=40){prev=now-(now-prev)%40;project(true)}requestAnimationFrame(animate)}
reset(195707);requestAnimationFrame(animate)
