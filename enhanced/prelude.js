function makePrelude(data){
 const panel=$('#prelude'),game=$('main'),g=$('#screen').getContext('2d',{alpha:false})
 const buffer=g.createImageData(320,200),bg=atob(background.data)
 let seed,run,pose,at,dialogue,stamp
 const reel={open:false,notebook:false,begin,advance}
 function player(film,sprites,labels){
  const n=film.assets.length,render=true
  let pal=background.palette,frame=0,fade
  /*VM*/
  const named=k=>obj(n+film.tracks.findIndex(t=>t[0]===k))
  const roots=labels.map(named)
  const list=[]
  function blit(k,x,y){list.push([k,x,y])}
  return ()=>{
   list.length=0
   for(const root of roots)tick(root,0,0)
   if(fade){
    const t=Math.min(1,(frame-fade.at)/fade.len)
    pal=fade.from.map((v,i)=>Math.round(v+(fade.to[i]-v)*t))
   }
   const indices=Uint8Array.from(bg,c=>c.charCodeAt(0))
   for(const [k,x,y] of list){
    const a=sprites[k.id],left=x-a.ox,top=y-a.oy
    const w=Math.min(a.w-k.sx,k.w??a.w,320-left),h=Math.min(a.h-k.sy,k.h??a.h,200-top)
    for(let j=Math.max(0,-top);j<h;j++)for(let i=Math.max(0,-left);i<w;i++){
     const v=a.px[(j+k.sy)*a.w+i+k.sx]
     if(v===a.key)continue
     let c=0
     for(let p=0;p<5;p++){
      const channel=k.mask>>>(4*p)&15
      c|=(channel===13?1:channel<8?(v>>channel)&1:0)<<p
     }
     indices[(top+j)*320+left+i]=c
    }
   }
   const fire=labels[0]==='PunkPrelude'&&frame>=31
   const shades=Array.from({length:224},(_,i)=>{
    const j=Math.floor(i/7)*3,l=i%7
    return [pal[j]*(.72+l*.072)+l*2,pal[j+1]*(.67+l*.078),pal[j+2]*(.75+l*.057)+6,255]
   })
   for(let j=0;j<64000;j++){
    const x=j%320,y=j/320|0
    const shade=5-Math.floor((Math.abs(x-142)+Math.abs(y-110)*.65)/54)+((x+y)&1)
    buffer.data.set(shades[indices[j]*7+Math.max(0,Math.min(6,shade+(fire?1:0)))],4*j)
   }
   g.putImageData(buffer,0,0);frame++
  }
 }
 function caption(){
  $('#sub b').textContent=run?T('Doc · fuori campo','Doc · voice-over'):'Biff'
  $('#sub div').textContent=run?(reel.notebook?T('Afferrai il quaderno. Quando alzai gli occhi la pietra era già in aria.','I grabbed the notebook. When I looked up the stone was already in the air.'):T('Gridai a Biff di mollare la pietra. Mi prese alla lettera.','I yelled at Biff to drop the stone. He took me at my word.')):dialogue[it?0:1]
  if(run&&at>=31)$('#sub div').textContent=T('La pietra toccò terra. In un attimo la stanza prese fuoco.','The stone hit the floor. In an instant the room was ablaze.')
 }
 function labels(){
  document.documentElement.lang=T('it','en')
  document.title=$('#prelude h1').textContent=T('La pietra di Biff','Biff’s Stone')
  $('#still').textContent=moving?T('Pausa','Pause'):T('Riproduci','Play')
  $('#music').textContent='Audio '+(audio?'ON':'OFF')
  $('#language').textContent=T('English','Italiano')
  $('#slug').textContent=T('Interno · Casa di Doc','Interior · Doc’s house')
  $('#premise').textContent=run?T('Il campione si scalda tra le dita di Biff.','The sample heats up in Biff’s hand.'):T('La carta sotto il campione comincia a fumare. Che cosa fai?','The paper under the sample starts to smoke. What do you do?')
  $('#choices').hidden=run
  $('#rush').innerHTML=T('Avverti Biff<small>Intervieni subito · 2 focolai</small>','Warn Biff<small>Act quickly · 2 fires</small>')
  $('#book').innerHTML=T('Salva il suo quaderno<small>4 focolai · fiducia +1 se vinci</small>','Save his notebook<small>4 fires · trust +1 if you win</small>')
  $('#cut').hidden=!run
  $('#cut').textContent=T('Vai all’incendio','Skip to fire')
  $('#next').hidden=!run||moving
  $('#next').textContent=T('Fotogramma','Next frame')
  $('#cancel').hidden=!cfg||run
  $('#cancel').textContent=T('Torna al distretto','Back to district')
  $('#footnote').textContent=T('Se spegni il fuoco recuperi una carica. Se perdi, ti risvegli al Melville.','Put out the fire to recover a charge. Lose and wake up at Melville.')
  caption()
 }
 function begin(number){
  seed=number;reel.open=true;run=false;at=0;stamp=performance.now()
  game.hidden=true;panel.hidden=false
  dialogue=data.lines[seed%2]
  pose=player(data.btb,data.talk,['BTB','BTBMouth'])
  pose();labels()
 }
 function choose(book){
  run=true;reel.notebook=book;at=0;stamp=performance.now()
  pose=player(film,data.prelude,['PunkPrelude'])
  pose();labels()
 }
 function cut(){
  reel.open=false;panel.hidden=true;game.hidden=false
  playFire(seed,reel.notebook?4:2)
  if(innerWidth<781)$('#view').scrollIntoView({block:'center'})
 }
 function stepScene(){
  if(run&&at>=40){cut();return}
  at++;pose()
  if(run&&at===31){
   caption()
   if(audio)new Audio('data:audio/wav;base64,'+data.impact).play().catch(()=>{})
  }
 }
 function advance(now){
  if(moving&&now-stamp>=(run?(at===40?1150:95):110)){stamp=now;stepScene()}
 }
 for(const a of [...data.prelude,...data.talk])if(a)a.px=Uint8Array.from(atob(a.data),v=>v.charCodeAt(0))
 $('#still').onclick=()=>{moving=!moving;labels()}
 $('#music').onclick=()=>{audio=!audio;labels()}
 $('#language').onclick=()=>{it=!it;labels()}
 $('#next').onclick=stepScene
 $('#cut').onclick=cut
 $('#rush').onclick=()=>choose(false)
 $('#book').onclick=()=>choose(true)
 $('#cancel').onclick=()=>parent.finishFire(window,0,it,audio)
 return reel
}
