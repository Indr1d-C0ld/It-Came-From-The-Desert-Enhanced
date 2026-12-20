const g=$('canvas').getContext('2d',{alpha:false}),img=g.createImageData(320,200),pixels=new Uint32Array(img.data.buffer)
const rgb=(r,g,b)=>0xff000000|(Math.min(255,b|0)<<16)|(Math.min(255,g|0)<<8)|Math.min(255,r|0)
const ink='0c0b19 1c1829 2c243a 443147 75505a b07562 e9ab76 fff0b2 2b333d 326276 6cb4bb b1ffe1 7c2d43 e74940 ff914e ffe3cd'.split(' ').map(s=>rgb(...s.match(/../g).map(x=>parseInt(x,16))))
const shades=Array.from({length:224},(_,i)=>{
 const j=3*Math.floor(i/7),f=[.24,.39,.61,.8,1,1.14,1.38][i%7],p=background.palette
 return rgb(p[j]*f+7,p[j+1]*f+4,p[j+2]*f+14)
})
const raw=s=>Uint8Array.from(atob(s.data),a=>a.charCodeAt(0))
for(const v of Object.values(sprites))v.pix=raw(v)
const sand=raw(background),base=new Uint32Array(64000)
let grain=873
for(let y=0;y<200;y++)for(let x=0;x<320;x++){
 grain=(Math.imul(grain,1664525)+1013904223)>>>0
 const d=Math.hypot((x-160)*.76,y-100),noise=grain/5368709120
 const pool=Math.abs(Math.abs(y-100)-27)<4+Math.max(0,Math.min(x,319-x)-55)*.46
 const level=Math.min(5,Math.max(0,Math.floor(4-d/30+noise+(pool?1.1:0))))
 base[y*320+x]=shades[sand[y*320+x]*7+level]
}
function rect(x,y,w,h,c){
 x=Math.round(x);y=Math.round(y)
 if(x+w<=0||x>=320)return
 for(let j=Math.max(0,y);j<Math.min(200,y+h);j++)pixels.fill(ink[c],320*j+Math.max(0,x),320*j+Math.min(320,x+w))
}
function car(side,blue){
 function part(x,y,w,h,c){rect(side?320-x-w:x,y,w,h,c)}
 const paint=blue?[8,9,10]:[12,13,14]
 part(0,64,61,77,0);part(0,61,49,78,0);part(0,66,54,69,paint[0])
 part(0,69,56,62,paint[1]);part(0,64,47,5,paint[2]);part(0,131,49,4,paint[0])
 for(let y=71;y<=125;y++){
  const w=Math.round(20-((y-98)/12)**2)
  part(0,y,w,1,0);part(0,y,w-2,1,8)
  if(y%19<4)part(3,y,w-7,1,9)
 }
 for(let y of [65,131]){
  part(3,y,33,1,paint[2]);part(4,y+1,19,1,15);part(41,y,9,1,6)
 }
 for(let y=72;y<124;y+=2)part(19,y,2,1,paint[2])
 part(23,74,26,52,paint[0]);part(24,75,25,49,paint[1]);part(25,75,23,1,paint[2])
 for(let y of [78,117]){
  for(let i=0;i<8;i++)part(26+i*2,y,1,4,paint[0])
  part(25,y-1,18,1,paint[2])
 }
 for(let i=0;i<28;i++)part(28+(i*19)%19,82+i,1,1,paint[2])
 part(24,98,27,2,paint[2]);part(39,97,8,2,15)
 part(52,68,4,64,0);part(53,67,2,66,10)
 for(let y=80;y<123;y+=3)part(50,y,3,1,8)
 for(let y of [71,127]){
  part(50,y-4,9,9,1);part(53,y-3,6,7,6);part(55,y-2,5,5,7);part(56,y-1,3,3,15)
  part(0,y-3,16,2,paint[0])
 }
 for(let y of [58,135]){part(10,y,6,7,0);part(12,y,2,6,15)}
}
const n=film.assets.length,render=true
const ids=Object.fromEntries(film.tracks.map(([name],i)=>[name,n+i]))
const scale=1.65
function blit(k,x,y){
 if(hide)return
 const a=sprites[k.id]
 if(!a)throw Error(film.assets[k.id])
 const left=Math.round(160+(x-160-a.ox)*scale),top=Math.round(100+(y-100-a.oy)*scale)
 for(let j=0;j<a.h*scale;j++)for(let i=0;i<a.w*scale;i++){
  const u=left+i,v=top+j
  if(u<0||u>=320||v<0||v>=200)continue
  const p=a.pix[Math.floor(j/scale)*a.w+Math.floor(i/scale)]
  if(p!==a.key)pixels[v*320+u]=shades[p*7+((p===14||p===19)?6:5)]
 }
}
function fighter(which,move,age,x,y){
 const actor=obj(ids[rules.names[which][move]])
 const loops=move===0?age%8:Math.min(age,12)
 for(let i=0;i<=loops;i++){
  if(i===loops)tick(actor,x,y)
  else {hide=true;tick(actor,x,y);hide=false}
 }
}
let hide=false
function paint(){
 pixels.set(base)
 for(let x=2;x<320;x+=24){
  rect(x,16,13,2,5);rect(x,181,13,2,5)
 }
 for(let j=0;j<90;j++){
  const x=(j*31+Math.floor(clock/3))%320,y=(j*71+Math.round(Math.sin(clock*.09+j)*2)+200)%200
  if(Math.abs(x-160)>63)rect(x,y,1+j%2,1,4+j%3)
 }
 car(0,true);car(1,false)
 for(let i=0;i<9;i++){
  rect(94+i*15,4,13,6,0);rect(94+i*15,190,13,6,0)
  if(i<s.health[1])rect(95+i*15,5,11,4,13)
  if(i<s.health[0])rect(95+i*15,191,11,4,10)
 }
 const phase=animation,age=phase?.age??0
 let a=phase?.m||0,b=phase?.foe||0
 const impact=phase&&age>=phase.contact
 const delta=impact?age-phase.contact:0
 if(impact&&phase.lost)a=7
 if(impact&&phase.dealt)b=7
 if(!phase&&s.done===1)b=7
 if(!phase&&s.done===-1)a=7
 const sway=Math.round(Math.sin(clock*.09)*3)
 const x=149+sway,ox=170-sway
 for(const y of [65,139])for(let i=-14;i<=14;i++){
  const w=Math.round(Math.sqrt(196-i*i)*2.1)
  for(let u=-w;u<w;u++)if((u+i)%2===0)rect(162+u,y+i,1,1,3)
 }
 fighter(s.ice?2:1,b,phase?(b===7?delta:age):clock,ox,87-(b===7?5:0))
 fighter(0,a,phase?(a===7?delta:age):clock,x,113+(a===7?5:0))
 if(impact&&delta<5&&(phase.lost||phase.dealt||phase.avoided||phase.blocked)){
  for(let i=0;i<11;i++){
   const r=(delta+1)*(i%3+3)
   rect(160+Math.cos(i*2.4)*r,(phase.lost?121:phase.dealt?77:99)+Math.sin(i*2.4)*r,2,2,i%2?7:15)
  }
 }
 g.putImageData(img,0,0)
}
