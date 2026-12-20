const world=$('#world'),screenCtx=world.getContext('2d',{alpha:false}),frame=screenCtx.createImageData(320,200)
const pix=new Uint32Array(frame.data.buffer),rgb=(r,g,b)=>(255<<24)|(Math.min(255,b|0)<<16)|(Math.min(255,g|0)<<8)|Math.min(255,r|0)
const sheet=art['tilz.pic']
for(const s of Object.values(art))s.px=bytes(s.data)
const shades=Array.from({length:224},(_,i)=>{
 const j=3*Math.floor(i/7),p=sheet.palette,k=i%7
 const f=[.22,.34,.51,.7,.87,1.04,1.3][k]
 return rgb(p[j]*f+9,p[j+1]*f+5+k,p[j+2]*(.36+.14*k)+14)
})
const ink=['0b0914','211325','462036','6a2934','a94732','e2824e','ffbb63','ffecaf','012831','124b53','158477','60ccad','abffe4','fff9e7','ff5946','ffd34d','210f21','8d3740','e05c39','ed9963','701729','3a1c30','4b3b40','b39682','403838','766c60','a8a398','dad7b7','350a1d','8b2437','dc3945','ff9072'].map(h=>rgb(...h.match(/../g).map(x=>parseInt(x,16))))
const radar=$('#radar'),rctx=radar.getContext('2d'),terrain=screenCtx.createImageData(400,250)
let loaded=-1,ox=0,oy=0,worldIndex=new Uint8Array(1600*999)
function rebuild(m){
 loaded=game.index
 for(let tile=0;tile<1850;tile++){
  const k=m.tiles[tile]-1,dx=tile%50*32,dy=Math.floor(tile/50)*27
  for(let y=0;y<27;y++){
   const off=((k&7)*27+y)*608+(k>>3)*32,at=(dy+y)*1600+dx
   if(k<0)worldIndex.fill(0,at,at+32)
   else worldIndex.set(sheet.px.subarray(off,off+32),at)
  }
 }
 const pixels=new Uint32Array(terrain.data.buffer)
 for(let y=0;y<250;y++)for(let x=0;x<400;x++){
  const i=Math.min(332,Math.floor(y*4/3))*400+x
  pixels[y*400+x]=m.open[i]?ink[9]:worldIndex[Math.min(998,y*4)*1600+x*4]?ink[8]:ink[0]
 }
}
function dot(x,y,w,h,c){
 for(let j=Math.max(0,y);j<Math.min(200,y+h);j++)if(x+w>0&&x<320)pix.fill(ink[c],j*320+Math.max(0,x),j*320+Math.min(320,x+w))
}
function pointer(x,y,c,size){
 for(const i of [-1,1])for(const j of [-1,1]){
  dot(x+i*size-(i>0?3:0),y+j*size,4,1,c)
  dot(x+i*size,y+j*size-(j>0?3:0),1,4,c)
 }
}
function sprite(name,id,x,y,scale=1,hero=false){
 const s=art[name+(id>1?' #'+id:'')]
 x-=Math.floor(s.w*scale/2);y-=Math.floor(s.h*scale/2)
 for(let v=0;v<s.h;v++)for(let u=0;u<s.w;u++){
  const c=s.px[v*s.w+u]
  if(c===s.key)continue
  const color=hero?(c===0||c===27?ink[8]:c===1?ink[11]:c===23?ink[10]:ink[13]):shades[c*7+6]
  for(let b=0;b<scale;b++)for(let a=0;a<scale;a++){
   const xx=x+u*scale+a,yy=y+v*scale+b
   if(xx>=0&&yy>=0&&xx<320&&yy<200)pix[yy*320+xx]=color
  }
 }
}
function render(){
 const s=game,m=caves[s.index],t=s.frames
 if(loaded!==s.index)rebuild(m)
 const hx=X(s.pos),hy=Y(s.pos)
 ox=Math.max(0,Math.min(1280,hx-160));oy=Math.max(0,Math.min(799,hy-100))
 const px=hx-ox,py=hy-oy,x=i=>X(i)-ox,y=i=>Y(i)-oy
 const glow=s.fire?2:s.armed&&s.clock%15<3?1:0
 for(let j=0;j<200;j++)for(let i=0;i<320;i++){
  const u=i+ox,v=j+oy,k=worldIndex[v*1600+u],r=(i-px)**2+(j-py)**2
  const d=((u*17+v*53+(u^v)*31)%37)/37
  const level=Math.min(6,Math.max(0,Math.floor(6.1-Math.sqrt(r)*.031+d*.85+glow)))
  pix[j*320+i]=k?shades[k*7+level]:ink[0]
 }
 for(let i=0;i<s.route.length;i+=4)dot(x(s.route[i]),y(s.route[i]),2,2,11)
 for(const i of s.pickups){
  dot(x(i)-5,y(i)-5,11,11,9);dot(x(i)-3,y(i)-1,7,3,12);dot(x(i)-1,y(i)-3,3,7,12)
 }
 if(s.signal!=null&&available(s))paintSignal(s,x(s.signal),y(s.signal),t)
 const mark=m.points[1]
 if(s.floor&&distance(mark,s.pos)<270){
  sprite('UANT',33,x(mark),y(mark))
  sprite('UANT',34+[0,1,2,1][(t>>2)%4],x(mark)+16,y(mark)+18)
 }
 for(const a of s.ants){
  if(distance(a.pos,s.pos)>248)continue
  sprite('UANT',1+4*a.dir+(t>>2)%3,x(a.pos),y(a.pos))
  if(a.awake)pointer(x(a.pos),y(a.pos),14,17)
 }
 const g=goal(s)
 pointer(x(g),y(g),t%20<10?(s.side?31:15):7,21)
 if(!s.inv||t%4<2)explorer(px,py,s)
 pointer(px,py,12,11)
 if(s.fire){
  const range=s.lastShort?19:40
  const u=s.hit!=null?x(s.hit):px+[0,range,0,-range][s.dir],v=s.hit!=null?y(s.hit):py+[-range,0,range,0][s.dir]
  for(let a=2;a<=10;a++){
   const r=(a*7+t*3)%5+2
   dot(Math.round(px+(u-px)*a/10)-r,Math.round(py+(v-py)*a/10)-r,r*2,r*2,4+a%3)
   dot(Math.round(px+(u-px)*a/10)-1,Math.round(py+(v-py)*a/10)-1,4,4,7)
  }
  sprite('UFLM',21+Math.min(4,7-s.fire),u,v)
 }
 screenCtx.putImageData(frame,0,0)
 rctx.putImageData(terrain,0,0)
 function point(i,color,size){
  rctx.fillStyle=color;rctx.fillRect(Math.floor(X(i)/4)-size,Math.floor(Y(i)/4)-size,2*size+1,2*size+1)
 }
 for(const i of s.trail)point(i,'#468e89',1)
 for(const i of s.route)point(i,'#79d7c0',0)
 for(const i of s.pickups)point(i,'#adffcc',2)
 for(const a of s.ants)if(s.plan?.surveyed[s.floor]||distance(a.pos,s.pos)<155)point(a.pos,'#ff553c',2)
 if(s.signal!=null&&available(s)){
  point(m.points[1],'#ffbc5f',4)
  point(s.signal,'#170d19',6);point(s.signal,'#ff739e',4)
 }
 point(g,'#2d161b',6);point(g,s.side?'#ff739e':'#ffbc5f',4)
 point(s.pos,'#11101d',5);point(s.pos,'#95ffe0',3)
 rctx.strokeStyle='#e7e1bc';rctx.strokeRect(Math.floor(ox/4)+.5,Math.floor(oy/4)+.5,79,49)
}
