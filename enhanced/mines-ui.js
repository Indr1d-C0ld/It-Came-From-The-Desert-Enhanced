const $=q=>document.querySelector(q),ctx=$('canvas').getContext('2d',{alpha:false}),cfg=window.mineConfig
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
let scene=0,layerKey=0,t=0,last=0,step=0,result=0,seed=cfg?.seed??195707,ac
const T=(a,b)=>it?a:b
/*ACTORS*/
const frames=backs.map(bg=>{
 const raw=atob(bg.data),img=ctx.createImageData(320,200)
 for(let i=0;i<64000;i++){
  const x=i%320,y=i/320|0,j=raw.charCodeAt(i)*3
  const shade=6-Math.floor((Math.abs(x-144)+Math.abs(y-80))/48)+((x^y)&1)
  for(let c=0;c<3;c++)img.data[4*i+c]=bg.palette[j+c]*(.55+.065*shade)
  img.data[i*4+3]=255
 }
 return img
})
const backup=cfg?.backup??true
function rect(x,y,w,h,c){ctx.fillStyle=c;ctx.fillRect(x,y,w,h)}
function receiver(){
 const dark='#151222',rim='#c08054',lit='#ffe390'
 rect(13,93,296,100,dark);rect(14,91,292,98,rim);rect(15,93,290,95,'#563341')
 for(let y=95;y<188;y+=4)rect(16,y,288,1,'#6a4140')
 for(const x of [19,295])for(const y of [96,179]){
  rect(x,y,5,5,dark);rect(x,y,4,4,rim);rect(x+1,y+1,3,1,dark)
 }
 rect(29,101,207,78,rim);rect(29,101,206,77,dark);rect(33,105,198,69,'#102634')
 for(let x=36;x<231;x+=12)rect(x,106,1,67,'#204448')
 for(let y=110;y<174;y+=10)rect(34,y,196,1,'#204448')
 const pulses=minePlan(seed),signal=pulses.codes[pulses.target-2].split(' ')
 const scan=t*10%200
 for(let i=0;i<196;i++){
  const d=i%49,hi=d>=6&&d<(signal[Math.floor(i/49)]==='—'?39:17)
  const y=hi?122:155
  rect(34+i,y-1,1,4,'#287867')
  rect(34+i,y,1,2,i<scan?'#ccff9b':'#65cd98')
  if(d===6||d===(signal[Math.floor(i/49)]==='—'?39:17))rect(34+i,122,1,34,'#88ffc1')
 }
 rect(34+scan,106,1,66,'#ffe095')
 for(let y=105;y<127;y+=4){rect(245,y,42,3,dark);rect(245,y+3,42,1,rim)}
 for(let r=21;r>0;r--){
  const color=r>18?dark:r===18?rim:r>14?'#976158':r===14?lit:'#32243c'
  for(let j=-r;j<=r;j++){
   const w=Math.floor(Math.sqrt(r*r-j*j))
   rect(266-w,153+j,w*2+1,1,color)
  }
 }
 for(let i=3;i<15;i++)rect(266+(i*.55|0),153-i,2,1,lit)
 rect(261,178,11,4,dark);rect(262,179,9,2,scan<150?'#ff643c':rim)
}
function paint(){
 scene=step===3?(result===422?minePlan(seed).target:result-418):step===1?1:0
 ctx.putImageData(frames[scene],0,0)
 if(step<2)animateActor(scene)
 if(step===2)receiver()
 t++
}
function play(){
 if(!audio||step!==2)return
 t=0
 ac??=new AudioContext()
 const plan=minePlan(seed)
 plan.codes[plan.target-2].split(' ').forEach((mark,i)=>{
  const o=ac.createOscillator(),g=ac.createGain(),start=ac.currentTime+.05+i*.42,end=start+(mark==='—'?.31:.11)
  o.frequency.value=690;g.gain.setValueAtTime(0,start);g.gain.linearRampToValueAtTime(.08,start+.01)
  g.gain.setValueAtTime(.08,end-.02);g.gain.linearRampToValueAtTime(0,end)
  o.connect(g).connect(ac.destination);o.start(start);o.stop(end)
 })
}
function go(n,id=0){step=n;result=id;t=0;layerKey++;paint();ui();play()}
function finish(id){
 if(cfg)parent.closeMine(window,id,it,audio,moving)
 else{seed=(seed+1)%1000000;go(0)}
}
function ui(){
 document.documentElement.lang=it?'it':'en'
 document.title=$('strong').textContent=T('QUINDICI DISTINTIVI','FIFTEEN BADGES')
 $('#lang').textContent=T('EN','IT')
 $('#motion').textContent=moving?T('Ferma','Pause'):T('Anima','Animate')
 $('#audio').textContent=audio?T('Audio sì','Sound on'):T('Audio no','Sound off')
 $('#back').textContent=cfg?T('Indietro','Back'):T('Nuova','New')
 $('#back').hidden=!!cfg&&step===3
 $('nav').replaceChildren()
 function button(id,str,fn){const b=document.createElement('button');b.id=id;b.textContent=str;b.onclick=fn;$('nav').append(b)}
 const [ms,ps]=lines[it?0:1],plan=minePlan(seed)
 let title,body
 if(step===0){title=T('15.00 • CAPOSQUADRA','15:00 • SUPERVISOR');body=ms[0][1]}
 if(step===1){
  title=T('SCERIFFO','SHERIFF')
  body=(backup?(cfg?.jackie?T('Jackie confermò la mia storia. ','Jackie backed my story. '):T('Aprii il dossier sulla scrivania. ','I opened my file on his desk. ')):T('Senza Jackie o due prove, ero solo. ','Without Jackie or two pieces of evidence, I was alone. '))+ps[backup?3:4][0]
 }
 if(step<2)button('next',step?T('Sintonizza','Tune in'):T('Chiama lo sceriffo','Call sheriff'),()=>go(step+1))
 if(step===2){
  title=T('SEGNALE  ','SIGNAL  ')+plan.codes[plan.target-2]
  body=T('Dalla M-1 hanno raggiunto un altro pozzo. Abbina i quattro impulsi al codice del pozzo per inviare il treno.','They fled M-1 for another shaft. Match the four pulses to its code to send the train.')+(backup?T(' I vice in città riducono i danni di 1. Se li mandi al secondo pozzo, il salvataggio è certo.',' Deputies in town prevent 1 damage. Send them to the other shaft for a guaranteed rescue.'):'')
  plan.codes.forEach((c,i)=>button('m'+(i+2),'M-'+(i+2)+'   '+c,()=>go(3,420+i)))
  if(backup)button('both',T('Copri entrambi','Cover both'),()=>go(3,422))
  button('repeat',T('Riascolta','Replay'),()=>{audio=true;t=0;ui();play()})
 }
 if(step===3){
  const m=mineOutcome(seed,backup,result)
  title='M-'+m.target+' • '+(m.saved?T('IN SALVO','RESCUED'):T('SILENZIO','SILENCE'))
  body=(m.saved?T('Il primo a uscire era un ragazzino col casco del padre. All’alba i minatori rinforzeranno il settore più debole (+1, massimo 4).','First out was a kid wearing his father’s hard hat. At dawn the miners will shore up the weakest sector (+1, max 4).'):T('Al binario ci aspettava una fila di caschi vuoti. Avevo mandato il treno al pozzo sbagliato.','A row of empty hard hats waited on the platform. I had sent the train to the wrong shaft.'))+(m.guard?T(' I vice presidiano la città.',' The deputies guard the town.'):'')
  button('finish',cfg?T('Rientra','Return'):T('Altra partita','Play again'),()=>finish(result))
 }
 $('b').textContent=title;$('p').textContent=body
}
$('#lang').onclick=()=>{it=!it;ui()}
$('#audio').onclick=()=>{audio=!audio;if(!audio&&ac){ac.close();ac=null}ui();play()}
$('#motion').onclick=()=>{moving=!moving;ui()}
$('#back').onclick=()=>finish(0)
function loop(now){if(moving&&step<3&&now-last>=85){last=now;paint()}requestAnimationFrame(loop)}
go(0);requestAnimationFrame(loop)
