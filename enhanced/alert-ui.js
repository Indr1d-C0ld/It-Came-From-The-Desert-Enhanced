const $=q=>document.querySelector(q),cfg=window.carConfig
const card=cfg||{from:0,to:2,blocks:[1,3,4],name:'Biff',damage:2}
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
const T=(a,b)=>it?a:b
/*ANT*/
ctx.imageSmoothingEnabled=false
const bg=ctx.createImageData(320,200),raw=atob(street.data)
for(let i=0;i<64000;i++){
 const j=raw.charCodeAt(i)*3,x=i%320,y=i/320|0
 const f=.64+.08*(4-Math.floor((Math.abs(x-144)+Math.abs(y-88))/65)+((x^y)&1))
 for(let a=0;a<3;a++)bg.data[i*4+a]=street.palette[j+a]*f*(a===0?1:a===1?.83:.79)+(a===0?15:a===2?12:0)
 bg.data[i*4+3]=255
}
const colors='100f1c 28172a 512030 882439 c93435 ef5234 ff9550 ffdf93 222036 414059 60788a 96b8bf ddf3d8 155064 347b8a ffffec'.split(' ').map(s=>'#'+s)
function r(x,y,w,h,c){ctx.fillStyle=colors[c];ctx.fillRect(Math.round(x),Math.round(y),w,h)}
function disc(x,y,d,c){
 for(let j=-d;j<=d;j++){const w=Math.sqrt(d*d-j*j)|0;r(x-w,y+j,2*w+1,1,c)}
}
function line(x,y,a,b,c){
 const n=Math.max(Math.abs(x-a),Math.abs(y-b),1)
 for(let i=0;i<=n;i++)r(x+(a-x)*i/n,y+(b-y)*i/n,1,1,c)
}
function tire(x,y,turn){
 for(const [d,c] of [[12,0],[10,8],[9,12],[7,10],[6,0],[5,11],[4,9],[2,12]])disc(x,y,d,c)
 for(let i=0;i<4;i++)r(x+Math.cos(turn+1.57*i)*4,y+Math.sin(turn+1.57*i)*4,1,1,15)
}
function bite(f){return Math.min(34,Math.floor(Math.max(0,f-52)/7)*9)}
function sedan(frame){
 const a=Math.max(0,frame-52),dent=bite(frame)
 const jolt=a>0&&a<31?Math.round(Math.sin(a*1.6)*2):0
 ctx.save();ctx.translate(14+jolt,106+jolt+Math.min(5,a>>2))
 for(let i=0;i<7;i++)r(2+i*3,59+i,155-dent-i*5,1,1)
 // Ivory roof, chrome pillars and an empty two-tone cabin.
 for(let y=0;y<24;y++){
  const l=43-y,h=88+Math.floor(y*1.3)
  r(l,y,h-l,1,0);r(l+2,y,h-l-4,1,y<3?12:y<5?10:9)
  if(y>=6){
   r(l+6,y,h-l-12,1,13)
   r(65,y,4,1,8);r(66,y,1,1,11)
   r(86+y,y,3,1,11)
   if(y<16){r(42-y,y,5,1,14);r(84-y,y,6,1,14)}
  }
 }
 r(46,0,39,1,15);r(31,20,30,4,8);r(70,20,19,4,8)
 line(98,18,104,24,0);line(94,18,102,16,0)
 // The bite shortens the hood in steps. The cabin stays rigid.
 for(let y=0;y<35;y++){
  const end=152-Math.max(0,6-y)-Math.max(0,y-27)-dent-(dent?((y*31)%8):0)
  const l=y<8?1:y<29?4:9
  r(l,23+y,end-l,1,0)
  r(l+2,23+y,end-l-4,1,y<2?6:y<7?5:y<12?4:y<15?3:y<27?4:3)
  if(dent)r(end-3,23+y,2,1,y%3?10:6)
 }
 for(let i=0;i<15;i++)r(2+i,16+i,2,13,4)
 r(3,19,3,9,7);r(9,25,101,2,12);r(8,27,105,1,9)
 for(let x=10;x<145-dent;x++){
  const y=38+Math.floor((x-10)/14)
  r(x,y,1,3,10);r(x,y,1,1,15);r(x,y+3,1,1,2)
 }
 for(const x of [44,68,101]){line(x,29,x-1,52,2);r(x+1,32,7,2,1);r(x+1,32,6,1,12)}
 r(0,49,21,5,9);r(1,50,20,2,12);r(6,54,10,2,0)
 if(dent<18){
  r(130-dent,48,25,6,9);r(131-dent,49,24,2,12)
  disc(145-dent,33,6,0);disc(145-dent,33,5,10);disc(146-dent,33,4,7);r(146-dent,30,2,4,15)
  for(let i=0;i<3;i++)r(140-dent,40+2*i,10,1,11)
 }
 r(77,37,18,9,2);r(78,38,16,7,7)
 for(let i=0;i<5;i++)r(80+i*3,39,2,4,3)
 for(const x of [31,121]){
  if(x===121&&dent>=18)continue
  for(let j=0;j<13;j++){
   const w=Math.sqrt(196-j*j)|0
   r(x-w,56-j,w*2,1,0);r(x-w-1,56-j,2,1,6)
  }
  tire(x,56,0)
 }
 if(a>=14){
  const u=a-14
  tire(121-u*2.35,59-Math.abs(Math.sin(u*.21))*Math.max(0,23-u*.5),-u*.22)
 }
 ctx.restore()
}
let ant,frame=0,last=0,choice=0
function play(i){if(audio){const a=new Audio('data:audio/wav;base64,'+fx[i]);a.volume=.22;a.play().catch(()=>{})}}
function pose(){
 ctx.putImageData(bg,0,0)
 const f=frame,x=Math.round(f<51?334-3.75*f:f<82?139-bite(f)+Math.cos((f-51)*.88)*5:105+(f-82)*4.5)
 const y=Math.round(80+(f>50&&f<82?Math.abs(Math.sin(f*.43))*11:0))
 for(let i=-5;i<=5;i++)r(x+13+i*i*2,163+i,133-i*i*4,1,1)
 sedan(f)
 ctx.save();ctx.translate(x,y)
 if(f>51&&f<82)ctx.translate(0,Math.round(4*Math.sin(f)))
 tick(ant,0,0)
 if(f>=79){
  const y=58+Math.round(3*Math.sin(f*.41))
  r(-10,y,28,5,0);r(-9,y,26,2,12);r(-8,y+2,24,1,10)
  disc(-6,y-2,4,4);disc(-6,y-2,2,7)
 }
 ctx.restore()
 for(let i=0;i<52;i++){
  const u=f-53-i%26
  if(u<0||u>25)continue
  const py=139-u*(3+i%9)*.74+u*u*.29
  if(py<183)r(160-(i%21)-u*(i%13-6)*.8,py,1+i%3,1+i%2,[6,7,4,11,0][i%5])
 }
 for(let i=0;i<26;i++)r((i*71+f*2)%320,172+i*17%27,1+i%5,1,i%3?9:10)
}
const end=135
function seek(n){
 frame=0;ant=obj(film.entry)
 while(frame<n){tick(ant,0,0);frame++}
 pose()
}
function ui(){
 document.documentElement.lang=T('it','en')
 $('#lang').textContent=T('EN','IT')
 $('#motion').textContent=moving?T('Ferma','Still'):T('Anima','Animate')
 $('#audio').textContent='Audio '+(audio?'ON':'OFF')
 $('#back').textContent=cfg?T('Annulla','Cancel'):T('Ricomincia','Restart')
 const area=i=>T(['Fattorie','Centro','Acquedotto'],['Farms','Town','Waterworks'])[i]
 const nav=$('nav');nav.replaceChildren()
 function button(id,text,hint,fn){
  const b=document.createElement('button');b.id=id;b.textContent=text;b.onclick=fn
  if(hint){const sm=document.createElement('small');sm.textContent=hint;b.append(sm)}
  nav.append(b)
 }
 const horn=area(card.from)+' → '+area(card.to),radio=card.name+T(' • Fiducia +1',' • Trust +1')
 $('b').textContent=T('GIORNO 11 • ALLARME GENERALE','DAY 11 • GENERAL ALERT')
 $('p').textContent=frame<52?T('Il sindaco aveva lasciato la macchina in doppia fila. Per una volta, nessuno gli fece la multa.','The mayor had double-parked. For once, nobody gave him a ticket.'):news[it?0:1]
 const info=$('#choices')
 info.hidden=frame<end
 if(frame<end)button('skip',T('Salta la scena','Skip scene'),'',()=>{seek(end);ui()})
 else if(!choice){
  info.textContent=T('Un solo pezzo da recuperare. Domani il raid colpirà ','One part to salvage. Tomorrow’s raid targets ')+area(card.from)+T(' con forza ',' with strength ')+card.damage+'.'
  button('horn',T('Devia il raid col clacson','Divert raid with horn'),horn+' ('+card.blocks[card.to]+'/4)',()=>select(406))
  button('radio',T('Recupera l’autoradio','Salvage the radio'),radio,()=>select(407))
 }else{
  info.textContent=choice===406?T('Domani il clacson attirerà lo sciame. ','Tomorrow the horn will lure the swarm. ')+horn:radio
  button('edit',T('Cambia scelta','Change choice'),'',()=>select(0))
  button('finish',cfg?T('Conferma','Confirm'):T('Rivedi','Replay'),'',()=>cfg?parent.closeAlert(window,choice,it,audio):start())
 }
}
function select(id){choice=id;play(2);ui()}
function start(){choice=0;last=performance.now();seek(moving?0:end);ui()}
$('#back').onclick=()=>cfg?parent.closeAlert(window,0,it,audio):start()
$('#lang').onclick=()=>{it=!it;ui()}
$('#audio').onclick=()=>{audio=!audio;ui();play(2)}
$('#motion').onclick=()=>{moving=!moving;if(!moving)seek(end);else if(!choice)start();ui()}
function loop(now){
 if(moving&&frame<end&&now-last>=60){
  last=now;frame++;pose()
  if(frame===20)play(0)
  if(frame===52){play(1);ui()}
  if(frame===end)ui()
 }
 requestAnimationFrame(loop)
}
start();requestAnimationFrame(loop)
