function actorPlayer({film,sprites}){
 const n=sprites.length,render=true
 /*VM*/
 let root,canvas,stamp
 const surface=document.createElement('canvas')
 surface.width=320;surface.height=200
 const g=surface.getContext('2d')
 for(const s of sprites)if(s)s.px=Uint8Array.from(atob(s.data),x=>x.charCodeAt(0))
 function blit(k,x,y){
  const s=sprites[k.id];x-=s.ox;y-=s.oy
  const w=Math.min(k.w??s.w,s.w-k.sx,320-x),h=Math.min(k.h??s.h,s.h-k.sy,200-y)
  const pal=backs[scene].palette
  for(let j=Math.max(0,-y);j<h;j++)for(let i=Math.max(0,-x);i<w;i++){
   const v=s.px[(j+k.sy)*s.w+i+k.sx]
   if(v===s.key)continue
   let c=0
   for(let p=0;p<5;p++){const ix=k.mask>>>(p*4)&15;c|=(ix===13?1:ix<8?(v>>ix)&1:0)<<p}
   const off=4*((y+j)*320+x+i)
   canvas.data[off]=pal[3*c];canvas.data[off+1]=pal[3*c+1];canvas.data[off+2]=pal[3*c+2];canvas.data[off+3]=255
  }
 }
 return ()=>{
  if(!t||stamp!==layerKey){root=obj(film.entry);stamp=layerKey}
  canvas=g.createImageData(320,200)
  tick(root,0,0)
  g.putImageData(canvas,0,0)
  ctx.drawImage(surface,0,0)
 }
}
const players=actors.map(actorPlayer)
function animateActor(i){players[i]()}
