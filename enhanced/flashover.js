// One environmental tick per six animation frames. Edges follow the room layout.
const links034=[[4,6],[3,7],[5],[1,7],[0,5,6],[2,4],[0,4,7],[1,3,6]]
function room034(seed,targets){
 const s=ignition(seed,true)
 Object.assign(s,{wet:Array(8).fill(0),foam:Array(8).fill(0),smog:Array(8).fill(0),
  wire:randomFire(s,8),power:true,vent:0,tool:0,cans:3,step:0,clock:0,shock:0,spread:0,cleared:0,
  used:0,peak:0,wind:randomFire(s,2)?1:-1,stun:0})
 const pool=[1,2,3,4,5,6,7]
 for(let k=1;k<targets;k++){
  const i=pool.splice(randomFire(s,pool.length),1)[0]
  s.levels[i]=1+randomFire(s,Math.min(2,rules.cap[i]))
 }
 s.heat=s.levels.reduce((a,b)=>a+b)
 return s
}
function current034(s){
 const hot=new Set()
 if(s.power){
  hot.add(s.wire)
  if(s.wet[s.wire])for(const i of hot)for(const j of links034[i])if(s.wet[j])hot.add(j)
 }
 return hot
}
function hit034(s,j){
 const i=j.i
 if(i<0)return
 const h=s.levels[i]
 if(j.tool){
  s.foam[i]=14
  s.levels[i]=Math.max(0,h-3)
  s.smog[i]=Math.max(0,s.smog[i]-2)
  if(h)s.used++
 }else{
  s.wet[i]=12
  for(const k of links034[i])s.wet[k]=Math.max(5,s.wet[k])
  if(current034(s).has(i)){
   s.shock++;s.stun=12
   s.levels[s.wire]=Math.min(rules.cap[s.wire],s.levels[s.wire]+1)
   return
  }
  s.levels[i]=Math.max(0,h-1)
 }
 s.ages[i]=48
}
function tick034(s){
 if(s.done)return
 if(s.stun)s.stun--
 for(const j of s.jets)if(++j.age===12)hit034(s,j)
 s.jets=s.jets.filter(j=>j.age<12)
 if(++s.clock%6===0){
  s.step++
  const prev=[...s.levels],cloud=[...s.smog],hot=current034(s)
  for(let i=0;i<8;i++){
   const h=prev[i],up=links034[i].filter(k=>Math.sign(rules.x[i]-rules.x[k])===s.wind)
   const drift=s.vent?Math.max(0,...up.map(k=>cloud[k]-4)):0
   s.smog[i]=Math.min(12,Math.max(drift,cloud[i]+(h?1+(h>=3): -1)-(s.vent?4:0),0))
   s.peak=Math.max(s.peak,s.smog[i])
   if(cloud[i]>=7&&s.smog[i]<7&&s.vent)s.cleared++
   if(h&&!s.foam[i]&&!s.wet[i]){
    s.ages[i]-=s.vent?10:6
    if(s.ages[i]<=0){s.levels[i]=Math.min(h+1,rules.cap[i]);s.ages[i]=48}
   }
   if(!h&&!s.foam[i]){
    const source=links034[i].some(k=>prev[k]>=2&&(!s.vent||up.includes(k)))
    const arc=s.wet[i]&&hot.has(i)&&s.step%4===0
    if(arc||(!s.wet[i]&&source&&randomFire(s,s.vent?6:15)===0)){
     s.levels[i]=1;s.ages[i]=48;s.spread++
    }
   }
   if(s.wet[i])s.wet[i]--
   if(s.foam[i])s.foam[i]--
  }
 }
 s.heat=s.levels.reduce((a,b)=>a+b)
 if(!s.heat)s.done=110
 if(s.heat>=20||s.shock>=3)s.done=111
}
function action034(key){
 if(s.done||paused||burst||s.stun)return
 if(key==='tool'){s.tool=1-s.tool;ui();paint();return}
 if(key==='power')s.power=false
 else s.vent=1-s.vent
 started=true
 if(!timed)order(-1)
 else ui()
}
function ui034(){
 const hot=current034(s)
 for(const key of ['tool','vent','power']){
  const b=$('#'+key)
  b.disabled=!!(s.done||burst||paused||s.stun||(key==='power'&&!s.power))
  b.setAttribute('aria-pressed',String(key==='power'?!s.power:!!s[key]))
 }
 $('#tool').textContent=(s.tool?T('Estintore','Extinguisher'):T('Acqua','Water'))+' ⇄ '+s.cans
 $('#vent').textContent=T('Ventola ','Fan ')+(s.vent?(s.wind>0?'→':'←'):'OFF')
 $('#power').textContent=s.power?T('Stacca corrente','Cut power'):T('Corrente isolata','Power off')
 $('#help').textContent=T('⇄ cambia getto. Acqua −1, bagna anche i vicini. Estintore −3, blocca le fiamme per 14 turni. La ventola dirada il fumo ma accelera il fuoco sottovento.','⇄ switches tools. Water −1, wets neighbors too. Extinguisher −3, blocks flames for 14 turns. Fan clears smoke but feeds fires downwind.')
 $('#extra').textContent=T('1–8 o tocco. ≋ bagnato · ⚡ in tensione. Tre scosse e perdi. Il fumo impone la mira libera o la ventilazione.','1–8 or tap. ≋ wet · ⚡ live. Three shocks end the run. Use free aim or ventilation in smoke.')
 $('#stats').textContent=T('Scosse ','Shocks ')+s.shock+'/3 · '+T('Fumo ','Smoke ')+Math.round(Math.max(...s.smog)*100/12)+'% · '+(s.power?'⚡ '+[...hot].map(i=>i+1).join(', '):T('Isolato','Offline'))
 if(s.stun&&!s.done)$('#status').textContent=T('Scossa! Attendi o premi Spazio.','Shock! Wait or press Space.')
 if(s.shock>=3)$('#goal').textContent=T('Scarica elettrica','Electric shock')
 buttons.forEach((b,i)=>{
  const blind=s.smog[i]>=7
  b.disabled=!!(b.disabled||blind||s.stun||(s.tool&&!s.cans))
  if(blind)b.innerHTML=(i+1)+' · ?<small>'+T('Fumo','Smoke')+'</small>'
  b.firstChild.textContent=(hot.has(i)?'⚡':'')+(s.wet[i]?'≋':'')+(s.foam[i]?'◆':'')+b.firstChild.textContent
 })
}
function air034(){
 // Fixed opaque shades and ordered stippling preserve palette indices.
 const hot=current034(s)
 for(let i=0;i<8;i++){
  const x=rules.x[i],y=rules.y[i],v=s.smog[i]
  for(let k=0;k<36;k++){
   const dx=k*17%33-16,dy=k*11%7
   if(s.wet[i]||s.foam[i]){
    ctx.fillStyle=s.foam[i]?['#d9ffff','#b3c9b9','#8299a8'][k%3]:['#255d9b','#428bbb','#7cdafa'][(k+(frame>>2))%3]
    ctx.fillRect(x+dx,y+dy+7,2+k%4,1)
   }
  }
  if(hot.has(i)){
   ctx.fillStyle=frame%8<4?'#fff4a8':'#ff9424'
   for(let p=0;p<10;p++)ctx.fillRect(x+9-(p%5)+(p>=5?-1:0),y-6+p,3,1)
  }
  if(!v)continue
  for(let k=0;k<12;k++){
   const age=(frame+k*13+i*11)%74,r=4+v+Math.floor(age/7)
   const cx=x+Math.round(9*Math.sin((age+i*7)*.15)+s.vent*s.wind*age*.6),cy=y-age-5
   for(let a=-r;a<=r;a++)for(let b=-r;b<=r;b++){
    const d=a*a+b*b
    if(d>r*r||((a*3+b*5)&15)>=v-age/12+2)continue
    ctx.fillStyle=['#342e40','#484053','#5b5266','#756778','#978894'][Math.min(4,Math.floor((r-b)*2/r)+(d>r*r*.8?1:0))]
    ctx.fillRect(cx+a,cy+b,1,1)
   }
  }
 }
 for(const j of s.jets)if(j.tool)for(let k=0;k<18;k++){
  ctx.fillStyle=k%2?'#d9ffff':'#b3c9b9'
  ctx.fillRect(j.x+k*13%17-8,j.y-5*j.age+k%9,3,3)
 }
}
function nozzle034(x,y){
 if(!s.tool)return
 const fill=(dx,dy,w,h,c)=>{ctx.fillStyle=c;ctx.fillRect(x+dx,y+dy,w,h)}
 fill(-10,12,20,17,'#241329')
 fill(-9,13,18,14,'#902f32')
 fill(-8,13,13,14,'#e63816')
 fill(-7,14,2,12,'#ff9424')
 fill(-9,16,18,4,'#fff4a8')
 fill(-6,10,12,4,'#484053')
 fill(-4,10,8,2,'#b3c9b9')
 for(let j=0;j<s.cans;j++)fill(-6+5*j,22,3,3,'#d9ffff')
}
