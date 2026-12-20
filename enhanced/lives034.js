const threads034=[
 ['Una macchina nera aspetta ogni sera fuori casa.','A black sedan waits outside every evening.','Ho riconosciuto il guidatore. Mi consegna le buste per conto di','I know the driver. He delivers envelopes on behalf of'],
 ['Qualcuno ha pagato il conto in sospeso.','Someone settled the outstanding bill.','I soldi vengono dalla cassa della fiera. Le chiavi le ha','The money is from the fair fund. The keys are with'],
 ['Una voce alla radio ripete sempre la stessa cifra.','A voice on the radio keeps repeating one number.','È il prezzo del mio silenzio. La voce è quella di','It’s the price of my silence. The voice belongs to'],
 ['È arrivato un biglietto di sola andata.','A one-way ticket arrived in the mail.','Partiamo insieme se la strada resta aperta. Al volante ci sarà','We’ll leave together if the road stays open. Driving the car will be'],
 ['Manca una fotografia dalla bacheca del municipio.','A photograph is missing from the town hall bulletin board.','Nella foto si vedeva il pozzo ancora aperto. Il negativo ce l’ha','The well was still open in that picture. The negative is with'],
 ['Ogni notte qualcuno lascia il cancello socchiuso.','Someone leaves the gate ajar every night.','Lo faccio io. Deve poter entrare senza farsi vedere anche','I do it. Someone else needs to sneak in too. It’s'],
 ['Un pacco senza mittente puzza di benzina.','An unmarked parcel smells of gasoline.','Dentro c’è la camicia di quella notte. A spedirla è stato chi mi ha visto scappare,','Inside is my shirt from that night. It was mailed by the one who saw me run,'],
 ['Un telefono squilla due volte, sempre a mezzogiorno.','A phone rings twice, always at noon.','È il segnale per cambiare nascondiglio. A chiamare è','It means I need a new hiding place. The caller is']
]
// A reversible shuffle of six decimal digits. Each round is a pair of
// additions modulo 1000. Mixed radices encode 1,058,400 possible profiles.
function number034(seed,i){
 let x=Math.floor(seed/1000),y=seed%1000
 for(let k=0;k<4;k++){
  x=(x+townRoll({seed:y,day:k},i,81))%1000
  y=(y+townRoll({seed:x,day:k},i,82))%1000
 }
 return x*1000+y
}
function cast034(s){
 const sites=[...new Set(residents.flatMap(a=>a.sites))]
 s.town.forEach((r,i)=>{
  const a=residents[i],pool=residents.map((_,j)=>j).filter(j=>![i,a.friend,a.rival].includes(j))
  let code=number034(s.seed,i)
  function take(n){const k=code%n;code=Math.floor(code/n);return k}
  const partner=pool[take(pool.length)],kind=take(threads034.length),day=1+take(9)
  const warm=!!take(2),nerve=1+take(6),social=1+take(5)
  const clue=sites[(i*7+take(7)*5)%sites.length]
  r.story={partner,kind,day,initial:day,warm,nerve,social,clue}
  r.bonds[partner]=r.story.warm?1:-1
 })
}
function traced034(s,p){
 return !!s.valley?.seen.includes(p.clue)
}
function plot034(s,i){
 const r=s.town[i],p=r.story,j=p.partner
 if(p.outcome||s.day<p.day||s.day>p.day+2||r.purpose==='rest'||['watch','radio','stranded','shelter'].includes(r.purpose))return
 if(i<5){
  const q=s.kbug,to=s.town[j].leg.from
  if(q.sites.includes(to)||to===q.closed||s.colony.held.includes(to))return
  q.routes[i][1]=to;r.leg.to=to;r.leg.end=r.leg.start+roadCost(s,r.leg.from,to)
 }
 const positive=townLike(s,i,j)+Number(traced034(s,p))+Number(r.shared!=null&&!r.betrayed)>=0
 r.purpose=positive?'visit':'confront'
 if(positive)r.friend=j
 else r.rival=j
}
function settle034(s,places){
 const relays=[]
 s.town.forEach((r,i)=>{
  const p=r.story,j=p.partner,b=s.town[j]
  if(s.day<p.day||p.outcome)return
  if(places[i]&&places[i]===places[j]&&!s.colony.held.includes(places[i])){
   const support=townLike(s,i,j)+Number(traced034(s,p))+Number(r.shared!=null&&!r.betrayed)+Number(r.delivered!=null)>=0
   p.outcome=support?'pact':'rift'
   townBond(s,i,j,support?2:-2);townBond(s,j,i,support?1:-2)
   if(support){
    r.progress++;b.progress++
    relays.push([i,j])
   }
   else{r.energy=Math.max(0,r.energy-1);b.mood=townLimit(b.mood-2)}
  }else if(s.day>=p.day+2){
   p.outcome='miss';townBond(s,i,j,-1);r.mood=townLimit(r.mood-1)
  }
  if(p.outcome)townRemember(s,i,p.outcome,j,places[i])
 })
 // Schedule only after everyone has resolved this evening. A lead travels at most one hop per night.
 for(const [i,j] of relays){
  const b=s.town[j],p=b.story
  if(p.outcome||p.day<=s.day+1)continue
  p.day=s.day+1
  townBond(s,j,p.partner,1)
  townRemember(s,j,'relay',i,places[j])
 }
}
function plotLine034(p,i){
 const a=threads034[p.kind]
 const obj=keepsakes034[i]
 return T(a[0],a[1])+' '+(p.warm?T('Da recuperare • ','To recover • '):T('Da nascondere • ','To hide • '))+T(obj[0],obj[1])+'.'
}
function plotSecret034(p,i){
 const a=threads034[p.kind]
 const obj=keepsakes034[i]
 return T(a[2],a[3])+' '+residents[p.partner].name+'. '+(p.warm?T('Insieme possiamo recuperare ','Together we can recover '):T('Devo far sparire ','I need to hide '))+T(obj[0],obj[1])+'.'
}

function aftermath034(s,id){
 const saved=id===110||id===112
 for(const i of [3,4]){
  const r=s.town[i]
  if(saved){
   r.mood=townLimit(r.mood+1)
   if(r.done==null)r.progress+=i===3&&id===112?2:1
   townBond(s,i,7-i,1)
  }else{
   r.energy=1;r.mood=-2
   townBond(s,i,7-i,-1)
  }
  townRemember(s,i,saved?'salvaged':'soot',7-i,28)
 }
}
