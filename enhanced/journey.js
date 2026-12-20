// The table is indexed by the 1-based place IDs in both editions.
// Travel and traffic use integer minutes. Campaign appointments stay at 9 and 15.
function roadClock(hour){
 const m=Math.round(hour*60)
 return String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0')
}
function roadDuration(minutes){
 const h=Math.floor(minutes/60),m=minutes%60
 return [h?h+' h':'',m?m+' min':''].filter(Boolean).join(' ')||'0 min'
}
function roadNow(s){return s.hour*60+Math.round(valleyTime(s)*60)}
function roadDay(s){
 const q=s.kbug
 const incident=q.closed||q.sites.find(i=>i<23||i===39)||[6,12,15,21,22][q.crew]
 const [a,b]=roadPoint(incident),[x,y]=roadPoint(24)
 const r=(Math.imul(s.seed+47*s.day+q.crew+1,2654435761)>>>0)
 const f=.45+((r>>>12)%4)/10
 const trouble={x:Math.round(x+(a-x)*f),y:Math.round(y+(b-y)*f),radius:24+(r%13),kind:q.closed?3:s.day===7?2:(r>>>8)%3,delay:q.closed?60:30+(r%3)*10,incident}
 s.roads={trouble,legs:[]}
 for(let i=0;i<5;i++){
  const [from,to]=q.routes[i]
  const start=660+5*((r>>>(i*5))%25)
  s.roads.legs.push({from,to,start,end:start+roadCost(s,from,to)})
 }
}
function roadPoint(i){
 const [x,y,a,b]=placeTable[i].rect
 return [Math.round((x+a)/2),Math.round((y+b)/2)]
}
function roadCost(s,a,b){
 if(a===b)return 0
 const base=journeyTable[a][b]
 if(base<25)return base
 const w=s.roads.trouble
 const [x,y]=roadPoint(a),[u,v]=roadPoint(b)
 const dx=u-x,dy=v-y
 const r=Math.max(0,Math.min(1,((w.x-x)*dx+(w.y-y)*dy)/(dx*dx+dy*dy||1)))
 return base+(Math.hypot(w.x-x-r*dx,w.y-y-r*dy)<=w.radius?w.delay:0)
}
function roadRoute(s,to){
 const from=s.place,direct=roadCost(s,from,to)
 let minutes=direct,via=0
 for(const k of visibleSites){
  if(k===from||k===to||k===s.kbug.closed)continue
  const cost=roadCost(s,from,k)+roadCost(s,k,to)
  if(cost<minutes){minutes=cost;via=k}
 }
 return {direct,minutes,via}
}
function roadPosition(s,i){
 const leg=s.roads.legs[i],now=roadNow(s)
 return now<leg.start?leg.from:now>=leg.end?leg.to:0
}
function roadExtra(s){
 const remaining=300-Math.round(60*valleyTime(s))
 if(!valleyReady(s)||remaining<5)return []
 const ids=[558],q=s.kbug
 if(s.place===18&&s.day===8&&!s.elmer&&remaining>=60&&roadNow(s)<=1020)ids.push(565)
 if(s.place===31&&elmerOpen(s)&&!s.roads.trouble.cleared&&remaining>=30&&(s.elmer||s.valley?.stock>0))ids.push(566)
 if(q.met==null)for(const [i,l] of s.roads.legs.entries()){
  if(s.survey?.pending?.who!==i&&l.from===s.place&&l.from!==l.to&&roadNow(s)<l.start&&s.trust[i]<4&&roadCost(s,l.from,l.to)<=remaining)ids.push(560+i)
 }
 return ids
}
function roadMove(s,id){
 if(!valleyReady(s))return false
 let to=s.place,via=0,minutes=5
 const ride=id>=560&&id<=564
 if(id>=601){
  to=id-600
  if(!visibleSites.includes(to))return false
  const best=roadRoute(s,to)
  if(!best.via)return false
  via=best.via;minutes=best.minutes
 }else if(!roadExtra(s).includes(id))return false
 else if(id===565)minutes=60
 else if(id===566)minutes=30
 else if(ride){
  to=s.roads.legs[id-560].to
  minutes=roadCost(s,s.place,to)
 }
 if(minutes+Math.round(valleyTime(s)*60)>300)return false
 const start=roadNow(s),v=valleyLedger(s)
 if(ride){
  const who=id-560,l=s.roads.legs[who]
  l.start=start;l.end=start+minutes;s.kbug.met=who
 }
 kbugTick(s,(start+minutes-1)/60)
 s.place=to
 for(const i of [via,to])if(i&&!v.seen.includes(i))v.seen.push(i)
 v.spent=(Math.round(v.spent*60)+minutes)/60
 s.log.push(id)
 if(id===565)s.elmer=true
 if(id===566){
  if(!s.elmer)v.stock--
  s.roads.trouble.delay=0;s.roads.trouble.cleared=true
  for(const leg of s.roads.legs)if(leg.start>=roadNow(s))leg.end=leg.start+roadCost(s,leg.from,leg.to)
 }
 if(ride)s.trust[id-560]++
 event(s,'road',id,to,via,minutes)
 kbugTick(s,(start+minutes)/60)
 return true
}
function roadLog(id,to,via,minutes){
 if(id===565)return T('Elmer è salvo. Da domani il carro attrezzi è a disposizione senza ricambi.','Elmer is safe. From tomorrow the tow truck costs no parts.')
 if(id===566)return T('Elmer ha liberato la strada.','Elmer cleared the road.')
 if(id===558)return T('Aspetti cinque minuti.','You wait five minutes.')
 return site(to)+' • '+(via?T('via ','via ')+site(via):namesCast[id-560]+' +1')+' • '+roadDuration(minutes)
}
function roadContact(s,i){
 if(s.survey?.pending?.who===i)return namesCast[i]+T(' • Rilievo • ',' • Survey • ')+site(kbugWhere(s,i))
 const here=kbugWhere(s,i),l=s.roads.legs[i]
 const label=namesCast[i]+' • '
 if(!here)return label+T('In viaggio → ','Driving → ')+site(l.to)+' • '+roadClock(l.end/60)
 return label+site(here)+(roadNow(s)<l.start&&l.from!==l.to?' → '+site(l.to)+' • '+roadClock(l.start/60):'')
}
function roadMap(s,id,line,action,e){
 const w=s.roads.trouble,here=id===s.place,now=roadNow(s),plan=roadRoute(s,id)
 const names=T(['Sabbia sulla carreggiata','Camion in panne','Guado allagato','Detriti dopo il mancato soccorso'],['Drifting sand','Stalled truck','Flooded crossing','Debris after a missed rescue'])
 pen.save()
 pen.fillStyle='#dd3b303f';pen.strokeStyle='#b93128';pen.lineWidth=2
 if(w.delay){pen.beginPath();pen.arc(w.x,w.y,w.radius,0,Math.PI*2);pen.fill();pen.stroke()}
 if(plan.via){
  pen.strokeStyle='#195464';pen.setLineDash([6,3]);pen.lineWidth=3
  pen.beginPath();pen.moveTo(...centre(s.place));pen.lineTo(...centre(plan.via));pen.lineTo(...centre(id));pen.stroke()
 }
 for(let i=0;i<5;i++){
  const l=s.roads.legs[i]
  if(kbugWhere(s,i))continue
  const t=(now-l.start)/(l.end-l.start),[x,y]=centre(l.from),[u,v]=centre(l.to)
  roadCar(pen,x+(u-x)*t,y+(v-y)*t,u<x,'#f8bc54')
 }
 pen.restore()
 elmerMap(s,id,line,action,e)
 if(typeof fuelMap==='function')fuelMap(s,id,line,e)
 if(!w.delay)line('small',T('Strada riaperta da Elmer.','Road reopened by Elmer.'))
 else line('small',names[w.kind]+' • '+site(w.incident)+' • +'+w.delay+T(' min nella zona rossa',' min through the red zone'))
 if(!here){
  action(500+id,T('Diretto ','Direct ')+roadDuration(plan.direct)+' → '+roadClock((now+plan.direct)/60))
  if(plan.via)action(600+id,T('Via ','Via ')+site(plan.via)+' → '+roadClock((now+plan.minutes)/60)+' (−'+(plan.direct-plan.minutes)+' min)')
 }else{
  action(558,T('Aspetta 5 min','Wait 5 min'))
  for(const n of roadExtra(s))if(n>=560&&n<=564){
   const l=s.roads.legs[n-560]
   action(n,T('Accompagna ','Drive ')+namesCast[n-560]+' → '+site(l.to)+' • '+roadDuration(roadCost(s,l.from,l.to))+' • +1')
  }
 }
 for(const [i,l] of s.roads.legs.entries()){
  if(l.to===id&&l.from!==l.to&&now<l.end)line('small',namesCast[i]+T(' arriva alle ',' arrives at ')+roadClock(l.end/60))
 }
}
function roadCar(g,x,y,left,color){
 g.save();g.translate(Math.round(x),Math.round(y));if(left)g.scale(-1,1)
 for(const [j,row] of ['   kkkkk   ','  kcbbbcK  ',' kccbbbbck ','kccccccccck','kyccccccllk','kkskkkkkskk','  k     k  '].entries())
 for(const [i,p] of [...row.toLowerCase()].entries())if(p!==' '){
  g.fillStyle=({k:'#18122b',c:color,b:'#bceddf',y:'#ff5946',l:'#ffffbc',s:'#878a9a'})[p];g.fillRect(i*2-10,j*2-6,2,2)
 }
 g.restore()
}
let roadFrame=0
function roadPaint(frame,points,f){
 pen.putImageData(frame,0,0)
 const k=points.length===3&&f>=points[1][2]?1:0
 const [x,y,a]=points[k],[u,v,b]=points[k+1]
 const p=Math.min(1,Math.max(0,(f-a)/(b-a)))
 const dx=u-x,dy=v-y,len=Math.hypot(dx,dy)||1
 const cx=x+p*dx,cy=y+p*dy
 pen.save()
 pen.strokeStyle='#174453';pen.lineWidth=4;pen.beginPath()
 pen.moveTo(points[0][0],points[0][1])
 if(k===1)pen.lineTo(x,y)
 pen.lineTo(cx,cy);pen.stroke()
 for(let n=0;n<12;n++){
  const d=9+(n*7+Math.floor(f*80))%20
  pen.fillStyle=n%2?'#e7b263':'#ffdf95'
  pen.fillRect(Math.round(cx-d*dx/len+Math.cos(n*4)*4),Math.round(cy-d*dy/len+Math.sin(n*3)*4),3,2)
 }
 roadCar(pen,cx,cy,dx<0,'#55e5cc');pen.restore()
}
function roadAnimate(s,from,via){
 if(!moving||from===s.place)return
 const token=++roadFrame,frame=pen.getImageData(0,0,640,400)
 const points=[[...centre(from),0]]
 if(via)points.push([...centre(via),roadCost(s,from,via)/(roadCost(s,from,via)+roadCost(s,via,s.place))])
 points.push([...centre(s.place),1])
 const begin=performance.now()
 function loop(now){
  if(token!==roadFrame||!chart.open)return
  const p=Math.min(1,(now-begin)/1150)
  if(p>=1){pen.putImageData(frame,0,0);return}
  roadPaint(frame,points,p*p*(3-2*p))
  requestAnimationFrame(loop)
 }
 requestAnimationFrame(loop)
}
function elmerOpen(s){
 return ![3,8,12].includes(s.day)&&(s.day<8||s.elmer)
}
function elmerNote(s){
 if(s.day===3)return T('Elmer è a pesca. Oggi niente benzina.','Elmer is fishing. No gas today.')
 if(s.day===8)return s.elmer?T('Elmer si riposa. Tornerà domani.','Elmer is resting. Back tomorrow.'):T('Elmer è al cono sudoccidentale. Trovalo entro le 18.','Elmer is at the southwest cone. Find him by 18:00.')
 if(s.day===12&&s.elmer)return T('Elmer è al laboratorio.','Elmer is at the lab.')
 return T('Elmer è ferito. Il distributore resta chiuso.','Elmer is injured. The station remains closed.')
}
function elmerMap(s,id,line,action,e){
 if(s.day===8&&!s.elmer){
  if(roadNow(s)<=17*60){
   const b=document.createElement('button')
   b.textContent=T('SOS • Elmer al cono sudoccidentale','SOS • Elmer at the southwest cone')
   b.onclick=()=>selectPlace(18);e.append(b)
   if(id===18){
    line('output',T('Una formica insegue Elmer sul crinale. Aiutalo a raggiungere il carro attrezzi entro le 18 per conservare i servizi del distributore.','An ant is chasing Elmer on the ridge. Get him to his tow truck by 18:00 to keep the station open.'))
    if(s.place===18)action(565,T('Salva Elmer • 1 h','Rescue Elmer • 1 h'))
   }
  }else line('small',T('Troppo tardi. Hanno portato Elmer al Melville.','Too late. They took Elmer to Melville.'))
 }
 if(id!==31)return
 if(!elmerOpen(s))line('output',elmerNote(s))
 else if(!s.roads.trouble.cleared){
  line('small',T('Il carro attrezzi può riaprire la strada per il resto della giornata.','The tow truck can clear the road for the rest of the day.'))
  if(s.place===31)action(566,T('Invia Elmer • 30 min • ','Send Elmer • 30 min • ')+(s.elmer?T('favore','favour'):T('1 ricambio','1 part')))
 }
}
