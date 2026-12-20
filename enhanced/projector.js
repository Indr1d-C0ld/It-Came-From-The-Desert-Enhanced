// 224 scene colours (7 shades per index), 16 ink colours, 16 effect colours.
const ctx=$('#view').getContext('2d',{alpha:false}),render=true
const ink='0c0915 27132c 492042 672a43 8d3541 bc503b df743e 47202c 30172e 5d3753 885071 cb7370 f4ae84 f99d58 000000 ff4221'.split(' ')
const accent='ffeac0 ffb660 69e4cd ff7448 432036 26192c e5935e ffe191 ffffff 170d20 64304f 9c4243 ed5251 5eaeaa 6794cd b9d8df'.split(' ')
for(let [id,s] of Object.entries(sprites)){
 const surface=document.createElement('canvas')
 surface.width=s.w;surface.height=s.h;s.surface=surface
 const g=surface.getContext('2d'),buf=g.createImageData(s.w,s.h),raw=atob(s.data)
 for(let i=0;i<raw.length;i++){
  const c=raw.charCodeAt(i)
  if(c!==s.key)buf.data.set([...ink[id<0?c%3:c].match(/../g).map(x=>parseInt(x,16)),255],4*i)
 }
 g.putImageData(buf,0,0)
}
function blit(k,x,y){const s=sprites[k.id];ctx.drawImage(s.surface,x-s.ox,y-s.oy)}
function dot(x,y,w,h,c){ctx.fillStyle='#'+accent[c];ctx.fillRect(Math.round(x),Math.round(y),w,h)}
const image=ctx.createImageData(320,200)
let ant=obj(film.entry),t=0,prev=0,layerKey,scene
function prepare(){
 const id=locationOf(state),s=backs[id],src=atob(s.data)
 const night=Math.max(0,(state.hour-13)/6)
 const colors=Array.from({length:224},(_,i)=>{
  let j=Math.floor(i/7)*3,f=.65+.075*(i%7)
  return [s.palette[j]*f*(1-.18*night)+16*night,s.palette[j+1]*f*(1-.48*night),s.palette[j+2]*f*(1-.28*night)+25*night,255]
 })
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0,c=src.charCodeAt(i)
  let shade=5-((Math.abs(x-160)+Math.abs(y-90)*.65)/68|0)
  if(y<90&&id<4)shade+=1-(y/44|0)
  if((x+y)%2&&shade<5)shade++
  image.data.set(colors[c*7+Math.max(0,Math.min(6,shade))],i*4)
 }
 scene=id
}
function wave(){
 let g=$('#wave').getContext('2d');g.clearRect(0,0,270,56)
 for(let i=0;i<270;i++){g.fillStyle='#31414b';if(i%15===0)g.fillRect(i,4,1,48)
 g.fillStyle='#86e4c4';g.fillRect(i,Math.round(27+17*Math.sin(i*(state.dial+3)*.016+t*.14)),1,2)}
}
function project(advance=false){
 const key=[state.seed,state.hour,locationOf(state),state.phase===2].join('/')
 if(key!==layerKey){layerKey=key;prepare();ant=obj(film.entry);t=0;advance=true}
 if(state.phase===1)wave()
 if(!advance)return
 ctx.putImageData(image,0,0)
 if(scene<4){
  const count=state.storm&&scene===state.delay?65:12
  for(let i=0;i<count;i++)dot(322-(t*2+i*89)%330,132+i*23%68+Math.sin(i+t*.1)*2,2+i%4,1,6)
  if(scene!==3){
   ctx.save();const x=340-(t*1.35+155)%510
   ctx.translate(Math.floor(x),scene===2?101:98);ctx.scale(.75,.75);ctx.imageSmoothingEnabled=false
   for(let j=-4;j<=4;j++)dot(21+j*j,85+j,109-j*j*2,1,5)
   tick(ant,0,0);ctx.restore()
  }else for(let i=0;i<3;i++)blit({id:-[1,2,3,2][Math.floor(t/3+i)%4]},(t+i*24)%400-30,18+Math.round(Math.sin(t*.04+i)*6))
 }else if(scene===5){
  ctx.save();ctx.beginPath()
  for(let x of [174,222])ctx.rect(x,56,40,47)
  ctx.clip()
  for(let i=0;i<14;i++)dot(174+(i*61+t)%88,60+(i*19+t/7)%44,1,1,7)
  const x=269-(t%390)*.95
  ctx.translate(Math.floor(x),73);ctx.scale(.28,.28);ctx.imageSmoothingEnabled=false
  tick(ant,0,0);ctx.restore()
 }else if(scene===4){
  for(let i=0;i<6;i++)dot(8+i*12,154,5,1+(i+t)%4,t%21>8?3:2)
 }else if(scene===6||scene===7){
  for(let i=0;i<24;i++)dot((17*i+t/4)%320,(i*33+t)%200,2,2,i%4)
 }
 t++
}
function animate(now){if(moving&&now-prev>=40){prev=now-(now-prev)%40;project(true)}requestAnimationFrame(animate)}
reset(195707);requestAnimationFrame(animate)
