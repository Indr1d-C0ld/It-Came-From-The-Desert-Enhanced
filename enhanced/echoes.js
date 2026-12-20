// A resolved tape leads to a second dispatch. Keep any overnight breach first.
function echoDispatch(s,sites,closed){
 const i=s.cases?.findIndex(f=>f.end?.day===s.day-1)
 if(i==null||i<0)return
 const f=s.cases[i]
 const pool=[[21,31,12,22],[27,20,28,33],[13,14,15,25]][f.kind]
 const offset=f.end.choice+2*Number(!f.end.ok)
 const place=pool.slice(offset).concat(pool.slice(0,offset)).find(p=>p!==sites[0]&&p!==closed)
 sites[1]=place
 f.echo={day:s.day,place,radar:i===2}
 return i
}
function echoCall(f){
 const incident=[
  [T('La cassa recuperata ticchetta. Il magazziniere è rimasto chiuso dentro con la bolla di consegna.','The recovered crate is ticking. A clerk is locked inside with the delivery slip.'),
   T('Il camion dei detonatori ha perso una ruota. Tirate fuori il corriere e la bolla prima che prenda fuoco.','The detonator truck lost a wheel. Get the courier and the delivery slip out before it burns.')],
  [T('Fra i ricambi c’è una bobina. Chi l’ha provata è svenuto. Portate fuori il tecnico e il nastro.','A spare reel turned up in the box. Its operator collapsed. Get him and the tape out.'),
   T('Il ladro della cassetta ha lasciato una bobina in un locale invaso dal fumo. Il custode è ancora dentro.','The thief left a reel in a smoke-filled room. The caretaker is still inside.')],
  [T('La pressione è tornata. Due tecnici sono intrappolati sotto la botola con la pianta delle condotte.','Pressure is back. Two technicians are trapped below the hatch with the pipe survey.'),
   T('Una condotta ha ceduto. Il cartografo si aggrappa alla scaletta con la pianta sotto il braccio.','A main burst. The surveyor is clinging to a ladder with the map under his arm.')]
 ]
 return incident[f.kind][Number(!f.end.ok)]
}
function echoStory(s,i){
 const q=s.kbug
 return i===1&&q.echo!=null?echoCall(s.cases[q.echo]):kbugStories[q.stories[i]][it?0:1]
}
function echoItem(f){
 return T(['Bolla di consegna','Bobina di Jackie','Pianta delle condotte'],['Delivery slip','Jackie’s reel','Pipe survey'])[f.kind]
}
function echoShaft(s,e){
 const sites=surveySites(s.seed)
 return sites.map((p,j)=>j).filter(j=>!s.survey?.seen[j]&&s.survey?.pending?.index!==j)
  .sort((a,b)=>journeyTable[e.place][sites[a]]-journeyTable[e.place][sites[b]])[0]
}
function echoSpend(s,i,h){
 const e=s.cases[i].echo,next=s.cases[i+1]
 if(!e.ready||e.used)return
 if(!e.radar&&(!next||next.truth==null))return
 if(!e.radar&&!next.end&&!next.proof){
  next.proof=667
  e.used='proof'
 }else{
  const j=echoShaft(s,e)
  if(j==null){
   e.used='trust'
   const f=s.cases[i],who=f.end.choice?f.b:f.a
   const before=s.trust[who]
   s.trust[who]=Math.min(4,before+1)
   e.gain=s.trust[who]-before
  }else{
   const r=s.survey??={seen:Array(6).fill(false)}
   r.seen[j]=true;e.used='survey';e.shaft=j
  }
 }
 e.spent=s.day
 s.events.push([s.day,h,'echo',i,2])
}
function echoTick(s,h){
 const q=s.kbug,i=q.echo
 if(i==null||!q.done[1])return
 const e=s.cases[i].echo
 if(e.outcome)return
 e.outcome=q.done[1]
 e.ready=e.outcome!=='lost'
 s.events.push([s.day,h,'echo',i,e.ready?1:0])
 echoSpend(s,i,h)
}
function echoOrders(s,i){
 const e=s.cases[i]?.echo
 if(!e||!valleyReady(s)||e.used)return []
 if(e.outcome==='lost'&&!e.ready)return s.place===e.place&&valleyTime(s)<=3.5?[680+i]:[]
 if(i===2||e.radar)return []
 return [670+i]
}
function echoMove(s,id){
 const i=id%10
 if(!echoOrders(s,i).includes(id))return false
 const e=s.cases[i].echo
 s.log.push(id)
 if(id>=680){
  const v=valleyLedger(s),end=roadNow(s)+90
  kbugTick(s,(end-1)/60)
  v.spent=(end-60*s.hour)/60
  e.ready=true;e.recovered=s.day
  event(s,'echo',i,3)
  echoSpend(s,i,end/60)
  kbugTick(s,end/60)
 }else{
  e.radar=true
  event(s,"echo",i,4)
  echoSpend(s,i,roadNow(s)/60)
 }
 return true
}
function echoLog(s,i,stage){
 const f=s.cases[i],e=f.echo
 const text=[T('Disperso. Cerca sul posto.','Missing. Search on site.'),T('Materiale in salvo','Material secured'),
  e.used==='proof'?T('Pista verificata • ','Lead verified • ')+caseStory(s.cases[i+1])[0]:
  e.used==='survey'?T('Radar esteso • ','Wide radar • ')+site(surveySites(s.seed)[e.shaft]):
  T('Tutte le gallerie coperte • fiducia +','All tunnels covered • trust +')+e.gain,
  T('Recupero sul posto','Recovered on site'),T('Destinato al radar','Assigned to radar'),T('Riservato al prossimo nastro','Reserved for next tape')]
 return echoItem(f)+' • '+text[stage]
}
function echoMap(s,id,line,e){
 s.cases.forEach((f,i)=>{
  if(f.echo?.place!==id||f.echo.outcome!=='lost'||f.echo.ready)return
  line('strong',echoItem(f)+T(' • cerca qui per 90 min',' • search here for 90 min'))
  for(const code of echoOrders(s,i)){
   const b=document.createElement('button')
   b.textContent=T('Recupera • ','Recover • ')+echoItem(f)
   b.onclick=()=>{if(decide(s,code)){draw();selectPlace(id)}}
   e.append(b)
  }
 })
}
function echoPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('La scia del segnale','Signal Trail')
 if(!aiming&&(valleyReady(s)||s.phase)){
  const e=s.cases.filter(f=>f.echo&&!f.echo.used).at(-1)?.echo
  button(T('La scia del segnale','Signal Trail'),e?site(e.place):T('Diario delle indagini','Investigation log'),openEcho,true)
  if(e)$('nav').prepend($('nav').lastChild)
 }
}
function openEcho(){
 if(aiming||portal.open)return
 const s=state,page=document.createElement('section')
 page.style.cssText='max-width:980px;margin:auto;padding:14px;color:#ffe1a5;font:15px/1.45 monospace'
 function add(parent,tag,text,fn){
  const el=document.createElement(tag);el.textContent=text
  if(fn)el.onclick=fn
  parent.append(el);return el
 }
 const close=()=>{portal.close();portal.replaceChildren()}
 const head=add(page,'header','')
 add(head,'strong',T('KBUG / DIARIO DELLE INDAGINI','KBUG / INVESTIGATION LOG')+'   •   '+(s.day+1)+' / 15')
 add(head,'button',T('Chiudi','Close'),close)
 const grid=add(page,'div','')
 grid.style.cssText='display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,260px),1fr));gap:12px;margin:12px 0'
 const tapes=[]
 for(let i=0;i<3;i++){
  const f=s.cases[i],card=add(grid,'div','')
  card.style.cssText='padding:10px;background:#231822;border:1px solid #79513d;min-width:0'
  const title=add(card,'strong','0'+(i+1)+' / '+(f?caseStory(f)[0]:T('In attesa','Stand by')))
  title.style.color=f?'#88e0c3':'#b89e8d'
  if(!f){
   add(card,'p',T('In onda dal giorno ','On air from day ')+(5*i+1))
   continue
  }
  const tape=add(card,'canvas','')
  tape.style.cssText='width:100%;display:block;image-rendering:pixelated;margin:10px 0'
  tapes.push([tape,f])
  add(card,'button',T('Apri nastro','Open tape'),()=>{close();openCase(i)})
  if(!f.end){
   add(card,'p',T('Dopo la decisione ascolta la seconda chiamata del mattino seguente.','After the decision, listen to the second call the following morning.'))
   continue
  }
  const e=f.echo
  add(card,'p',f.end.ok?caseStory(f)[5][f.truth]:caseStory(f)[6])
  if(!e){add(card,'strong',T('Domattina • chiamata in arrivo','Incoming call tomorrow morning'));continue}
  add(card,'strong',(e.day+1)+' • '+site(e.place)).style.color='#fd9862'
  add(card,'p',echoCall(f))
  const status=e.outcome?({local:T('Abitante','Local'),crew:T('Squadra','Crew'),player:T('Tu','You'),relief:T('Riserva','Backup'),lost:T('Soccorso mancato','Missed rescue')})[e.outcome]:T('Entro le ','By ')+s.kbug.deadline+':00'
  add(card,'strong',status+' • '+echoItem(f))
  if(e.recovered!=null)add(card,'p',T('Recupero al giorno ','Recovered on day ')+(e.recovered+1))
  if(e.used){
   add(card,'p',echoLog(s,i,2)).style.color='#89e0c6'
   if(e.used==='proof')add(card,'p',echoLink(s,i))
   continue
  }
  if(e.outcome==='lost'&&!e.ready)add(card,'p',T('Recupera sul posto • 90 min','Recover on site • 90 min'))
  else add(card,'p',e.radar?T('Destinazione • radar del nido','Destination • nest radar'):T('Riservato alla prossima indagine.','Reserved for the next investigation.'))
  if(!valleyReady(s))continue
  if(!e.ready)add(card,'button',T('Sulla mappa','Show on map'),()=>{close();showMap.click();selectPlace(e.place)})
  if(!e.outcome)add(card,'button',T('Ascolta KBUG','Listen to KBUG'),()=>{close();openKbug()})
  for(const id of echoOrders(s,i)){
   const j=echoShaft(s,e)
   const label=id>=680?T('Recupera • 90 min','Recover • 90 min'):j==null?T('Destina alla fiducia','Assign to trust'):T('Destina al radar • ','Assign to radar • ')+site(surveySites(s.seed)[j])
   add(card,'button',label,()=>{close();act(id);openEcho()})
  }
 }
 add(page,'p',T('La destinazione è definitiva. Il radar copre la galleria libera più vicina al momento del recupero. Se tutte sono già coperte, il testimone scelto guadagna fiducia fino al limite di 4.','Assignments are final. Radar covers the nearest available shaft when the item is secured. If all are covered, your chosen witness gains trust up to 4.'))
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
 for(const [t,f] of tapes)caseTape(t,f)
}
function echoLink(s,i){
 const f=s.cases[i],next=s.cases[i+1]
 if(!next||f.echo?.used!=='proof')return ''
 if(f.kind===0)return T('Il numero sulla bolla identifica il nastro originale di Jackie nel deposito KBUG.','The slip number identifies Jackie’s original tape in the KBUG storeroom.')
 if(f.kind===2)return T('La pianta rivela un condotto fino alla cabina KBUG. Dentro c’è la copia integrale del nastro.','The survey shows a conduit to the KBUG booth. Inside is an uncut copy of the tape.')
 return next.kind===0?T('Sul lato B Jackie detta il numero del manifesto di carico. Il registro chiarisce il percorso dei detonatori.','On side B Jackie reads out the manifest number. The register reveals the route of the detonators.'):T('Sul lato B è inciso il rapporto del turno di notte. La voce del tecnico identifica il guasto.','Side B holds the night shift report. The technician identifies the fault.')
}
