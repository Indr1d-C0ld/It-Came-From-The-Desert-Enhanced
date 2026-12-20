// Fixed geometry. Select reachable side paths by their cost relative to the main trail.
function prepareEcho(s,m){
 const [a,b]=m.points
 if(!m.sites){
  const first=flood(m,a),last=flood(m,b)
  m.sites=swarmData.holes[s.index].map(i=>{
   const center=(i%50*8+4)+(Math.floor(i/50)*9+4)*400
   const pos=[center,...dirs.map(d=>center+d)].find(j=>m.open[j])
   if(pos==null)throw Error('Missing approach')
   return {pos,cost:first[pos]+last[pos]-first[b]}
  }).filter(p=>p.cost>=20)
 }
 s.flags??=0
 const support=s.support
 const site=m.sites[(Math.floor(s.seed/8)+support)%m.sites.length]
 s.signal=site.pos;s.detour=site.cost;s.side=false
 s.guard={pos:s.signal,stage:-1}
}
function available(s){return s.signal!=null&&!s.armed&&!(s.flags&(1<<s.floor))}
function switchGoal(s){
 if(!available(s)||s.done)return
 s.side=!s.side
 follow(s)
}
function rescue(s){
 s.flags|=1<<s.floor;s.side=false;s.route=[]
 if(!s.floor){s.hp=Math.min(4+s.bonus,s.hp+1);s.fuel+=2+s.support;s.message='saved'}
 else s.message='radio'
}
function hatch(s){
 const a=s.guard
 if(!a||s.armed)return
 if(a.stage===-1){
  if(distance(a.pos,s.pos)>124)return
  const d=path(caves[s.index],s.pos,a.pos).length
  if(d>30)return
  a.stage=0
 }
 const k=a.stage++*24
 a.frame=swarmData.emergence[k+1]
 if(swarmData.emergence[k]===2){
  s.ants.push({pos:a.pos,dir:2,awake:false,angle:14})
  s.guard=null
 }
}
function echoPanel(s){
 document.title=T('SOS · Pozzo nove','SOS · Shaft Nine')
 text('h1',T('Pozzo nove','Shaft Nine'))
 const can=available(s),button=$('#sos')
 const label=s.floor?T('Diversivo','Decoy'):T('SOS minatore','Miner SOS')
 button.hidden=!can;button.disabled=paused||!!s.done
 text('#sos',s.side?T('R · Torna alla pista','R · Main trail'):'R · '+label)
 $('#radio').hidden=false
 const reward=s.floor?T('Dimezza lo sciame al ritorno.','Halves the swarm on the way back.'):T('Soccorso · +1 vita, +','Rescue · +1 health, +')+(2+s.support)+T(' getti.',' bursts.')
 text('#radio',can?T('Rosa • ','Pink • ')+reward+T(' Deviazione iniziale +',' Initial detour +')+s.detour+T(' passi.',' steps.'):
  [s.flags&1?T('Minatore salvo','Miner safe'):'',s.flags&2?T('Diversivo attivo','Decoy active'):''].filter(Boolean).join(' · '))
 if(s.side){
  text('#goal',label)
  text('#mission',s.floor?T('Raggiungi la radio e accendila prima di innescare la carica.','Reach the radio and switch it on before arming the charge.'):T('«Qui pozzo nove… la mia lampada si sta spegnendo.» Raggiungi il minatore.','“Shaft nine here… my lamp is dying.” Reach the miner.'))
  text('#use',s.floor?T('Accendi','Enable'):T('Soccorri','Rescue'))
 }
 if(s.done===1)text('#pauseScreen p',T('Il pozzo crolla alle tue spalle. ','The shaft collapses behind you. ')+(s.flags&1?T('Un minatore torna a casa.','A miner goes home.'):T('Resta un appello senza risposta.','One call went unanswered.'))+(s.flags&2?T(' La radio trasmette ancora.',' The radio is still on air.'):''))
}
function paintSignal(s,x,y,t){
 if(x<-35||x>355||y<-35||y>235)return
 const rows=s.floor?[
 '..........7..','.........7...','........7....','.......7.....','..333333333..','.3bbbbbbbb63.','.3a888886a63.','.3a111111a63.','.3a777771a63.','.3a111111a63.','.3a111116a63.','..333333333..'
 ]:[
 '....33333....','...3666663...','..367777663..','.3666ddd6663.','.33333333333.','..3a77777a3..','..3a81818a3..','...3a666a3...','..333aaa333..','.3bb36663bb3.','3a6b38883b6a3','3aab38883baa3','.33b3aaa3b33.','...3333333...','...3aa3aa3...','..3333.3333..'
 ]
 dot(x-10,y+6,21,4,0)
 rows.forEach((row,j)=>[...row].forEach((c,i)=>{if(c!=='.')dot(x+i-6,y+j-8,1,1,parseInt(c,16))}))
 const r=4+(t>>1)%12
 for(const sign of [-1,1])for(let i=-3;i<=3;i++)dot(x+sign*(r+6-Math.abs(i>>1)),y-6+i,1,1,31)
 if(s.guard?.stage>=0){
  const n=3+s.guard.frame*3
  for(let i=0;i<8;i++)dot(x+Math.round(Math.cos(i*.785)*n),y+Math.round(Math.sin(i*.785)*n),2,2,6)
 }
}
