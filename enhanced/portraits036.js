// Original low-resolution busts. All edges are plotted on the 320 × 200 grid.
const faces036={
 // hair, jacket, haircut, complexion, jaw width, accessory
 8:['ad4f2e','296c72','bob',0,30,'cat'],
 14:['33202b','333855','quiff',1,32,'scar'],
 15:['673726','985444','wave',2,34,'specs'],
 16:['bc7844','446283','crop',0,29,'freckles'],
 28:['813d29','435645','bald',1,37,'beard'],
 29:['422e32','953947','quiff',2,34,'bow'],
 30:['b9aaa3','604772','bun',1,31,'specs'],
 34:['3e2820','926439','crop',3,32,'moustache'],
 35:['433335','396379','cap',1,36,'stubble'],
 36:['d99749','b23b50','curl',0,30,'pearl'],
 37:['b9aaa1','6b7140','brim',1,35,'beard']
}
function portrait036(g,i,t){
 const [hc,jc,cut,tone,w,acc]=faces036[i]
 const woman=[8,30,36].includes(i),ink='#201624'
 function ramp(hex){
  const rgb=hex.match(/../g).map(s=>parseInt(s,16))
  return [.33,.56,.78,1,1.17,1.32].map((k,l)=>'rgb('+rgb.map((v,j)=>Math.min(255,Math.round(v*k+[3,3,7][j]+Math.max(0,l-3)*[8,6,3][j]))).join(',')+')')
 }
 const h=ramp(hc),j=ramp(jc),s=ramp(['e5a078','d38e65','a96147','8d503e'][tone]),cream='#ffe2ad'
 const x0=157+(i%4)*4,y0=91+Number(t%58>36),smile=(i===29||i===36||i===16)
 function bar(x,y,l,d,c){g.fillStyle=c;g.fillRect(x0+Math.round(x),y0+Math.round(y),Math.round(l),d)}
 function oval(x,y,a,b,c){
  for(let k=-b;k<=b;k++){
   const r=Math.floor(a*Math.sqrt(1-(k/b)**2))
   bar(x-r,y+k,r*2+1,1,c)
  }
 }
 function line(x,y,u,v,c,width=1){
  const n=Math.max(Math.abs(x-u),Math.abs(y-v),1)
  for(let k=0;k<=n;k++)bar(x+(u-x)*k/n,y+(v-y)*k/n,width,width,c)
 }
 function poly(c,...p){
  const ys=p.map(v=>v[1])
  for(let y=Math.min(...ys);y<Math.max(...ys);y++){
   const cross=[]
   p.forEach(([a,b],k)=>{
    const [u,v]=p[(k+1)%p.length]
    if((b>y)!==(v>y))cross.push(Math.round(a+(u-a)*(y-b)/(v-b)))
   })
   cross.sort((a,b)=>a-b)
   for(let z=0;z<cross.length;z+=2)bar(cross[z],y,cross[z+1]-cross[z],1,c)
  }
 }
 const long=woman&&cut!=='bun'
 if(cut==='bald'){oval(0,-29,33,26,ink);oval(0,-29,32,25,s[3]);oval(-10,-41,18,9,s[4])}
 if(long)for(let k=-3;k<=3;k++){
  oval(k*11,7,18,51-Math.abs(k)*2,h[0]);oval(k*11-3,3,14,47-Math.abs(k)*2,h[2])
 }
 if(cut==='bun'){oval(21,-47,24,21,h[0]);oval(18,-51,20,16,h[3])}
 for(let d of [-1,1]){
  const pt=(a,b)=>[d*a,b]
  poly(ink,[0,43],pt(22,43),pt(82,68),pt(98,80),pt(111,111),[0,111])
  poly(d<0?j[3]:j[2],[0,45],pt(21,45),pt(82,70),pt(96,81),pt(108,111),[0,111])
  poly(j[1],pt(60,79),pt(85,109),pt(75,109))
  poly(j[4],pt(31,51),pt(80,70),pt(49,62))
  poly(j[0],pt(21,47),pt(54,73),pt(42,76),pt(51,85),pt(21,111),[0,111])
  poly(j[4],pt(20,46),pt(51,71),pt(37,76),pt(47,84),pt(19,111),[0,111])
  poly(d<0?j[3]:j[2],pt(22,51),pt(50,71),pt(34,75),pt(46,84),pt(16,111),[0,111])
 }
 poly('#bc9777',[-24,50],[23,50],[7,111],[-8,111])
 poly(s[1],[-19,20],[17,20],[21,56],[-3,77],[-23,54])
 poly(s[3],[-18,34],[-9,47],[13,50],[-3,69],[-20,53])
 if(!woman)poly('#6a2836',[-9,70],[6,70],[3,80],[7,111],[-10,111],[-6,80])
 for(const d of [-1,1]){
  poly(cream,[d*20,42],[d*29,56],[d*12,85],[-2,72])
  oval(d*w,4,7,12,ink);oval(d*w,4,6,10,s[2]);oval(d*w,3,4,6,s[1])
  if(woman){oval(d*w,16,3,4,ink);oval(d*w-1,15,2,3,cream)}
 }
 // Tapered cheeks, offset chin, lit plane and temple shadow.
 for(let y=-43;y<=44;y++){
  const radius=Math.round(w*(y< -20?Math.sqrt(1-((y+20)/24)**2):1)-Math.max(0,y-9)*.26-Math.max(0,y-28)*.58-Math.max(0,y-39)*1.5)
  const l=-radius-(y>24?3:0),r=radius-(y>24?3:0)
  bar(l-1,y,r-l+3,1,ink);bar(l,y,r-l+1,1,s[2])
  bar(l+1,y,Math.round((r-l)*.79),1,s[3])
  if(y<34)bar(l+3,y,Math.floor((r-l)*.36),1,s[4])
  if(y>38)bar(l,y,r-l+1,1,s[1])
 }
 poly(s[2],[16,-22],[w,-17],[w-1,8],[18,30],[10,25],[18,12],[12,7],[20,-6])
 oval(-15,8,9,4,s[4]);line(-20,6,-13,6,s[5])
 oval(-6,35,8,3,s[4])
 const blink=(t+i*7+4)%63<3,gaze=((t+i)%80>54?1:-1)
 for(const d of [-1,1]){
  const x=d*14-4,y=-4+(d===1?1:0)
  oval(x,y-2,11,6,s[2]);oval(x,y+1,9,3,s[1])
  line(x-9,y-7,x+2,y-(i===14?8:10),h[0],2);line(x+2,y-10,x+9,y-8,h[1],2)
  if(!blink){
   oval(x,y+1,8,3,cream);oval(x+gaze,y+1,3,3,ink);bar(x+gaze-2,y,4,3,i%2?'#61796c':'#754535')
   bar(x+gaze-1,y,2,3,ink);bar(x+gaze-2,y,1,1,'#ffffff')
   line(x-8,y,x-4,y-2,ink);line(x-4,y-2,x+4,y-2,ink,woman?2:1);line(x+4,y-2,x+9,y,ink)
  }else line(x-8,y+1,x+8,y+1,ink,2)
  if(acc==='specs'||acc==='cat'){
   const col=acc==='cat'?'#461b30':ink
   line(x-11,-9,x+11,-9,col,2);line(x-10,-9,x-8,3,col,2);line(x+11,-9,x+8,3,col,2)
   line(x-8,4,x+8,4,col,2);line(x-6,-6,x-9,-1,'#fff5d5')
   line(x+d*10,-8,d*w,-11,col,2)
   if(acc==='cat')line(x+d*13,-11,x+d*9,-4,col,3)
   bar(-7,-6,6,2,col)
  }
  if(acc==='freckles')for(let k=0;k<8;k++)bar(x-8+(k*5)%16,6+(k*7)%5,1,1,s[2])
 }
 poly(s[2],[-4,-3],[2,13],[-5,17],[-12,14]);line(-6,-4,-11,11,s[4],2)
 line(-11,11,-7,11,s[5],2);line(-10,14,-5,15,s[1]);bar(-2,13,3,2,s[1])
 if(acc==='scar')line(14,-21,18,7,s[4])
 if(acc==='beard'){
  poly(h[1],[-w,9],[-21,23],[0,29],[20,20],[w,3],[w-6,32],[8,52],[-14,49],[-26,35])
  for(let k=0;k<55;k++){const x=k*13%40-22,y=29+(k*3%13);line(x,y,x-1,y+4,h[2+k%3])}
 }
 if(acc==='stubble')for(let k=0;k<65;k++)bar(k*17%44-22,22+k*11%14,1,1,s[1])
 if(['beard','moustache'].includes(acc))for(const d of [-1,1])poly(h[1],[-5,17],[d*10-4,18],[d*17-4,26],[-5,21])
 const lips=woman?'#a32f3f':'#743537'
 oval(-5,25,11,3,lips);line(-16,smile?21:24,-6,24,ink);line(-6,24,7,smile?21:24,ink)
 if(smile)bar(-12,24,14,2,cream)
 bar(-10,27,6,1,woman?'#ff8b79':s[4])
 if(acc==='bow'){poly(ink,[-21,67],[18,84],[18,67],[-21,84]);oval(-2,75,5,5,'#86343c')}
 if(acc==='pearl')for(let k=-7;k<=7;k++)oval(k*3-2,69-Math.floor(k*k*.32),2,2,cream)
 // Hairline and highlights
 if(cut!=='bald'){
  oval(0,-37,w+4,20,h[0]);oval(-2,-39,w+2,17,h[3])
  for(const d of [-1,1])poly(h[1],[d*(w-13),-32],[d*(w+3),-40],[d*(w+1),-4],[d*(w-4),-12])
  if(cut==='quiff'){oval(-7,-50,33,16,h[0]);oval(-9,-54,30,12,h[3])}
  for(let k=0;k<14;k++)line(-w+4+k*3,-38-k%6,-w+13+k*3,-44-k%6,h[4],2)
 }else for(const d of [-1,1])oval(d*(w-3),-21,6,17,h[2])
 if(long||cut==='wave'){
  for(let k=0;k<8;k++){
   const x=-w+3+k*8,y=-39+Math.round(7*Math.cos(k*.6))
   oval(x,y,10,12,h[2]);oval(x-2,y-4,8,8,h[3]);line(x-7,y-6,x-2,y-10,h[5],2)
  }
  if(cut==='curl')for(const d of [-1,1])for(let k=0;k<4;k++){
   oval(d*(w+6),k*13-28,10,12,h[2]);oval(d*(w+6)-2,k*13-30,7,9,h[4])
  }
 }
 if(['cap','brim'].includes(cut)){
  const wide=cut==='brim',hat=wide?ramp('a87848'):j
  oval(1,-45,36,22,hat[1]);oval(-4,-49,30,17,hat[3])
  bar(-34,-43,70,8,hat[0]);oval(wide?0:-14,-34,wide?59:43,6,hat[0]);oval(wide?0:-14,-37,wide?58:42,4,hat[4])
  if(!wide){bar(-13,-60,18,12,cream);bar(-11,-58,14,8,j[2]);line(-9,-52,0,-56,cream,2)}
 }
}
function blink036(g,t){
 // Hank's eyes on the home-site portrait. Reuse the surrounding skin and brow colors.
 if((t+25)%67>2)return
 for(const x of [83,95]){
  g.drawImage(g.canvas,x,80,7,1,x,78,7,2)
  g.drawImage(g.canvas,x,76,6,1,x,79,6,1)
 }
}
