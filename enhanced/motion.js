const ctx=$('canvas').getContext('2d'),render=true
ctx.imageSmoothingEnabled=false
function nearest(hex){
 const color=hex.match(/../g).map(x=>parseInt(x,16))
 let best,score=Infinity
 for(let c of palette){
  const d=c.reduce((a,v,i)=>a+(color[i]-v)**2,0)
  if(d<score){score=d;best=c}
 }
 return best
}
const ink='0c0915 27132c 492042 672a43 8d3541 bc503b df743e 47202c 30172e 5d3753 885071 cb7370 f4ae84 f99d58 000000 ff4221'.split(' ').map(nearest)
for(let [id,s] of Object.entries(sprites)){
 const surface=document.createElement('canvas')
 surface.width=s.w;surface.height=s.h;s.surface=surface
 const g=surface.getContext('2d'),buf=g.createImageData(s.w,s.h),raw=atob(s.data)
 for(let i=0;i<raw.length;i++){
  const c=raw.charCodeAt(i)
  if(c!==s.key)buf.data.set([...ink[id<0?c%3:c],255],4*i)
 }
 g.putImageData(buf,0,0)
}
function blit(k,x,y){const s=sprites[k.id];ctx.drawImage(s.surface,x-s.ox,y-s.oy)}
const paint=h=>'rgb('+nearest(h)+')',dark=paint('180e23'),gold=paint('ffecab'),green=paint('acfff0'),red=paint('ff6554'),dust=paint('cf785e')
let t=0,last=0,request,arrival=0,active=!matchMedia('(prefers-reduced-motion: reduce)').matches
const ant=obj(film.entry)
function pixel(x,y,w,h,c){ctx.fillStyle=c;ctx.fillRect(Math.round(x),Math.round(y),w,h)}
function scene(){
 ctx.clearRect(0,0,640,360)
 for(let i=0;i<28;i++){
  const d=(i*67-t*2%245+245)%245
  pixel(394+d,134-.54*d+Math.sin(i*9)*d*.05,i%3+1,1,i%3?green:gold)
 }
 for(let [x,y] of [[56,254],[92,251],[168,207],[196,212],[57,46],[57,76],[57,105]]){
  const f=(t+x*7+y)%103
  if(f<14){const r=Math.min(f,14-f)>>1;pixel(x-r,y,r*2+1,1,gold);pixel(x,y-r,1,2*r+1,x===57?red:gold)}
 }
 for(let i=0;i<3;i++){
  const x=(t+43*i)%890-120
  blit({id:-[1,2,3,2][Math.floor((t+5*i)/4)%4]},x,74+i*14+Math.round(Math.sin(x*.027+i)*5))
 }
 for(let i=0;i<27;i++)pixel(640-(i*137+t*(i%3+1))%650,255+i*41%103+Math.sin(t*.1+i)*2,i%5+1,1,dust)
 if(!visited.length)arrival=t;const a=((t-arrival)%550)/550,scale=.28+1.4*a*a
 const x=won?350+520*a:605-325*a-575*a*a,y=won?320-80*a:247+147*a*a
 if(visited.length){
  ctx.save();ctx.translate(Math.round(x),Math.round(y));ctx.scale(won?-scale:scale,scale);ctx.translate(-77,-86)
  for(let i=-4;i<=4;i++)pixel(18+i*i*2,84+i,114-i*i*4,1,dark)
  tick(ant,0,0);ctx.restore()
 }
}
function animate(time){
 if(!active)return
 if(time-last>=40){scene();last=time-(time-last)%40;t++}
 request=requestAnimationFrame(animate)
}
const motion=$('#motion')
function updateMotion(){
 motion.textContent=active?'Ⅱ':'▶';motion.setAttribute('aria-pressed',String(active))
 cancelAnimationFrame(request);if(active)request=requestAnimationFrame(animate)
}
motion.onclick=()=>{active=!active;updateMotion()}
new MutationObserver(()=>{if(!active)scene()}).observe($("#story"),{childList:true});scene();updateMotion()
