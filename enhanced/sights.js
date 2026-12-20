const colors=ink.concat('161325 291932 482238 632a36 843537 aa4839 d86745 f79554 f9bb73 ffe5aa fff7de 75e6d2 ffda60 69e4cd ffe191 ffffff'.split(' '))
for(const s of Object.values(sprites)){
 const c=document.createElement('canvas'),g=c.getContext('2d')
 c.width=s.w;c.height=s.h;s.surface=c
 const raw=atob(s.data),im=g.createImageData(s.w,s.h)
 for(let i=0;i<raw.length;i++){
  const p=raw.charCodeAt(i)
  if(p!==s.key)im.data.set([...colors[p].match(/../g).map(a=>parseInt(a,16)),255],4*i)
 }
 g.putImageData(im,0,0)
}
const track=name=>obj(n+film.tracks.findIndex(t=>t[0]===name))
let hand,head,age,ends,flash,bursts,delay,frameY,pace
const keys=new Set()
addEventListener('keydown',e=>{
 if(aiming===2&&/^Arrow/.test(e.key)){keys.add(e.key);e.preventDefault()}
})
addEventListener('keyup',e=>keys.delete(e.key))
addEventListener('blur',()=>keys.clear())
function start(){
 aiming=2;tries=5;age=flash=delay=0;bursts=[];keys.clear()
 pace=shift(state).storm?4:6
 hand={x:160,y:120,vx:0,vy:0}
 head=track('AntBeBig');ends=[{},{}];play('ants');draw()
}
function labels(){
 $('#auto').disabled=!!delay
 $('#brief').textContent=T('La formica è addosso a te. Spezza entrambe le antenne!','The ant is on you. Break both antennae!')
 $('#aimbar b').textContent=T('Antenne rimaste — ','Antennae left — ')+ends.filter(e=>!e.hit).length+T('   •   Colpi — ','   •   Shots — ')+tries
 $('#hint').textContent=T('Tocca le estremità segnate oppure muovi il mirino con le frecce e spara con spazio.','Tap the marked tips or move the sights with the arrow keys and press space to fire.')
}
function sprite(id,x,y){
 const s=sprites[id];ctx.drawImage(s.surface,x-s.ox,y-s.oy)
}
function blit(k,x,y){
 if(k.id<52||k.id>67||k.id%2)return sprite(k.id,x,y)
 const i=+(k.id>=60),end=ends[i],pose=1+(k.id-52)%8/2
 if(end.hit)return sprite(end.base,end.x,end.y)
 sprite(k.id,x,y)
 const name='BigA'+(i?'R':'L')+pose+'blast'
 const piece=track(name),op=film.tracks[piece.id-n][2][0]
 const u=x+(op[2]<<16>>16),v=y+(op[4]<<16>>16)
 sprite(op[0],u,v)
 const s=sprites[op[0]]
 Object.assign(end,{piece,x,y,base:k.id,left:u-s.ox,top:v-s.oy,w:s.w,h:s.h,cx:u-s.ox+(s.w>>1),cy:v-s.oy+(s.h>>1)})
}
function fire(x=hand.x-27,y=hand.y-58){
 if(delay)return
 hand.x=x+27;hand.y=y+58;hand.vx=hand.vy=0
 const pad=matchMedia('(pointer:coarse)').matches?9:0
 const hit=ends.find(e=>!e.hit&&x>=e.left-pad&&x<e.left+e.w+pad&&y>=e.top-pad&&y<e.top+e.h+pad)
 if(hit){hit.hit=true;bursts.push(hit)}
 flash=moving?3:0;tries--;play('gunshot')
 if(!tries||ends.every(e=>e.hit))delay=moving?12:1
 labels()
}
function paint(){
 if(delay&&!--delay)return act(ends.every(e=>e.hit)?8:1)
 const dir=(a,b)=>+keys.has('Arrow'+a)-keys.has('Arrow'+b)
 ;[hand.x,hand.vx]=step(hand.x,hand.vx,dir('Right','Left'),40,300)
 ;[hand.y,hand.vy]=step(hand.y,hand.vy,dir('Down','Up'),70,160)
 if(moving)age++
 // The storm changes cadence, while the seed and day set the initial height.
 if(!head.pc||(moving&&age%pace===1)){
  frameY=23+Math.round(4*Math.sin(age*.09+(state.seed+state.day)%7))
  tick(head,0,frameY)
 }else replay(head,0,frameY)
 for(const e of bursts)if(moving)tick(e.piece,e.x,e.y)
 for(const e of ends)if(!e.hit){
  for(const a of [-1,1])for(const b of [-1,1]){
   const x=e.left+(a>0?e.w:-1),y=e.top+(b>0?e.h:-1)
   dot(x-(a>0?5:0),y,6,1,7);dot(x,y-(b>0?4:0),1,5,7)
  }
 }
 const {x,y}=hand
 sprite(87,x,y+flash*2)
 if(flash){sprite(86,x-13,y-6);flash--}
 for(const d of [-1,1]){
  dot(x-29+8*d,y-58,5,1,2);dot(x-27,y-60+8*d,1,5,2)
 }
 dot(x-27,y-58,1,1,8)
}
function replay(o,x,y){
 for(const k of [...o.kids.values()].sort((a,b)=>a.z-b.z)){
  if(k.id>=n)replay(k,x+k.x,y+k.y)
  else blit(k,x+k.x,y+k.y)
 }
}
return {start,fire,paint,labels,step,targets:()=>ends.map(e=>[e.cx,e.cy])}
