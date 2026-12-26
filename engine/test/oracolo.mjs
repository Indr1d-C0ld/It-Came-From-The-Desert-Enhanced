// Gioca le stesse partite di engine/app/banco.cpp con il JavaScript originale e ne stampa l'impronta.
//   node oracolo.mjs PRIMO QUANTI [--tutto | --discesa | --ospedale | --sfida | --lame | --incendio | --volo | --fronte | --soccorso | --riserva | --paese | --voci | --visite | --notti]
import fs from 'node:fs'
import path from 'node:path'
import {fileURLToPath} from 'node:url'
const enh=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../../enhanced')
const leggi=p=>fs.readFileSync(path.join(enh,p),'utf8')
const cause=JSON.parse(leggi('../analysis/research/admissions.json'))
const ghiaccio=JSON.parse(leggi('../analysis/research/ice.json'))
// il volo chiede solo se il convoglio potrebbe partire: di front-bridge.js serve quella domanda, non le tre scelte del convoglio
const volo="if(typeof canDeploy==='function'&&canDeploy(s))set.push(80,81,82)"
if(!leggi('campaign-core.js').includes(volo))throw Error('convoglio')
// la valle libera: gli stessi file che pack.mjs mette in testa alla pagina, senza interfaccia. Della ricognizione serve solo l'elenco delle bocche
const luoghi=JSON.parse(leggi('../analysis/research/places.json')),visibili=Object.keys(luoghi).map(Number).filter(i=>luoghi[i].rect[2])
const strade=JSON.parse(leggi('../analysis/research/journey.json')),taniche=JSON.parse(leggi('../analysis/research/fuel.json')),comando=JSON.parse(leggi('../analysis/research/command.json'))
const bocche='function surveySites'+leggi('survey-core.js').split('function surveySites')[1].split('function surveyAvailable')[0]
// gli episodi 034, 035 e 036 si agganciano a town-core.js come fanno build034, build035 e build036. Nettuno non c'è: nessuno cerca Jackie
function paese036(n){
 let t=leggi('town-core.js')
 const k=(a,b)=>{if(!t.includes(a))throw Error('aggancio '+a);t=t.replace(a,()=>b)}
 let o=''
 if(n>7)o+=leggi('lives034.js').replace('7-i,28','7-i,24').replace('kind=take(threads034.length)','kind=take(8)+8*(townRoll(s,i,150)%2)')+leggi('leads035.js')
 if(n>8)k('function townDay(s){','function townDay(s){\n schedule035(s)')
 o+=n>8?leggi('dispatch035.js'):'function closure035(){return false}\n'
 if(n>9){
  k('if(typeof cast034==="function"&&!s.town[0].story)cast034(s)','if(!s.town[0].story)cast034(s);press036(s)')
  k('r.aid=s.day;r.progress+=2','r.aid=s.day;r.debt=Math.min(2,r.debt+1);r.progress+=2')
  k('r.delivered=s.day','r.delivered=s.day;r.jealous=false')
  k('r.mood+r.rapport+residents[i].nerve','r.mood+r.rapport+opinion036(s,i)+residents[i].nerve')
  k('r.rapport>=2&&r.shared==null','r.rapport+Math.sign(opinion036(s,i))>=2&&r.shared==null')
  o+=leggi('memory036.js')+(n>16?leggi('neptune-bridge.js').split('function neptuneLog')[0]:'\nfunction needsSearch(){return false}\n')
 }
if(n>10){
  k('r.aid=s.day;r.debt=','r.aid=s.day;delete r.shaken;r.debt=')
  const h=(testo,a,b)=>{if(!testo.includes(a))throw Error('aggancio '+a);return testo.replace(a,()=>b)}
  o=h(o,'return !!s.valley?.seen.includes(p.clue)','return !!p.photo||!!s.valley?.seen.includes(p.clue)')
  let c=h(leggi('rooms037.js'),"r.rapport++;r.mood=townLimit(r.mood+1)\n  if(r.done==null)","r.rapport++;delete r.shaken;r.mood=townLimit(r.mood+1)\n  if(r.done==null)")
  if(n>11){
   c=h(c,'if(v.items.length)r.home={day:s.day,items:v.items,guest:v.guest}','if(v.items.length){r.home={day:s.day,items:v.items,guest:v.guest};file038(s,v.i)}')+leggi('case038.js')
   o=h(o,'const reports036={',"const reports036={\n leak038:[-1],pressure038:[-1],"+(n>12?'record039:[1],':''))
  }
  o+=c+(n>12?leggi('shadows039.js'):'')+'\nfunction finishNight037(s){\n const a=chapter(s)\n if(s.day%5===4){s.phase=1;'+leggi('campaign-core.js').split('if(s.day%5===4){s.phase=1;')[1].split('\n}')[0]+'\n}\n'
 }

 // 040, 041, 042: gli stessi agganci di build040, build041 e build042, senza pagine
 if(n>13){
  const h=(testo,a,b)=>{if(!testo.includes(a))throw Error('aggancio '+a);return testo.replace(a,()=>b)}
  const regole=(f,fino)=>leggi(f).split(fino)[0]
  o=h(o,'const reports036={',"const reports036={\n honour040:[1],print040:[-1],"+(n>15?'snoop042:[-1],press042:[-1],':''))
  o+=regole('legacy040.js','const names040')
  if(n>14){
   k('townRoll(s,i,6)%9<a.social','townRoll(s,i,6)%9<r.mind.care')
   o=h(o,'r.home==null&&!r.betrayed','!r.betrayed')
   o=h(o,'if(!v||!Number.isInteger(id)||id<1700','if(v&&id===1704)return listen041(s)\n if(!v||!Number.isInteger(id)||id<1700')
   o=h(o,'if(k!==3&&(v.items.length===2||v.items.includes(k)))','if(k!==3&&(v.items.length+Number(!!v.listen)>=2||v.items.includes(k)||r.home?.items.includes(k)))')
   const nuovo=/hook\('if\(v\.items\.length\)\{r\.home=\{day:s\.day,items:v\.items,guest:v\.guest\};file038\(s,v\.i\)\}',`([\s\S]*?)`\)/.exec(leggi('build041.mjs'))[1]
   o=h(o,'if(v.items.length){r.home={day:s.day,items:v.items,guest:v.guest};file038(s,v.i)}',nuovo)
   o=h(o,"townRemember(s,v.i,v.items.length?'visit037'","townRemember(s,v.i,v.items.length||v.listen?'visit037'")
   const c=leggi('climate041.js')
   o+=c.split('function sky041')[0]+'function dawn041'+c.split('function dawn041')[1].split('function mind041')[0]+'function listen041'+c.split('function listen041')[1].split('function forecast041')[0]
  }
  if(n>15){
   o=h(o,'delete s.visit\n  return finishNight037(s)','delete s.visit\n  return start042(s,20*(v.items.length+Number(!!v.listen)))')
   o+=leggi('after042.js')
  }
 }
 return o+t+';'
}
const contea=n=>!n?'':(n>8?valle035():leggi('valley.js'))+';'+(n>12?leggi('kbug-core.js').replace("if(typeof townDay==='function')townDay(s)","if(typeof townDay==='function'){townDay(s);morning039(s)"+(n>13?';dawn040(s)':'')+(n>14?';dawn041(s)':'')+(n>15?';wake042(s)':'')+'}'):leggi('kbug-core.js'))+';'+leggi('journey.js')+';'+(n>1?leggi('fuel.js')+';':'')+(n>2?bocche+';'+leggi('ronda.js')+';'+leggi('colony.js')+';':'')+(n>3?leggi('ties.js')+';':'')+(n>4?leggi('secrets.js')+';':'')+(n>5?leggi('echoes.js')+';':'')+(n>6?paese036(n):'')
// gli abitanti: come in pack.mjs, solo i numeri
const indole=JSON.parse(leggi('pack.mjs').match(/const dispositions=(\[[^\]]*\])/)[1].replaceAll("'",'"'))
const gente=leggi('residents.txt').trim().split('\n').map((l,i)=>{const [name,,luoghi,rel]=l.split('|'),[friend,rival]=rel.split(' ').map(Number),[social,nerve]=indole[i].split('').map(Number);return {name,sites:luoghi.split(' ').map(Number),friend,rival,social,nerve}})
const gesti=n=>n<4?'':`,gesti:s=>s.dark?[]:s.visit?[0,1,2].filter(k=>s.visit.items.length+Number(!!s.visit.listen)<2&&!s.visit.items.includes(k)&&!s.town[s.visit.i].home?.items.includes(k)).map(k=>1700+k)${n>14?'.concat(s.town[s.visit.i].home&&!s.visit.listen&&s.visit.items.length<2?[1704]:[])':''}${n>15?'.concat(1800)':''}:[...tieOrders(s)${n>4?',...caseOrders(s)':''}${n>5?',...s.cases.flatMap((_,i)=>echoOrders(s,i))':''}${n>6?`,...residents.flatMap((a,i)=>{
 const r=s.town[i],o=townOrders(s,i)
 if(valleyReady(s)&&r.shared!=null&&r.kept==null&&!r.betrayed&&townCanMeet(s,r.conflict,30))o.push(950+i)
 if(townLettersHere(s,a.rival).includes(i)&&townCanMeet(s,a.rival,30))o.push(1000+i)

 return o})`:''}${n>8?',...available035(s,active035(s))':''}${n>9?`,...residents.flatMap((_,i)=>debt036(s,i)?[1500+i]:[]),...(pressReady036(s)?s.wire.flatMap((_,k)=>Array.from({length:82},(_,j)=>2000+100*k+j).filter(id=>pressAllowed036(s,id))):[])`:''}${n>10?',...residents.flatMap((_,i)=>canBook037(s,i)?[1600+i]:[])':''}${n>11?',...residents.flatMap((_,i)=>orders038(s,i).map(k=>100000+10*i+k))':''}${n>12?',...s.shadows.flatMap((f,j)=>orders039(s,f).map(k=>110000+10*j+k))':''}${n>13?',...s.legacies.flatMap(f=>orders040(s,f).map(k=>120000+10*f.k+k))':''}${n>15?',...(valleyReady(s)?[1800]:[])':''}]${n>6?',abita:townWhere':''}`
const azioni=n=>!n?'':`,livello:${n},azioni:s=>s.visit||s.dark?[]:valleyActs(s).concat(roadExtra(s)${n>1?',fuelChoices(s)':''}${n>2?',watchOrders(s),colonyOrders(s)':''}),spesi:s=>Math.round(valleyTime(s)*60),percorso:roadRoute,dove:kbugWhere${gesti(n)}${n>9?',opinione:opinion036':''}${n>11?',strada:route038,regge:valid038':''},termine:${n>12?'deadline039':'null'}${n>14?',cielo:weather041':''}${n>15?',notturne:nightOrders042,stanco:tired042':''}`
function valle035(){
 const a='if(!s.colony?.held.includes(place)&&',t=leggi('valley.js')
 if(!t.includes(a))throw Error('valle')
 return t.replace(a,()=>'if(!closure035(s,place)&&!s.colony?.held.includes(place)&&')
}
function nucleo036(t,n){
 const k=(a,b)=>{if(!t.includes(a))throw Error('aggancio '+a);t=t.replace(a,()=>b)}
 if(n>8){
  k('if(s.town)townNight(s)','if(s.town){townNight(s);night035(s)'+(n>9?';close036(s)':'')+(n>10?';nightCircle037(s)':'')+(n>12?';evening039(s)':'')+(n>13?';dusk040(s)':'')+(n>14?';dusk041(s)':'')+'}')
  k('function decide(s,id){','function decide(s,id){\n'+(n>9?' if(Number.isSafeInteger(id)&&id>=2000)return pressMove036(s,id)\n if(Number.isInteger(id)&&id>=1500&&id<1538)return debt036(s,id-1500,true)\n':'')+' if(Number.isInteger(id)&&id>=1100&&id<=1103)return incident035(s,id)')
 }
 if(n>10){
  k('function decide(s,id){','function decide(s,id){\n'+(n>15?' if(s.dark||id===1800)return Number.isSafeInteger(id)&&move042(s,id)\n':'')+' if(s.visit)return nightChoice037(s,id)\n'+(n>13?' if(Number.isSafeInteger(id)&&id>=120000&&id<120030)return move040(s,id)\n':'')+(n>12?' if(Number.isSafeInteger(id)&&id>=110000&&id<110030)return move039(s,id)\n':'')+(n>11?' if(Number.isSafeInteger(id)&&id>=100000&&id<100380)return move038(s,id)\n':'')+' if(Number.isInteger(id)&&id>=1600&&id<1638)return book037(s,id-1600)')
  k('function options(s){','function options(s){\n'+(n>15?' if(s.dark)return nightOrders042(s).map(o=>o.id)\n':'')+' if(s.visit)return [1703]')
  k('if(s.day%5===4){s.phase=1;','if(s.invite&&begin037(s))return true\n '+(n>15?'return start042(s)\n ':'')+'if(s.day%5===4){s.phase=1;')
 }
 return t
}
const gioco=(melville,ice,lama,fuoco,aereo,carri,ritorno,valle=0)=>Function('schedule','expeditionPage','liveRadio','causes','window','iceCalendar','placeTable','visibleSites','journeyTable','fuelWindows','patrolData','residents',contea(valle)+(ritorno?leggi('chase-bridge.js')+';':'')+(aereo?(carri?leggi('front-bridge.js').split('function frontLog')[0]:leggi('front-bridge.js').split('function frontResult')[0])+leggi('flight-bridge.js')+';':'')+(fuoco?'const cinematicFire=true;'+(valle>7?leggi('fire-bridge.js').replace('s.fire=id','s.fire=id;aftermath034(s,id)'):leggi('fire-bridge.js'))+';':'')+(lama?leggi('blade-bridge.js')+';':'')+(ice?leggi('ice-bridge.js')+';':'')+(melville?leggi('ward-bridge.js')+';':'const admitted=undefined,chartBranch=undefined;')+leggi('director.js').split('function displayCut')[0]+leggi('serial.js')+nucleo036(carri?leggi('campaign-core.js'):leggi('campaign-core.js').replace(volo,''),valle)+
 ';return {startGame,options,decide,ending,damage,secret,admitted,chartBranch'+azioni(valle)+'}')(JSON.parse(leggi('timetable.json')),'',true,cause,{},ghiaccio,luoghi,visibili,strade,taniche,comando,gente)
const giochi=[gioco(false,false),gioco(true,false),gioco(true,true),gioco(true,true,true),gioco(true,true,true,true),gioco(true,true,true,true,true),gioco(true,true,true,true,true,true),gioco(true,true,true,true,true,true,true),...[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17].map(n=>gioco(true,true,true,true,true,true,true,n))]
const cose=['rescue','flight','duty','rest','work','help','received','avoid','clash','argued','done','listen','secret','betrayed','gossip','aid','protect','sent','letter','pact','rift','miss','relay','salvaged','soot','save035','lost035','local035','crew035','worry036','envy036','rethink036','air036','debt036','asked036','clear036','book037','rain037','visit037','leave037','journal037','photo037','letter037','guest037','call037','support037','date037','cold037','print038','talk038','intercept038','take038','proof038','retry038','well038','give038','threat038','charge039','hide039','log039','copy039','talk039','recorded039','peace039','missing040','resolve040','loss040','grudge040','alive040','find040','care040','kept040','printStory040','delay041','rest041','listen041','warn042','met042','trust042','story042','caught042']
const fame=['aid','protect','betrayed','sent','save035','lost035','local035','rescue','clash','pact','missing','safe','leak038','pressure038','record039','honour040','print040','snoop042','press042']
let g
const fasi=s=>s.phase
function impronta(s){
 let o='';const n=v=>o+=Number(v)+',',lista=v=>{for(const x of v)n(x);o+=';'}
 ;[s.seed,s.day,s.hour,fasi(s),s.mask,s.guards,s.ammo,s.place,s.finish??-1,s.expedition??0,s.rescues??0,s.ward??-1,!!s.crash,s.blade??0,!!s.cutInjury,s.fire??0,!!s.smoke].forEach(n);o+=';'
 lista(s.log);lista(s.answers);lista(s.trust);lista(s.blocks);lista(s.wins);s.intel.forEach(lista)
 for(const t of s.days)lista([t.site,t.contact,t.damage,t.region,t.deadline,t.clue,t.storm,t.delta??0])
 for(const f of s.threads)lista([f.who,f.path??-1,f.answer??-1,f.helped])
 for(const c of s.cuts)lista([c.id,c.choice])
 for(const d of s.duels??[])lista([d.day,d.from,d.to,d.id])
 for(const f of s.flights??[])lista([f.chapter,f.id])
 for(const f of s.fronts??[])lista([f.chapter,f.day,f.region,f.id])
 for(const b of s.breaches??[])lista([b.chapter,b.day,b.region,b.who,b.id??0])
 for(const [d,h,k,...a] of s.events){n(d);n(Math.round(h*60));o+=k+':';lista(a)}
 if(g.livello>16)lista([s.neptune?.path??0,s.neptune?.duel??0,!!s.neptune?.found])
 lista(g.options(s))
 if(s.kbug){
  const b=s.kbug,w=s.roads.trouble,c=s.county,v=s.valley,r=b.watch,k=s.colony,esito=e=>[undefined,'player','crew','relief','lost','local'].indexOf(e||undefined)
  lista([b.crew,b.relief,b.closed,b.eta,b.deadline,b.priority,b.lost??0,b.met??-1,b.crisis,b.arrived,b.ended]);b.routes.forEach(lista)
  lista(b.sites);lista(b.stories);lista(b.district);b.sites.forEach((_,i)=>n(esito(b.done[i])))
  lista([w.x,w.y,w.radius,w.kind,w.delay,w.incident,!!w.cleared]);for(const l of s.roads.legs)lista([l.from,l.to,l.start,l.end])
  lista(c.runs);[c.help,c.lost,c.backups,c.history.length,v?.stock??0,v?.base??0,g.spesi(s)].forEach(n)
  lista(v?.used??[]);lista(v?.seen??[]);n(!!s.elmer);n(s.fuelClub?.left??0);lista(s.fuelClub?.days??[])
  if(r)lista([r.day,r.who,r.place,r.level,r.need,r.power,r.original,r.result,!!r.charge,!!r.wall])
  if(k){const m=k.wave;lista([m.day,m.from,m.p,m.minutes,m.level,m.agenda,m.bait,m.missed,!!m.cut,m.result]);n(k.home);n(k.bait);lista(k.held);for(const i of visibili)n(k.safe[i]??0)}
  lista(g.azioni(s));const p=g.percorso(s,visibili[s.log.length%36]);lista([p.direct,p.minutes,p.via]);for(let i=0;i<5;i++)n(g.dove(s,i))
  if(s.ties){
   for(const q of s.ties.pairs)lista([q.a,q.b,q.value,q.help,q.debtor??-1,q.talk??-1])
   for(const q of s.ties.notes)lista([q.day,q.who,q.to,['lost','cover','paid','talk','swap','player','owe'].indexOf(q.what),q.place])
   n(s.ties.paid);n(!!b.swapped);n(!!b.talked);n(!!b.paid);lista(g.gesti(s))
  }
  for(const f of s.cases??[]){
   const e=f.echo,z=f.end
   lista([f.kind,f.a,f.b,f.place,f.truth??-1,f.deadline,f.proof??0,z?.mode??0,z?.choice??0,!!z?.ok,z?.day??-1,z?.gain??0,z?.delta??0])
   if(e)lista([e.day,e.place,!!e.radar,!!e.ready,esito(e.outcome),[undefined,'proof','survey','trust'].indexOf(e.used),e.gain??0,e.shaft??-1,e.spent??-1,e.recovered??-1])
  }
  if(s.ties)lista(s.survey?.seen??Array(6).fill(false))
  for(const [i,r] of (s.town??[]).entries()){
   const t=r.leg
   for(const j of Object.keys(r.bonds)){n(j);n(r.bonds[j])}
   lista([r.mood,r.energy,r.progress,r.goal,r.rapport,t.from,t.to,t.start,t.end,['work','rest','shelter','confront','visit','avoid','watch','radio','stranded','search039','hide039','seek040'].indexOf(r.purpose),r.friend,r.rival,g.abita(s,i)])
   lista([r.chat,r.aid,r.letter,r.delivered,r.shared,r.conflict,r.kept,r.done].map(v=>v??-1).concat(r.gift??0,!!r.betrayed,r.diary.length))
   for(const m of r.diary.slice(-3))lista([m.day,cose.indexOf(m.what),m.who??-1,m.place])
   if(r.story){const p=r.story;lista([p.partner,p.kind,p.day,p.initial,p.warm,p.nerve,p.social,p.clue,[undefined,'pact','rift','miss'].indexOf(p.outcome)])}
   if(s.wire){
    lista([r.debt,r.jealous,g.opinione(s,i)])
    for(const v of r.news)lista([v.key,v.via,v.day,v.mode,!!v.checked,!!v.cover,!!v.twist,v.asked??-1,v.old??-1])
   }
  }
  if(g.livello>10)for(const [i,r] of s.town.entries()){
   lista([r.shaken??-1,!!r.story.photo,r.home?.day??-1,!!r.home?.guest]);lista(r.home?.items??[])
   if(r.file){const f=r.file,t=g.strada(r.story.clue,f.to);lista([f.to,f.start,f.end,[null,'home','star'].indexOf(f.photo),[null,'home','intercept','witness'].indexOf(f.letter),f.attempts,!!f.solved,f.item?.day??-1,f.closed??0,f.finished??-1,f.target??0,f.bonus??0,f.after??0,g.regge(s,i),t.min]);lista(t.via)}
  }
  if(s.invite)lista([s.invite.i,s.invite.place])
  if(s.visit){lista([s.visit.i,s.visit.place,s.visit.guest]);lista(s.visit.items)}
  const da=v=>!v?0:v.by<0?100:v.by+1
  for(const f of s.shadows??[])lista([f.day,f.link,f.a,f.b,f.target,f.scout,f.place,f.lie,f.kind,f.serial,f.talk,!!f.truce,f.refuge??0,da(f.log),f.log?.day??-1,da(f.copy),f.copy?.day??-1,f.closed?.k??0,f.closed?.day??-1,f.closed?.by??-1,f.restored??-1,g.termine(f)])
  for(const f of s.legacies??[])lista([f.heir,f.rival,f.home,['work','missing','safe','dead'].indexOf(f.stage),[undefined,'call','fire','friend','radio','doc'].indexOf(f.how),f.trip??-1,f.due??-1,f.report??-1,f.resolve??-1,f.feud??-1,(f.taken??0)-1,(f.comfort??0)-1,f.end??0,f.finished??-1,f.fee??0])
  if(g.livello>14){
   lista([g.cielo(s,9),g.cielo(s,15),g.cielo(s,21),!!s.visit?.listen])
   for(const r of s.town)lista([r.mind.stress,r.mind.nerve,r.mind.care,r.story.nerve,r.story.social,r.home?r.home.visits||1:0,r.home?r.home.last??r.home.day:-1])
  }
  if(g.livello>15){
   n(!!s.out042);n(s.tank??8)
   const notte=(q,giorno)=>{
    lista([giorno,q.time,q.at,q.extra,q.risk,!!q.called,!!q.stung,!!q.tip,g.stanco(q)])
    for(const p of q.pairs)lista([p.a,p.b,p.kind,p.from,p.to,p.depart,p.arrive,p.until,!!p.warned,!!p.followed,!!p.heard,!!p.exposed,[undefined,1814,1815].indexOf(p.choice)])
    for(const r of q.log)lista([r.id,r.time,r.j??-1,!!r.ants])
   }
   if(s.dark){notte(s.dark,s.day);for(const p of g.notturne(s))lista([p.id,p.cost,p.pair??-1,p.fuel??0])}
   for(const q of s.nights??[])notte(q,q.day)
  }
  for(const a of s.alarms??[])lista([a.room,a.day,a.level,[undefined,'save035','lost035','local035'].indexOf(a.result),a.helper??-1,a.closed??-1,!!a.warned,!!a.breaker])
  for(const f of s.wire??[])lista([f.day,f.who,fame.indexOf(f.kind),f.other??-1,f.place,f.verified??-1,f.broadcast??-1])
 }
 if(!s.phase)n(g.damage(s));if(g.admitted?.(s))n(g.chartBranch(s));if(s.phase===3){n(g.ending(s));n(g.secret(s))}
 return o
}
const [primo,quanti]=process.argv.slice(2).map(Number),tutto=process.argv.includes('--tutto')
const righe=[]
if(process.argv.includes('--discesa'))discese()
else if(process.argv.includes('--ospedale'))ospedale()
else if(process.argv.includes('--sfida'))sfide()
else if(process.argv.includes('--lame'))lame()
else if(process.argv.includes('--incendio'))incendi()
else if(process.argv.includes('--volo'))voli()
else if(process.argv.includes('--fronte'))fronti()
else if(process.argv.includes('--soccorso'))soccorsi()
else if(process.argv.includes('--riserva'))riserve()
else if(process.argv.includes('--paese'))paese()
else if(process.argv.includes('--voci'))voci()
else if(process.argv.includes('--visite'))visite()
else if(process.argv.includes('--notti'))notti()
else if(process.argv.includes('--nettuno'))nettuno()
else campagne()
fs.writeSync(1,righe.join('\n')+'\n')

function discese(){
 const caves=JSON.parse(leggi('../analysis/research/under.json')).maps,sciame=JSON.parse(leggi('../analysis/research/swarm.json'))
 // con e senza il getto dosato: deep-core.js guarda soltanto se il nome esiste
 const nuovo=dosato=>Function('caves','swarmData','meteredFuel',leggi('echo.js')+leggi('deep-core.js')+
  ';return {caves,start,step,ignite,interact,follow,near,goal,switchGoal,available}')(caves.map(m=>({...m})),sciame,dosato||undefined)
 const giochi=[nuovo(false),nuovo(true)]
 const avvisi=['begin','walk','stop','alert','clear','miss','empty','hurt','ready','escape','kit','saved','radio']
 for(let i=0;i<quanti;i++){
  const seme=i%2?primo+i:(primo+i*7919)%1000000
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const bonus=dado(4),aiuti=dado(4),taniche=dado(5),errore=dado(4)*12,dosato=dado(2),j=giochi[dosato]
  const s=j.start(seme,bonus,aiuti,taniche)
  const segna=()=>{
   const m=avvisi.indexOf(s.message);if(m<0)throw Error('avviso '+s.message)
   let o='';const n=v=>o+=Number(v)+','
   ;[s.floor,s.index,s.pos,s.dir,s.frames,s.moving,s.fire,s.cool,s.inv,s.hp,s.fuel*2,s.done,s.armed,s.clock,s.kills,m,s.side,s.signal,s.detour,s.flags,s.hit??-1,s.lastShort??0,s.trail.length,
    s.route.length,s.route[0]??-1,s.route.at(-1)??-1,j.goal(s),j.near(s)].forEach(n)
   o+=';';s.pickups.forEach(n)
   for(const a of s.ants)[a.pos,a.dir,a.awake,a.angle??-1].forEach(n)
   if(s.guard)[s.guard.pos,s.guard.stage,s.guard.frame??0].forEach(n)
   for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0
  }
  segna()
  let mano=-1,giri=0
  for(;giri<11000&&!s.done;giri++){
   const caso=dado(1000)
   if(caso<errore){
    const k=caso%6
    if(k===0)mano=dado(4)
    else if(k===1)j.ignite(s)
    else if(k===2){let c=dado(65536)*2;const open=j.caves[s.index].open;while(c<open.length&&!open[c])c++;if(c<open.length)j.follow(s,c)}
    else if(k===3)j.switchGoal(s)
    else if(k===4){if(dosato)s.short=!s.short}
    else j.interact(s)
    if(s.done)break
   }else if(caso<errore+60)mano=-1
   if(s.message==='alert'&&!s.cool&&dado(100)>=errore)j.ignite(s)
   if(mano<0){
    if(j.near(s)){j.interact(s);segna();continue}
    if(!s.route.length)j.follow(s)
   }
   j.step(s,mano);segna()
  }
  righe.push(`${seme} ${h.toString(16)} ${giri} ${s.done}/${s.flags}`)
 }
}
function ospedale(){
 const w=Function(leggi('ward-core.js')+';return {wardStart,wardPatrol,wardMoves,wardRisk,wardStep}')()
 const avvisi=['start','wait','walk','caught','badge','stairs','supply','exit']
 for(let i=0;i<quanti;i++){
  const seme=(primo+i*7919)%1000000,s=w.wardStart(seme,1)
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const segna=()=>{
   let o='';const n=v=>o+=Number(v)+','
   ;[s.level,s.pos,s.turn,s.passes,s.supply,s.badge,s.done,s.seen,avvisi.indexOf(s.notice),...w.wardPatrol(s)].forEach(n)
   for(const j of w.wardMoves(s)){n(j);n(w.wardRisk(s,j))}
   for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0
  }
  segna()
  const prudenza=dado(101)
  for(let giri=0;giri<400&&!s.done;giri++){
   let j=dado(15)-1
   if(dado(5)){
    const m=w.wardMoves(s);j=m[dado(m.length)]
    if(dado(100)<prudenza)for(const k of m){if(!w.wardRisk(s,j))break;j=k}
   }
   h=Math.imul(h^Number(w.wardStep(s,j)),16777619)>>>0;segna()
  }
  righe.push(`${seme} ${h.toString(16)} ${s.passes} ${s.done}`)
 }
}
function sfide(){
 const j=Function('iceData',leggi('ice-core.js')+';return {raceStart,raceStep}')(ghiaccio),m=v=>v<0?-Math.round(-v*1e6):Math.round(v*1e6)
 for(let i=0;i<quanti;i++){
  const seme=(primo+i*7919)%1000000
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const giro=i%6,mira=60+dado(260),pigro=1+dado(12),frena=dado(4)?9999:dado(260),s=j.raceStart(seme,giro)
  const segna=()=>{
   const o=[s.tick,s.limit,s.after,m(s.x)+0,m(s.speed)+0,s.stage,s.outcome].join(',')+','
   for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0
  }
  segna()
  let sterzo=0,passi=0
  for(;s.after<34;passi++){
   if(passi%pigro===0)sterzo=Math.sign(mira-s.x-2*s.speed)
   j.raceStep(s,sterzo,passi>=frena);segna()
  }
  righe.push(`${seme} ${h.toString(16)} ${passi} ${s.outcome}`)
 }
}
function lame(){
 const j=Function('rules',leggi('blade-core.js')+';return {bout,intent,exchange}')(JSON.parse(leggi('../analysis/research/blades.json')))
 for(let i=0;i<quanti;i++){
  const seme=(primo+i*7919)%1000000
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const s=j.bout(seme,i%2===0),segna=o=>{for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0}
  const stato=()=>[s.group,s.track,s.index,s.round,s.energy,...s.health,s.done,+s.opening,j.intent(s)].join(',')+','
  const consiglio=()=>{const v=j.intent(s);return v===4?1:v===5?2:v===1||v===3?s.energy?5:1:s.energy>=2?4:1}
  segna(stato())
  for(const accorto=dado(101);!s.done;){
   const m=dado(100)<accorto?consiglio():dado(9)-1,q=j.exchange(s,m)
   segna((q?[q.m,q.foe,q.lost,q.dealt,+q.avoided,+q.blocked,q.contact].join(',')+',':'no')+stato())
  }
  righe.push(`${seme} ${h.toString(16)} ${s.round} ${s.done}`)
 }
}
function incendi(){
 const {x,y,wait,cap}=JSON.parse(leggi('../analysis/research/embers.json')),{words}=JSON.parse(leggi('../analysis/research/terrain.json'))
 // la stessa modifica che build034.mjs fa al nucleo: il getto ricorda con che cosa è stato sparato
 const rules={x,y,wait,cap},stanze=Function(leggi('dispatch035.js').split('function schedule035')[0]+';return rooms035')()
 const nucleo=leggi('fire-core.js').replace('s.jets.push({i,x,y,age:0})','s.jets.push({i,x,y,age:0,tool:s.tool})')
 const j=Function('rules','words',nucleo+leggi('flashover.js')+';return {room034,tick034,current034,jet,links034}')(rules,words)
 const casa=j.links034.map(e=>[...e])
 // le regole dei comandi stanno nell'interfaccia (fire-ui.js con le aggiunte di build034.mjs): qui senza pagina
 function ordina(s,tipo,a,b){
  if(s.done)return false
  if(tipo===0)return true
  if(s.stun)return false
  if(tipo===1||tipo===2){
   if(tipo===1&&!(a>=0&&a<8)||s.tool&&!s.cans||tipo===1&&s.smog[a]>=7)return false
   if(!(tipo===1?j.jet(s,a):j.jet(s,-1,a,b)))return false
   if(s.tool)s.cans--
   return true
  }
  if(tipo===3)s.tool=1-s.tool
  else if(tipo===4){if(!s.power)return false;s.power=false}
  else if(tipo===5)s.vent=1-s.vent
  else return false
  return true
 }
 function consiglio(s){
  if(s.stun)return [0,0]
  if(s.power)return [4,0]
  if(!s.vent&&Math.max(...s.smog)>=6)return [5,0]
  const h=s.levels.map((v,i)=>v-s.jets.reduce((n,t)=>n+(t.i===i?t.tool?3:1:0),0))
  let k=-1
  h.forEach((v,i)=>{if(v>0&&s.smog[i]<7&&(k<0||v>h[k]))k=i})
  if(k<0||s.jets.length>=5)return [0,0]
  return s.tool!==Number(h[k]>=2&&s.cans>0)?[3,0]:[1,k]
 }
 for(let i=0;i<quanti;i++){
  const seme=(primo+i*7919)%1000000
  let v=(seme+1)>>>0,h=2166136261
  const dado=k=>{v=(Math.imul(v,1664525)+1013904223)>>>0;return (v>>>16)%k}
  const accorto=dado(101),p=(i>>3)%4
  // come fa build035.mjs: altre posizioni, altri vicini, e la corrente già staccata se si è isolata la rete
  Object.assign(rules,p?{x:stanze[p-1].x,y:stanze[p-1].y}:{x,y});j.links034.splice(0,8,...(p?stanze[p-1].edges.map(e=>Array.from(e,Number)):casa))
  const s=j.room034(seme,1+i%8)
  if((i>>5)%2)s.power=false
  const segna=o=>{for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0}
  const stato=()=>{
   const hot=j.current034(s)
   return [...s.levels,...s.ages,...s.wet,...s.foam,...s.smog,...s.jets.flatMap(t=>[t.i,t.x,t.y,t.age,t.tool])].join(',')+',;'+
    [s.shots,s.clock,s.step,s.heat,s.done===110?1:s.done?-1:0,s.wire,s.wind,s.cans,s.shock,s.stun,+s.power,s.vent,s.tool,s.spread,s.cleared,s.used,s.peak,...Array.from({length:8},(_,k)=>+hot.has(k))].join(',')+','
  }
  segna(stato())
  while(!s.done&&s.clock<3000){
   let tipo=dado(7),a=0,b=0
   if(tipo===1)a=dado(10)-1
   if(tipo===2){const z=dado(8);a=rules.x[z]+dado(19)-9;b=rules.y[z]+64+dado(19)-9}
   if(dado(100)<accorto){[tipo,a]=consiglio(s);b=0}
   segna(ordina(s,tipo,a,b)?'s':'n')
   for(let k=dado(8);k--;){j.tick034(s);segna(stato())}
  }
  righe.push(`${seme} ${h.toString(16)} ${s.clock} ${s.done===110?1:s.done?-1:0}`)
 }
}
function voli(){
 const {world}=JSON.parse(leggi('../analysis/research/districts.json')),{words}=JSON.parse(leggi('../analysis/research/terrain.json'))
 const j=Function('words','world',leggi('flight-core.js')+';return {sortie,fly,base,dirs,next,routes,cost}')(words,world)
 for(let i=0;i<quanti;i++){
  const seme=(primo+i*7919)%1000000
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const accorto=40+dado(61),s=j.sortie(seme,i%3,i%7===0)
  const segna=o=>{for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0}
  const stato=()=>[s.p,s.target,s.fuel,s.capacity,s.done===90?1:s.done?-1:0,+s.scan,s.trail.length].join(',')+','+
   j.dirs.map(d=>{const q=j.next(s.p,d);return +(!s.done&&q>=0&&(s.free||j.cost(s,q)<=s.fuel))}).join('')
  const consiglio=()=>{
   const meta=s.scan?j.base:s.target
   if(meta===s.p)return -1
   const d=j.routes(s,meta);let k=-1,meglio=65535
   j.dirs.forEach((v,n)=>{const q=j.next(s.p,v);if(q>=0&&d[q]<meglio){meglio=d[q];k=n}})
   return k
  }
  for(const v of s.land)h=Math.imul(h^v,16777619)>>>0
  segna(stato())
  let giri=0,mosse=0
  for(;giri<120&&!s.done;giri++){
   const v=dado(100)<accorto?consiglio():dado(5),si=v>=0&&v<4&&j.fly(s,j.dirs[v])
   if(si)mosse++
   segna(si?'s':'n');segna(stato())
  }
  righe.push(`${seme} ${h.toString(16)} ${mosse} ${s.done===90?1:s.done?-1:0}`)
 }
}
function fronti(){
 const j=Function(leggi('front-core.js')+';return {invasion,orders,command}')()
 for(let i=0;i<quanti;i++){
  const seme=(primo+i*7919)%1000000
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const s=j.invasion(seme,i%3,Math.floor(i/6)%2===1),accorto=dado(2)
  s.jets+=Math.floor(i/3)%2
  const segna=o=>{for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0}
  const stato=()=>[s.sector,s.round,s.jets,s.done??0,...s.hp].join(',')+','+s.lines.map(v=>v.map(d=>d+',').join('')+';').join('')+[0,1,2,3,4,5].map(k=>+j.orders(s).includes(k)).join('')
  for(const o of s.waves)for(const k of o)h=Math.imul(h^k,16777619)>>>0
  segna(stato())
  while(!s.done){
   let o=dado(8)-1
   if(accorto)for(let k=0;k<6;k++)if(j.orders(s).includes(k)&&s.lines[k%3][0]===1){o=k;break}
   segna(j.command(s,o)?'s':'n');segna(stato())
  }
  righe.push(`${seme} ${h.toString(16)} ${s.log.length} ${s.done}`)
 }
}
function soccorsi(){
 const {sizes}=JSON.parse(leggi('../analysis/research/chase.json')),j=Function('sizes',leggi('chase-core.js')+';return {escapeRun,moveHero}')(sizes)
 for(let i=0;i<quanti;i++){
  const seme=(primo+i*7919)%1000000
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const s=j.escapeRun(seme,i%3),accorto=dado(101)
  const segna=o=>{for(let k=0;k<o.length;k++)h=Math.imul(h^o.charCodeAt(k),16777619)>>>0}
  const stato=()=>[s.sector,s.home.y,s.friend.y,s.hero.x,s.hero.y,s.turn,s.flares,s.life,s.done,s.safe??0,s.lure?.left??0,+s.carrying,...(s.lure?[s.lure.x,s.lure.y]:[]),...s.ants.flatMap(a=>[a.x,a.y,a.tx,a.ty,a.frame,+a.lock])].join(',')+','
  segna(stato())
  let mosse=0
  while(!s.done){
   let o=dado(6)-1
   if(dado(100)<accorto){
    const t=s.carrying?s.home:s.friend,a=t.x-s.hero.x,b=t.y-s.hero.y
    o=!s.lure&&s.flares&&!dado(8)?4:a&&(!b||dado(2))?a>0?1:3:b>0?2:0
   }
   const si=j.moveHero(s,o)
   if(si)mosse++
   segna(si?'s':'n');segna(stato())
  }
  righe.push(`${seme} ${h.toString(16)} ${mosse} ${s.done}`)
 }
}
function riserve(){
 for(let i=0;i<quanti;i++){
  g=giochi[i%2?10:9]
  const seme=(primo+i*7919)%1000000,s=g.startGame(seme)
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const segna=()=>{const t=impronta(s);for(let k=0;k<t.length;k++)h=Math.imul(h^t.charCodeAt(k),16777619)>>>0}
  segna()
  while(s.phase!==3){
   const o=g.options(s),v=g.azioni(s),filo=o.includes(31)||o.includes(33);let id=-1
   if(filo&&dado(2))id=548
   else if(o.includes(40)&&dado(2))id=549
   else if(v.includes(565))id=565
   else if(v.includes(570))id=570
   else if(v.length){
    for(let k=571;k<574;k++)if(v.includes(k)&&dado(2))id=k
    const d=s.day,meta=d===8&&!s.elmer?18:[9,10,11,13].includes(d)&&s.elmer&&!s.fuelClub?.days.includes(d+1)?31:s.fuelClub?.left&&dado(2)?[6,37,13][dado(3)]:0
    if(id<0&&meta&&s.place!==meta&&v.includes(500+meta))id=500+meta
    if(id<0&&meta===31&&s.place===31&&v.includes(547))id=547
   }
   if(id<0)id=o.includes(7)?7:o[dado(o.length)]
   if(!g.decide(s,id))throw Error('mossa '+id)
   segna()
  }
  righe.push(`${seme} ${h.toString(16)} ${s.log.length} ${s.fuelClub?.days.length??0}/${s.fuelClub?.left??0}`)
 }
}
// Si sceglie una persona al giorno e si va a trovarla: ascolto, aiuto, segreto, biglietti, tradimenti; poi nastri e chiamate
function paese(){
 for(let i=0;i<quanti;i++){
  g=giochi[14]
  const seme=(primo+i*7919)%1000000,s=g.startGame(seme)
  let x=(seme+1)>>>0,h=2166136261,fatti=0
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const segna=()=>{const t=impronta(s);for(let k=0;k<t.length;k++)h=Math.imul(h^t.charCodeAt(k),16777619)>>>0}
  segna()
  let chi=(seme+i)%38
  while(s.phase!==3){
   const o=g.options(s),v=g.azioni(s),tutti=g.gesti(s),fretta=dado(6)===0,q=tutti.filter(k=>fretta||![661,662,670,671].includes(k)),filo=o.includes(31)||o.includes(33),persone=q.filter(k=>k>=800);let id=-1
   if(filo&&dado(2))id=548
   else if(o.includes(40)&&dado(2))id=549
   else if(persone.length&&dado(8)){id=persone[dado(persone.length)];fatti++}
   else if(q.length&&dado(3))id=q[dado(q.length)]
   else if(v.length&&dado(6)){
    const a=s.town.findIndex(r=>r.shared!=null&&r.kept==null&&!r.betrayed),b=s.town.findIndex(r=>r.letter!=null&&!r.betrayed&&r.delivered==null&&s.day<=r.letter+2)
    if(dado(4)===0)chi=dado(38)
    const f=s.cases.at(-1),e=s.cases.findIndex(c=>c.echo?.outcome==='lost'&&!c.echo.ready)
    let meta=0
    if(e>=0&&dado(2))meta=s.cases[e].echo.place
    else if(!f.end&&!f.proof&&dado(2))meta=f.place
    else{const p=a>=0&&dado(2)?gente[a].rival:b>=0&&dado(3)?gente[b].rival:chi;meta=g.abita(s,p)}
    if(meta&&meta!==s.place&&v.includes(500+meta))id=500+meta
    else if(v.includes(558)&&dado(2))id=558
   }
   if(id<0)id=o.includes(7)?7:o[dado(o.length)]
   if(!g.decide(s,id))throw Error('mossa '+id)
   segna()
  }
  const c=k=>s.town.filter(k).length
  righe.push(`${seme} ${h.toString(16)} ${s.log.length} ${fatti} ${c(r=>r.kept!=null)}/${c(r=>r.betrayed)}/${c(r=>r.delivered!=null)}/${c(r=>r.done!=null)} ${s.cases.filter(f=>f.end.ok).length}`)
 }
}
// Il giro del cronista: incendi, luoghi delle piste, fonti di una notizia, riscontri, radio
function voci(){
 for(let i=0;i<quanti;i++){
  g=giochi[17]
  const seme=(primo+i*7919)%1000000,s=g.startGame(seme)
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const segna=()=>{const t=impronta(s);for(let k=0;k<t.length;k++)h=Math.imul(h^t.charCodeAt(k),16777619)>>>0}
  segna()
  const SALA=[28,33,26]
  while(s.phase!==3){
   const o=g.options(s),v=g.azioni(s),q=g.gesti(s),filo=o.includes(31)||o.includes(33);let id=-1
   const roghi=q.filter(k=>k>=1100&&k<=1103),dette=q.filter(k=>k>=1500),aiuti=q.filter(k=>k>=800&&k<1100)
   if(filo&&dado(3))id=548
   else if(o.includes(40)&&dado(3))id=549
   else if(roghi.length&&dado(2))id=roghi[dado(roghi.length)]
   else if(dette.length&&dado(4)){const forti=dette.filter(k=>k<2000||(k-2000)%100>=40);id=forti.length&&dado(4)?forti[dado(forti.length)]:dette[dado(dette.length)]}
   else if(aiuti.length&&dado(3))id=aiuti[dado(aiuti.length)]
   else if(v.length&&dado(7)){
    const a=s.alarms.find(q=>q.day===s.day&&!q.result),k=s.wire.findLastIndex(f=>f.broadcast==null&&s.day-f.day<4),f=s.wire[k]
    let meta=0
    if(a&&dado(3))meta=SALA[a.room]
    else if(f&&dado(5)){
     if(f.verified!=null)meta=dado(2)?28:g.abita(s,Math.max(0,s.town.findIndex(r=>r.news.some(v=>v.key===k&&v.mode&&!v.checked))))
     else meta=dado(2)?f.place:g.abita(s,s.town.findLastIndex(r=>r.news.some(v=>v.key===k)))
    }else{const r=s.town[dado(38)];meta=dado(2)?r.story.clue:g.abita(s,dado(38))}
    if(meta&&meta!==s.place&&v.includes(500+meta))id=500+meta
    else if(v.includes(558)&&dado(2))id=558
   }
   if(id<0)id=o.includes(7)?7:o[dado(o.length)]
   if(!g.decide(s,id))throw Error('mossa '+id)
   segna()
  }
  const c=k=>s.town.filter(k).length,e=k=>s.alarms.filter(a=>a.result===k).length,m=k=>s.town.reduce((n,r)=>n+r.diary.filter(d=>d.what===k).length,0)
  righe.push(`${seme} ${h.toString(16)} ${s.log.length} ${c(r=>r.story.outcome==='pact')}/${c(r=>r.story.outcome==='rift')}/${c(r=>r.story.outcome==='miss')} ${e('save035')}/${e('lost035')}/${e('local035')} ${s.wire.length} ${s.wire.filter(f=>f.verified!=null).length} ${s.wire.filter(f=>f.broadcast!=null).length} ${m('asked036')} ${m('clear036')} ${m('rethink036')} ${m('debt036')} ${m('envy036')} ${m('relay')}`)
 }
}
// Sere in casa d'altri, poi le carte: la foto e la lettera alla Star, l'oggetto sul posto, l'alibi, la consegna; e le tre inchieste sulle scorte
function visite(){
 for(let i=0;i<quanti;i++){
  g=giochi[20]
  const seme=(primo+i*7919)%1000000,s=g.startGame(seme)
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const segna=()=>{const t=impronta(s);for(let k=0;k<t.length;k++)h=Math.imul(h^t.charCodeAt(k),16777619)>>>0}
  segna()
  const usi={}
  let chi=dado(38)
  while(s.phase!==3){
   const o=g.options(s),v=g.azioni(s),q=g.gesti(s),filo=o.includes(31)||o.includes(33);let id=-1
   const carte=q.filter(k=>k>=100000),inviti=q.filter(k=>k>=1600&&k<1638),aiuti=q.filter(k=>k>=800&&k<1100)
   if(s.visit)id=q.length&&dado(8)?q[dado(q.length)]:1703
   else if(filo&&dado(4))id=548
   else if(o.includes(40)&&dado(4))id=549
   else if(inviti.length&&dado(4))id=inviti[dado(inviti.length)]
   else if(carte.length&&dado(6))id=carte[dado(carte.length)]
   else if(aiuti.length&&dado(3))id=aiuti[dado(aiuti.length)]
   else if(q.length&&dado(8)===0)id=q[dado(q.length)]
   else if(v.length&&dado(9)){
    const f=s.shadows.find(f=>!f.closed),j=s.town.findIndex(r=>r.file&&!r.file.closed)
    if(dado(4)===0)chi=dado(38)
    let meta=0
    if(f&&dado(2))meta=!f.log?f.place:!f.copy?33:dado(2)?33:g.abita(s,dado(2)?f.a:f.target)
    else if(j>=0&&dado(5)){const r=s.town[j],c=r.file;meta=!c.photo?33:!c.letter?(dado(2)?33:g.abita(s,r.story.partner)):!c.item?r.story.clue:[26,g.abita(s,j),g.abita(s,r.story.partner)][dado(3)]}
    else if(!s.invite&&dado(3)){const k=s.town.findIndex(r=>r.rapport>0&&!r.home&&!r.betrayed);meta=g.abita(s,k<0?chi:k)}
    else meta=g.abita(s,chi)
    if(meta&&meta!==s.place&&v.includes(500+meta))id=500+meta
    else if(v.includes(558)&&dado(2))id=558
   }
   if(id<0)id=o.includes(7)?7:o[dado(o.length)]
   if(id>=100000){const k=(id<110000?0:20)+id%10;usi[k]=(usi[k]??0)+1}
   if(!g.decide(s,id))throw Error('mossa '+id)
   segna()
  }
  const m=k=>s.town.reduce((n,r)=>n+r.diary.filter(d=>d.what===k).length,0)
  righe.push(`${seme} ${h.toString(16)} ${s.log.length} ${m('visit037')}/${m('rain037')}/${m('guest037')}/${m('call037')}/${m('date037')}/${m('cold037')} ${[0,1,2,3,4,5,6,7,8,20,21,22,23,24].map(k=>usi[k]??0).join('/')} ${s.shadows.map(f=>`${f.closed?.k??0}${f.closed&&f.closed.by>=0?'a':''}`).join('')}`)
 }
}
// Chi resta e chi esce: ricerche dopo gli incendi, ricordi, colloqui, seconde visite e notti fra le finestre
function notti(){
 for(let i=0;i<quanti;i++){
  g=giochi[23]
  const seme=(primo+i*7919)%1000000,s=g.startGame(seme)
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const segna=()=>{const t=impronta(s);for(let k=0;k<t.length;k++)h=Math.imul(h^t.charCodeAt(k),16777619)>>>0}
  segna()
  const usi=Array(6).fill(0),passi=Array(9).fill(0)
  let chi=dado(38)
  while(s.phase!==3){
   const o=g.options(s),v=g.azioni(s),q=g.gesti(s),filo=o.includes(31)||o.includes(33);let id=-1
   const lasciti=q.filter(k=>k>=120000&&(!(seme%2)||k%10>1)),inviti=q.filter(k=>k>=1600&&k<1638),aiuti=q.filter(k=>k>=800&&k<1100)
   if(s.dark){
    const forti=o.filter(k=>k>=1811&&k!==1816),altre=o.filter(k=>k!==1801)
    id=forti.length&&dado(5)?forti[dado(forti.length)]:altre.length&&dado(9)?altre[dado(altre.length)]:1801
   }
   else if(s.visit){const w=q.filter(k=>k<1800);id=!s.out042&&dado(2)?1800:w.length&&dado(8)?w[dado(w.length)]:1703}
   else if(filo&&dado(4))id=548
   else if(o.includes(40)&&dado(4))id=549
   else if(lasciti.length&&dado(3))id=lasciti[dado(lasciti.length)]
   else if(inviti.length&&dado(3))id=inviti[dado(inviti.length)]
   else if(q.includes(1800)&&!s.out042&&dado(3))id=1800
   else if(aiuti.length&&dado(3))id=aiuti[dado(aiuti.length)]
   else if(v.length&&dado(9)){
    const f=s.legacies.find(f=>f.stage!=='work'&&!f.end)
    if(dado(4)===0)chi=dado(38)
    let meta=0
    if(f&&dado(4))meta=f.stage==='missing'||f.taken==null?f.home:dado(2)?33:g.abita(s,f.heir)
    else if(!s.invite&&dado(2)){const k=s.town.findIndex(r=>r.home&&r.rapport>0&&!r.betrayed&&r.home.day<s.day);meta=g.abita(s,k<0?chi:k)}
    else meta=g.abita(s,chi)
    if(meta&&meta!==s.place&&v.includes(500+meta))id=500+meta
    else if(v.includes(541)&&dado(2))id=541
    else if(v.includes(558)&&dado(2))id=558
   }
   if(id<0)id=o.includes(7)?7:o[dado(o.length)]
   if(id>=120000)usi[id%10]++
   if(id>1800&&id<1840)passi[id<1806?0:id<1810?1:id<1814?id-1808:id===1816?6:id<1820?7:8]++
   if(!g.decide(s,id))throw Error('mossa '+id)
   segna()
  }
  const m=k=>s.town.reduce((n,r)=>n+r.diary.filter(d=>d.what===k).length,0)
  righe.push(`${seme} ${h.toString(16)} ${s.log.length} ${s.legacies.map(f=>['work','missing','safe','dead'].indexOf(f.stage)).join('')} ${usi.join('/')} ${s.nights?.length??0} ${passi.join('/')} ${m('delay041')}/${m('rest041')}/${m('listen041')}/${m('caught042')}/${m('story042')}/${m('grudge040')}/${m('resolve040')}`)
 }
}
function nettuno(){
 for(let i=0;i<quanti;i++){
  g=giochi[24]
  const seme=(primo+i*7919)%1000000,s=g.startGame(seme)
  let x=(seme+1)>>>0,h=2166136261
  const dado=k=>{x=(Math.imul(x,1664525)+1013904223)>>>0;return (x>>>16)%k}
  const segna=()=>{const t=impronta(s);for(let k=0;k<t.length;k++)h=Math.imul(h^t.charCodeAt(k),16777619)>>>0}
  segna()
  while(s.phase!==3){
   if(dado(6)===0){
    const id=dado(2)?405+dado(16):658+dado(12)
    h=Math.imul(h^Number(g.decide(s,id)),16777619)>>>0;segna();if(s.phase===3)break
   }
   const o=g.options(s),mosse=o.filter(k=>k>=410&&k<=415),q=s.visit||s.dark?[]:g.azioni(s).concat(g.gesti(s));let id
   if(mosse.length&&dado(4))id=mosse[dado(mosse.length)]
   else if(q.includes(664)&&dado(3))id=664
   else if(q.length&&dado(5))id=q[dado(q.length)]
   else id=o[dado(o.length)]
   if(!g.decide(s,id))throw Error('mossa '+id)
   segna()
  }
  righe.push(`${seme} ${h.toString(16)} ${s.log.length} ${s.neptune?.path??0}/${s.neptune?.duel??0}/${Number(!!s.neptune?.found)}/${s.log.filter(k=>k===664).length}`)
 }
}
function campagne(){
for(let i=0;i<quanti;i++){
 g=giochi[i%24]
 const seme=(primo+i*7919)%1000000,s=g.startGame(seme)
 let x=(seme+1)>>>0,h=2166136261
 const dado=()=>x=(Math.imul(x,1664525)+1013904223)>>>0
 const segna=()=>{const t=impronta(s);if(tutto)righe.push(t);for(let k=0;k<t.length;k++)h=Math.imul(h^t.charCodeAt(k),16777619)>>>0}
 segna()
 while(s.phase!==3){
  // ogni tanto una scelta a caso, spesso impossibile: deve essere rifiutata allo stesso modo
  if((dado()>>>16)%4===0){const id=i%24>20&&(dado()>>>16)%4===0?((dado()>>>16)%2?120000+(dado()>>>16)%40:1700+(dado()>>>16)%150):i%24>7&&(dado()>>>16)%2?i%24>18&&(dado()>>>16)%2?((dado()>>>16)%2?100000+(dado()>>>16)%400:110000+(dado()>>>16)%40):500+(dado()>>>16)%(i%24>15?3200:i%24>10?700:145):(dado()>>>16)%115;h=Math.imul(h^Number(g.decide(s,id)),16777619)>>>0;segna();if(s.phase===3)break}
  const v=g.azioni?.(s)?.concat(g.gesti?.(s)??[])
  if(v?.length&&(dado()>>>16)%8){
   const opere=v.filter(k=>k>=540&&k!==547),da=opere.length&&(dado()>>>16)%2?opere:v
   if(!g.decide(s,da[(dado()>>>16)%da.length]))throw Error('azione')
   segna();continue
  }
  const o=g.options(s);let id=o[(dado()>>>16)%o.length]
  if(s.phase===2&&(dado()>>>16)%2)id=23+(dado()>>>16)%5
  if(!g.decide(s,id))throw Error('scelta')
  segna()
 }
 righe.push(seme+' '+h.toString(16)+' '+s.log.length+' '+g.ending(s)+Number(g.secret(s)))
}
}
