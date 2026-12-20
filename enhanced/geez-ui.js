const $=q=>document.querySelector(q),cfg=window.visit,canvas=$('canvas'),ctx=canvas.getContext('2d')
let it=cfg?.it??true,audio=cfg?.sound??false,moving=cfg?.moving??!matchMedia('(prefers-reduced-motion: reduce)').matches
const T=(a,b)=>it?a:b,mine=cfg?.mine??3
const decode=s=>Uint8Array.from(atob(s),x=>x.charCodeAt(0))
const bg=decode(data.bg.data),map=decode(data.map),buf=ctx.createImageData(320,200)
const pal=Array.from({length:256},(_,i)=>{
 const j=(i>>3)*3,l=i%8,p=data.bg.palette
 return [p[j]*(.76+l*.06)+l*2,p[j+1]*(.72+l*.07),p[j+2]*(.8+l*.05)+5,255]
})
for(const s of Object.values(data.castImages))s.px=decode(s.data)
let pixels
function player(key,label,dy=0){
 const film=data.films[key],sprites=film.assets.map(name=>data.castImages[name]),n=sprites.length,render=true
 /*VM*/
 const root=obj(n+film.tracks.findIndex(t=>t[0]===label))
 function blit(k,x,y){
  const s=sprites[k.id];x-=s.ox;y-=s.oy
  if(key==='GDE'&&k.id<3){x-=66;y+=31}

  const w=Math.min(k.w??s.w,s.w-k.sx,320-x),h=Math.min(k.h??s.h,s.h-k.sy,200-y)
  for(let j=Math.max(0,-y);j<h;j++)for(let i=Math.max(0,-x);i<w;i++){
   const v=s.px[(j+k.sy)*s.w+i+k.sx]
   if(v===s.key)continue
   const pos=(y+j)*320+x+i
   let c=0
   for(let m=0;m<5;m++){
    const ix=(k.mask>>>(4*m))&15
    c|=(ix===13?1:ix===8?(pixels[pos]>>m)&1:ix<=7?(v>>ix)&1:0)<<m
   }
   pixels[pos]=c
   // Continue cropped edges of the original portraits outside the moving frame.
   if(key==='GDE'&&k.id===2&&i===0){
    for(let d=1;d<=x;d++){
     const v2=s.px[j*s.w+Math.abs(d%16-8)]
     pixels[pos-d]=v2===s.key?c:v2
    }
   }
   if(/^GB(S|La|Ra|Rb)\.win$/.test(film.assets[k.id])&&j===s.h-1){
    for(let d=pos+320,l=1;d<64000;d+=320,l++){
     const v2=s.px[(j-Math.abs(l%18-9))*s.w+i]
     pixels[d]=v2===s.key?c:v2
    }
   }
  }
 }
 return ()=>tick(root,0,dy)
}
const topo=ctx.createImageData(640,400)
const inks=['191324','412337','eeb875','c38856','704738','8c4c34','ab623e','426a72'].map(x=>[...x.match(/../g).map(c=>parseInt(c,16)),255])
map.forEach((v,i)=>topo.data.set(inks[v],i*4))
function detail(){
 canvas.width=640;canvas.height=400
 ctx.putImageData(topo,0,0)
 if(it){
  ctx.fillStyle='#eeb875';ctx.fillRect(580,352,48,37)
  ctx.fillStyle='#412337';ctx.font='8px monospace'
  ;['Asfalto','Sterrato','Ferrovia','Oleodotto'].forEach((v,j)=>ctx.fillText(v,582,360+j*9))
 }
 const [x,y,u,v]=data.rects[mine-1],cx=(x+u)>>1,cy=(y+v)>>1
 for(let i=-13;i<=13;i++)for(const d of [-1,1]){
  ctx.fillStyle='#280e20';ctx.fillRect(cx+i-3,cy+i*d-3,7,7)
 }
 ctx.fillStyle='#ff4933'
 for(let i=-13;i<=13;i++)for(const d of [-1,1])ctx.fillRect(cx+i-1,cy+i*d-1,3,3)
}
let stage,result,frame,cast,last,bray=new Audio('data:audio/wav;base64,'+data.bray)
function pose(t){
 let cue=t<25?'GSU':t<39?'GSD':t<55?'GLF':t<59?'GST':'G'
 if(stage==='map')cue='GMU'
 if(stage==='talk')cue='G'
 if(stage==='exit')cue=result===120&&t<14?'GMD':'GDE'
 if(cast.key!==cue){
  if(cue==='GLF'&&moving&&audio)bray.play().catch(()=>{})
  cast.key=cue;cast.main=player(cue,cue)
  if(cue==='GSD')cast.base=player('G','G')
  if(cue==='G')cast.lips=player('G','GMouth')
 }
 pixels=bg.slice()
 if(cue!=='GDE')cast.donkey()
 if(cue==='GSD')cast.base()
 cast.main()
 if(cue==='G'&&t<(stage==='talk'?45:105))cast.lips()

}
function paint(){
 for(let i=0;i<64000;i++){
  const y=i/320|0,x=i%320,level=Math.max(0,Math.min(7,6-(y>>6)-(Math.abs(x-160)>>6)+((x^y)&1)))
  buf.data.set(pal[pixels[i]*8+level],i*4)
 }
 ctx.putImageData(buf,0,0)
}
function scene(name){
 stage=name;frame=0;last=performance.now()
 if(stage==='intro')result=0
 if(stage==='detail')detail()
 else{
  canvas.width=320;canvas.height=200
  cast={donkey:player('GDE','Donkey',42)}
  const target=moving?0:{intro:32,ask:60,map:7,talk:6,exit:34}[stage]
  if(stage==='ask')frame=59
  do{pose(frame++)}while(frame<=target)
  paint()
 }
 ui()
}
function ui(){
 document.documentElement.lang=T('it','en')
 $('#lang').textContent=T('EN','IT')
 $('#audio').textContent='Audio '+(audio?'ON':'OFF')
 $('#motion').textContent=moving?T('Ferma','Still'):T('Anima','Animate')
 $('#back').textContent=cfg?T('Annulla','Cancel'):T('Ricomincia','Restart')
 $('#back').hidden=!!cfg&&!!result
 $('nav').replaceChildren()
 function action(id,label,fn,hint){
  const b=document.createElement('button');b.id=id;b.textContent=label;b.onclick=fn
  if(hint){const sm=document.createElement('small');sm.textContent=hint;b.append(sm)}
  $('nav').append(b)
 }
 const line=i=>data.speech[i][it?0:1]
 const excluded=T('Miniera ','Mine ')+mine+T(' esclusa.',' ruled out.')
 $('b').textContent=['detail','exit'].includes(stage)?'DOC':'GEEZ'
 $('p').textContent={intro:line(0),ask:line(1),map:T('Guarda qui, Doc. Vedi il segno a matita?','Right here, Doc. See that pencil mark?'),detail:T('Nel sacchetto c’è scisto. In quel pozzo c’è solo gesso. ','Shale in the bag. Only gypsum in that shaft. ')+excluded,talk:line(2),exit:result===120?excluded:T('Elvira sente le vibrazioni prima di noi. Avviso le pattuglie. Stasera subiremo un danno in meno.','Elvira feels the tremors before we do. I’ll alert the patrols. One less point of damage tonight.')}[stage]
 if(stage==='ask'){
  action('map',T('Mostrami la carta','Show me the map'),()=>{result=120;scene('map')},T('Escludi una miniera','Rule out one mine'))
  action('talk',T('Che ha Elvira?','What’s wrong with Elvira?'),()=>{result=121;scene('talk');if(audio&&!moving)bray.play().catch(()=>{})},T('Danni stasera −1','Damage tonight −1'))
 }else if(stage==='exit')action('finish',cfg?T('Torna in città','Back to town'):T('Rivedi','Replay'),()=>cfg?parent.finishGeez(window,result,it,audio):scene('intro'))
 else action('next',stage==='map'?T('Esamina la carta','Inspect map'):T('Continua','Continue'),()=>scene(({intro:'ask',map:'detail',detail:'exit',talk:'exit'})[stage]))
}
$('#lang').onclick=()=>{it=!it;if(stage==='detail')detail();ui()}
$('#motion').onclick=()=>{moving=!moving;scene(stage)}
$('#back').onclick=()=>cfg?parent.finishGeez(window,0,it,audio):scene('intro')
$('#audio').onclick=()=>{audio=!audio;if(!audio)bray.pause();ui()}
function loop(now){
 if(moving&&stage!=='detail'&&now-last>=85&&frame<({intro:59,ask:150,map:8,talk:90,exit:result===120?52:38})[stage]){
  last=now;pose(frame++);paint()
 }
 requestAnimationFrame(loop)
}
scene('intro');requestAnimationFrame(loop)
