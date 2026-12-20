const g=document.querySelector('canvas').getContext('2d',{alpha:false})
const image=g.createImageData(320,200),pixels=new Uint32Array(image.data.buffer)
const rgb=(r,g,b)=>0xff000000|(Math.min(255,b|0)<<16)|(Math.min(255,g|0)<<8)|Math.min(255,r|0)
const tones=(pal,f=1)=>Array.from({length:32},(_,i)=>rgb(pal[i*3]*f,pal[i*3+1]*f,pal[i*3+2]*f))
const car=tones(garage.road.palette)
for(const [k,s] of Object.entries(garage)){
 s.pix=Uint8Array.from(atob(s.data),a=>a.charCodeAt(0))
 s.paint=s.palette.length?tones(s.palette):car
}
const sky=Array.from({length:32},(_,n)=>rgb(47+6.6*n,46+3.45*n,96+1.1*n))
const sand=Array.from({length:16},(_,n)=>rgb(144+6*n,82+5*n,57+3.5*n))
const asphalt=Array.from({length:16},(_,n)=>rgb(50+5*n,46+5*n,59+5*n))
function dot(x,y,w,h,color){
 x=Math.round(x);y=Math.round(y)
 if(x+w<=0||x>=320)return
 for(let j=Math.max(0,y);j<Math.min(200,y+h);j++)pixels.fill(color,j*320+Math.max(0,x),j*320+Math.min(320,x+w))
}
function blit(k,x,y,transparent=0,wrap=false){
 const s=garage[k];x=Math.round(x);y=Math.round(y)
 for(let j=0;j<s.h;j++){
  const at=(y+j)*320
  if(at<0||at>=64000)continue
  for(let i=0;i<320;i++){
   const u=wrap?(i-x+s.w)%s.w:i-x
   if(u<0||u>=s.w)continue
   const c=s.pix[j*s.w+u]
   if(c!==transparent)pixels[at+i]=s.paint[c]
  }
 }
}
function driveFrame(r){
 const tick=r.tick+r.after,horizon=78
 const t=r.tick/r.limit
 const slip=r.outcome===2?Math.min(1,r.after/20):0
 const offset=(190-r.x)*.59+slip*135
 const turn=Math.round(offset*.18+Math.sin(r.phase+tick*.036)*5)
 const vanish=160+turn
 const sun=80+Math.round(35*Math.sin(r.phase))+turn
 for(let y=0;y<horizon;y++){
  pixels.fill(sky[Math.min(31,Math.floor(y*.43))],y*320,y*320+320)
  const half=Math.floor(Math.sqrt(289-(y-54)**2))
  if(half>0&&!(y>54&&y%4===0))dot(sun-half,y,half*2,1,rgb(255,230-(y-38)*2,116))
 }
 blit('mtns1',turn-80,48,2,true);blit('mtns',turn*2-120,51,0,true)
 const road=garage.road
 for(let y=horizon;y<165;y++){
  const v=y-horizon+1,z=v/86
  const centre=Math.round(vanish+(offset-turn)*z)
  const a=Math.floor((1800/v-tick*1.6)),ry=Math.min(111,Math.floor(1.42*v))
  for(let x=0;x<320;x++){
   const u=x-centre+184,k=u>=0&&u<368?road.pix[ry*368+u]:31
   const noise=((x*17+a*13+(x^a)*7)&31)
   const pave=asphalt[6+((a&7)<3?1:0)+(noise%3)+(v>>5)]
   pixels[y*320+x]=k===31?sand[5+(noise%4)+(a&1)]:k===29?sand[14]:k===30?((a%26+26)%26<16?rgb(255,213,94):pave):pave
  }
  for(const d of [-1,1])dot(centre+d*(v*1.78),y,1+Math.floor(z*2),1,rgb(240,202,155))
 }
 for(let j=0;j<20;j++){
  const depth=1-((tick*1.6+j*23)%460)/460
  const v=3.6/(depth+.015)
  if(v>80)continue
  const sign=j%2?1:-1,x=vanish+v*((offset-turn)/86+sign*(2.9+j%3*.38)),y=horizon+v
  const h=Math.round(v*.84),w=Math.ceil(h/8)
  dot(x,y-h,w,h,rgb(56,40,47));dot(x,y-h,1,h,rgb(131,105,73))
  dot(x-w*2,y-h*.41,w*5,w,rgb(56,40,47));dot(x-w*2,y-h*.68,w,h*.3,rgb(56,40,47));dot(x+2*w,y-h*.78,w,h*.4,rgb(56,40,47))
 }
 const preview=!r.tick&&!r.outcome
 const stage=preview?4:r.stage
 const skid=r.outcome===1&&r.after>3
 const k=skid?(r.after<10?'HSRV':'HSRV #2'):stage===0?'HROD':'HROD #'+(stage+1)
 const a=garage[k],size=a.w/125
 const cx=vanish+(offset-turn)*size*.58-(skid?(r.after-3)**2*.52:0)
 const bottom=horizon+4+size*52
 dot(cx-a.w*.45,bottom-3,a.w*.91,Math.max(1,4*size),rgb(38,28,43))
 blit(k,cx-a.w/2,bottom-a.h)
 if(skid||slip)for(let j=0;j<80;j++)dot((skid?cx:210)+j%17*6,110+((j*37+tick)%30),2+j%5,1+j%4,sand[j%16])
 blit('hood',-24+Math.round(r.speed*.5),125+(tick%3===0?1:0));blit('dash',-24,163,-1);blit('roof',-24,0)
 const angle=-3.6+Math.min(1,.15+t*.9)*3.9
 for(let i=0;i<18;i++)dot(128+i*Math.cos(angle),192+i*Math.sin(angle),2,2,rgb(255,75,43))
 if(r.outcome===3&&r.after>5){
  if(r.after<9)pixels.fill(rgb(255,232,189))
  else for(let j=0;j<13;j++){
   let x=169,y=90
   for(let i=0;i<95;i++){
    x+=1.3*Math.cos(j*2.39+Math.sin(i*.27+j));y+=Math.sin(j*2.39+Math.sin(i*.27+j))
    dot(x,y,1,1,car[i%5===0?5:1])
   }
  }
 }
 g.putImageData(image,0,0)
}
