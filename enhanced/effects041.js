function roomId041(i){
 if([1,16,21].includes(i))return 4
 if([6,22,23,24,37].includes(i))return 5
 if([5,9,18,27,29,36].includes(i))return 6
 return +diary037[i][0]
}
function skyPaint041(g,w,t,x,y,width,height,h){
 g.save();g.beginPath();g.rect(x,y,width,height);g.clip()
 const fill=(color)=>{g.fillStyle=color;g.fillRect(x,y,width,height)}
 if(h>=21)fill('#17134330')
 else if(h>=15)fill('#f8933521')
 if(w===3){
  fill('#21386343')
  if(t>0&&t%191<3)fill('#bfdfff60')
  for(let n=0;n<width*height/400+8;n++){
   const a=x+(n*79+Math.floor(t*1.5))%width,b=y+(n*43+t*5)%height
   g.fillStyle=n%2?'#bbe3ff88':'#95b0c9ad'
   g.fillRect(a,b,1,3);g.fillRect(a+1,b+3,1,2)
  }
 }else if(w){
  if(w===2)fill('#e29c4d42')
  g.fillStyle=w===2?'#ffcd8088':'#f1d8b260'
  for(let n=0;n<(w===2?width/3:width/10);n++)
   g.fillRect(x+(n*67+t*(2+n%4))%width,y+(n*31+Math.round(3*Math.sin(n+t*.15))+height)%height,2+n%5,1)
 }
 g.restore()
}
function fan041(g,t,x,y){
 const px=(u,v,w,h,c)=>{g.fillStyle=c;g.fillRect(x+u,y+v,w,h)}
 px(-11,21,24,3,'#27161d');px(-8,20,17,2,'#907458');px(-2,9,5,11,'#3f3832');px(-1,11,1,9,'#cc9a5d')
 for(let j=-13;j<=13;j++){
  const h=Math.round(Math.sqrt(169-j*j))
  px(j,-h,1,h*2+1,'#150f19dc')
 }
 for(let a=0;a<3;a++){
  const phase=t*.54+a*2*Math.PI/3
  for(let d=2;d<=11;d++){
   const angle=phase+d*.047
   px(Math.round(d*Math.cos(angle))-1,Math.round(d*Math.sin(angle))-1,3,3,d>7?'#bf9057':'#846845')
  }
 }
 for(let a=0;a<96;a++){
  const u=Math.cos(a*Math.PI/48),v=Math.sin(a*Math.PI/48)
  px(Math.round(13*u),Math.round(13*v),1,1,v<0?'#ecc78a':'#79716b')
  if(a%12===0)for(let d=2;d<13;d++)px(Math.round(d*u),Math.round(d*v),1,1,'#756252')
 }
 px(-2,-2,5,5,'#b08751');px(-1,-1,2,2,'#ffe7a4')
}
function air041(g,k,t,s,i){
 const w=weather041(s,21)
 const win=[[265,50,54,39],[229,39,66,34],[247,10,57,79],[280,12,39,64],[232,18,81,54],[236,19,56,54],[220,17,76,45],[148,46,80,40],null,[133,17,103,63]][k]
 if(win)skyPaint041(g,w,t,...win,21)
 if(k===1||k===6)fan041(g,t,k===1?260:272,k===1?96:126)
 if(k===4||k===7){
  const [x,y]=k===4?[29,89]:[248,130]
  g.fillStyle='#ffae3e44';g.fillRect(x,y,k===4?11:49,4)
  g.fillStyle='#fff9b8';g.fillRect(x+(k===4?4:20)+Math.round(Math.sin(t*.17)*2),y,1,4)
 }
 if(k===7&&t%20<9){g.fillStyle='#ff6343';g.fillRect(208,45,2,2)}
 if(k===2||k===5||k===6){
  const [x,y,h,color]=k===2?[235,3,74,'#74659d']:k===5?[228,16,61,'#9b3233']:[211,15,51,'#ee9664']
  for(let j=0;j<h;j++){
   const d=Math.round((1+Math.sin(t*.23+j*.045))*j/h*(w?4:1))
   g.fillStyle=color;g.fillRect(x+d,y+j,2,1)
   g.fillStyle='#351b2f';g.fillRect(x+d+2,y+j,1,1)
  }
 }
 if(k===8||k===5||k===3){
  const [x,y]=k===8?[130,22]:k===5?[31,72]:[81,104]
  g.fillStyle=t%13<3?'#ffc77533':'#ffaf5120'
  for(let j=-12;j<=12;j++){const h=Math.floor(Math.sqrt(144-j*j));g.fillRect(x+j,y-h,1,2*h)}
 }
 if(i!=null){
  const r=s.town[i]
  if(r.home){
   // A record of earlier visits. Completed work gets a brass seal.
   for(let j=0;j<(r.home.visits||1);j++){
    g.fillStyle='#813b2d';g.fillRect(111+j,176,1,4)
   }
   if(r.done!=null){g.fillStyle='#ffba41';g.fillRect(122,151,6,6);g.fillStyle='#a74726';g.fillRect(124,152,2,4)}
   if(r.mind.stress>=4){g.fillStyle='#22142751';g.fillRect(0,0,320,200)}
  }
 }
}
function nightAir041(c,k,s){
 const g=c.getContext('2d'),base=g.getImageData(0,0,320,200)
 let frame=0
 function paint(){
  if(!c.isConnected)return
  g.putImageData(base,0,0);air041(g,k+7,frame++,s)
  if(moving)setTimeout(()=>requestAnimationFrame(paint),88)
 }
 requestAnimationFrame(paint)
}
// Paint persistent objects only once per room opening, before the animated pass.
function changes041(g,s,i,frame){
 const r=s.town[i]
 if(!r.home)return
 const box=(x,y,w,h,tint)=>{g.fillStyle=tint;g.fillRect(x,y,w,h)}
 const grief=s.legacies.find(f=>f.heir===i&&f.stage==='dead')
 if(grief){
  const x=frame.x+frame.w,y=frame.y
  for(let j=0;j<14;j++){
   box(x-15+j,y+j,5,1,'#130f19')
   box(x-14+j,y+j,1,1,'#51404a')
  }
 }
 // The host packs after a flight. A note remains tucked under the suitcase strap.
 if(r.diary.some(n=>n.day>r.home.day&&n.what==='flight')){
  box(170,134,48,20,'#221720');box(172,135,44,16,'#86472e')
  box(172,135,44,2,'#be7944');box(171,141,46,2,'#46211f')
  box(186,130,16,5,'#29171e');box(189,132,10,3,'#b67342')
  for(const x of [177,207]){
   box(x,134,3,18,'#45221e');box(x-1,141,5,4,'#e1ab60')
  }
  box(192,139,10,7,'#e7c98a');box(194,141,6,1,'#804b39')
 }
 if(r.file?.closed===7){
  box(195,160,29,25,'#281522')
  box(194,159,29,25,'#b57446')
  g.drawImage(icon038(i),195,160,27,23)
 }
 if(r.diary.some(n=>n.day>r.home.day&&n.what==='lost035')){
  for(let j=0;j<100;j++){
   const x=townRoll(s,i,1200+j)%320,y=142+(j*13)%51
   box(x,y,j%3+1,1,j%2?'#36242b':'#937776')
  }
 }
}
