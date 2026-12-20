// Inputs are an append-only sequence of player decisions. Both languages replay it.
const serial=typeof enhancedEdition!=="undefined"&&enhancedEdition
function shootingScript(seed){
 let x=seed+17
 function roll(n){x=(Math.imul(x,1664525)+1013904223)>>>0;return Math.floor(x*n/4294967296)}
 function mix(a){for(let i=a.length-1;i>0;i--){const j=roll(i+1);[a[i],a[j]]=[a[j],a[i]]}return a}
 for(let i=0;i<6;i++)roll(3)
 const answers=[],days=[]
 for(let a=0;a<3;a++){
  const order=mix([0,1,2,3,4]);answers.push(order.pop())
  const castOrder=mix([0,1,2,3,4]), hazards=mix([1,1,1,2,2])
  for(let i=0;i<5;i++){
   const d=days.length,sites=Object.keys(schedule[d]).map(Number)
   const site=sites[roll(sites.length)],contact=castOrder[i]
   days.push({site,contact,damage:hazards[i],region:roll(3),deadline:roll(3)===0?15:21,clue:order[i%4],storm:roll(2)})
  }
 }
 return {seed,answers,days}
}
function startGame(seed){
 const s={...shootingScript(seed),day:0,hour:9,phase:0,log:[],events:[],mask:0,trust:[0,0,0,0,0],blocks:[4,4,4],intel:[[],[],[]],wins:[],guards:0,ammo:2,place:28}
 if(serial)plan(s)
 if(typeof tiesStart==="function")tiesStart(s)
 if(typeof kbugDay==='function')kbugDay(s)
 if(typeof interruption==='function')s.cuts=[]
 return s
}
function chapter(s){return Math.floor(s.day/5)}
function shift(s){return s.days[s.day]}
function options(s){
 if(s.phase===3)return []
 if(typeof admitted==='function'&&admitted(s))return [50,51,52]
 if(s.cuts&&interruption(s))return [40,41]
 if(serial){
  const q=active(s)
  if(q)return q.path===null?[30,31]:(q.helped||s.ammo?[32,33]:[33])
 }
 if(s.phase===2)return [20,21,22]
 if(s.phase===1)return [10,11,12,13,14].filter(id=>!s.intel[chapter(s)].includes(id-10))
 const d=shift(s),a=chapter(s),set=[]
 if(!(s.mask&1)&&schedule[s.day][d.site][s.hour]>=0&&!s.intel[a].includes(d.clue))set.push(0)
 if(!(s.mask&34))set.push(1,8)
 if(!(s.mask&4)&&s.hour<d.deadline)set.push(2)
 if(!(s.mask&8)&&s.ammo<4)set.push(3)
 if(!(s.mask&16)&&s.blocks.some(n=>n<4))set.push(4)
 if(s.ammo>0&&!(s.mask&32)&&!(s.mask&2))set.push(5)
 if(!(s.mask&64)&&s.trust[d.contact]>=1&&!s.intel[a].includes(d.clue))set.push(6)
 set.push(7)
 if(typeof canTakeTape==='function'&&canTakeTape(s))set.push(145)
 if(typeof canSalvage==='function'&&canSalvage(s))set.push(406,407)
 if(typeof railChoices==='function')set.push(...railChoices(s))
 if(typeof mineChoices==='function')set.push(...mineChoices(s))
 if(typeof neptuneChoices==='function')set.push(...neptuneChoices(s))
 if(typeof canPatrol==='function'&&canPatrol(s))set.push(...patrolOrders(s))
 if(typeof cityOrders==='function')set.push(...cityOrders(s))
 if(typeof canVisitWells==='function'&&canVisitWells(s))set.push(...labChoices(s))
 if(typeof canMeetGeez==='function'&&canMeetGeez(s))set.push(120,121)
 if(typeof canFightFire==='function'&&canFightFire(s)){set.push(110,111);if(hasPrologue)set.push(112,113)}
 if(typeof canEscape==='function'&&canEscape(s))set.push(100,101)
 if(typeof canFly==='function'&&canFly(s))set.push(90,91)
 if(typeof canDeploy==='function'&&canDeploy(s))set.push(80,81,82)
 if(typeof canDuel==='function'&&canDuel(s))set.push(70,71,72)
 if(typeof iceTrip==='function'&&iceTrip(s))set.push(60,61,62)
 return set
}
function event(s,key,...args){s.events.push([s.day,s.hour+(s.valley?valleyTime(s):0),key,...args])}
function advance(s){
 if(s.day===14){s.phase=2;s.place=serial?16:11;return}
 s.day++;s.hour=9;s.mask=0;s.phase=0;s.place=schedule[s.day][shift(s).site][9]<0?(serial?24:28):shift(s).site
 if(typeof wellsCall==='function')wellsCall(s)
 if(typeof fileReports==='function')fileReports(s)
 if(typeof checkGeneralAlert==='function')checkGeneralAlert(s)
 if(typeof mineReport==='function')mineReport(s)
 if(s.valley?.base)s.place=s.valley.base
 if(typeof kbugDay==='function')kbugDay(s)
}
function damage(s){
 if(s.mask&32)return 0
 const failed=s.fronts?.some(f=>f.day===s.day&&f.id===82)
 const guarded=(s.mask&2)&&!failed
 return Math.max(0,shift(s).damage-(s.kbug?.watch?.result===1?1:0)-(guarded?1:0)-(s.day===8&&s.mine?.guard?1:0))
}
function decide(s,id){
 const logged=id
 if(s.town&&Number.isInteger(id)&&id>=1000&&id<1050)return townLetter(s,id-1000)
 if(s.town&&Number.isInteger(id)&&id>=800&&id<1000)return townDecide(s,id)
 if(typeof echoMove==="function"&&Number.isInteger(id)&&id>=670&&id<=682)return echoMove(s,id)
 if(s.cases&&Number.isInteger(id)&&id>=660&&id<=664)return caseMove(s,id)
 if(s.ties&&Number.isInteger(id)&&id>=650&&id<=655)return tieMove(s,id)
 if(s.colony&&(id===578||id===579))return colonyMove(s,id)
 if(typeof watchMove==="function"&&[575,576,577].includes(id))return watchMove(s,id)
 if(typeof surveyMove==='function'&&Number.isInteger(id)){
  if(id>=580&&id<=595)return surveyMove(s,id)
  if(id>=700&&id<740&&s.phase===2){
   s.finalRoute=Math.floor((id-700)/5)
   id=23+(id-700)%5
  }
 }
 if(typeof fuelMove==='function'&&Number.isInteger(id)&&id>=570&&id<=573)return fuelMove(s,id)
 if(s.roads&&Number.isInteger(id)&&(id===558||id>=560&&id<=566||id>=601&&id<=639))return roadMove(s,id)
 if(typeof valleyMove==='function'&&Number.isInteger(id)&&id>=500&&id<=559)return valleyMove(s,id)
 const special=typeof liveRadio!=='undefined'&&[25,26,27].includes(id)
 const descent=(id===23||id===24||special)&&s.phase===2&&typeof expeditionPage!=='undefined'
 if(!descent&&!options(s).includes(id))return false
 s.log.push(logged)
 if(id>=430&&id<=435){railResult(s,id);return true}
 if(id>=420&&id<=422){mineResult(s,id);return true}
 if(id>=410&&id<=415){neptuneResult(s,id);return true}
 if(id===406||id===407){salvageResult(s,id);return true}
 if(id===145){s.wreckTape=true;s.place=32;event(s,'wreckTape');return true}
 if(id>150&&id<=405){patrolResult(s,id);return true}
 if(id>=140&&id<=144){cityResult(s,id);return true}
 if(id>=130&&id<=132){fileCast(s,id);return true}
 if(id===120||id===121){geezResult(s,id);return true}
 if(id>=110&&id<=113){fireResult(s,id);return true}
 if(id===100||id===101){escapeResult(s,id);return true}
 if(id===90||id===91){
  ;(s.flights??=[]).push({chapter:chapter(s),id})
  event(s,'flight',id)
  return true
 }
 if(id>=70&&id<80){duelResult(s,id);return true}
 if(id>=60&&id<70){roadResult(s,id);return true}
 if(id>=50&&id<60){wardResult(s,id);return true}
 if(id===40||id===41){cut(s,id-40);return true}
 if(serial&&id>=30&&id<40){meeting(s,active(s),id);return true}
 const d=shift(s),a=chapter(s),who=d.contact
 if(s.phase===1){
  const won=s.answers[a]===id-10
  s.wins.push(won);event(s,'verdict',a,id-10,won)
  if(!won)s.blocks[d.region]=Math.max(0,s.blocks[d.region]-2)
  else s.ammo=Math.min(4,s.ammo+1)
  advance(s);return true
 }
 if(s.phase===2){
  // The expedition chooses its escape route after seeing the results.
  if(descent)s.expedition=id===24?-1:1
  if(special)s.rescues=id-24
  s.finish=descent?0:id-20;s.phase=3
  s.place=(serial?[16,21,38]:[11,14,32])[s.finish]
  event(s,'finish',ending(s));return true
 }
 if(id<80)s.mask|=1<<id
 if(id>=80)frontResult(s,id)
 else if(id===0||id===6){
  s.intel[a].push(d.clue);s.place=id===6?(serial?28:21):d.site
  event(s,'clue',a,d.clue,id===6?who:-1,d.site)
  if(id===6)s.trust[who]--
 }else if(id===1||id===8){
  if(id===8){s.mask|=34;event(s,"shot")}
  s.place=(serial?[6,37,13]:[6,31,8])[d.region];event(s,'guard',d.region)
 }else if(id===2){
  s.place=(serial?[28,21,32,24,26]:[21,14,25,22,20])[who];s.trust[who]++
  if(serial&&s.day%5===0)s.threads[a].helped=true
  event(s,'aid',who,s.trust[who])
 }else if(id===3){
  s.ammo++;s.place=serial?22:15;event(s,'ammo',s.ammo)
 }else if(id===4){
  const j=s.blocks.indexOf(Math.min(...s.blocks));s.blocks[j]++;s.place=(serial?[6,37,13]:[6,31,8])[j];event(s,'repair',j)
 }else if(id===5){
  s.ammo--;s.place=serial?22:15;event(s,'battery',d.region)
 }else{event(s,'wait');s.place=serial?24:28}
 // A radio favour and a minefield consume resources but no daylight.
 if(id===5||id===6)return true
 if(s.hour===9){s.hour=15;return true}
 if(s.kbug)kbugTick(s,20)
 s.hour=21
 if(s.town)townNight(s)
 if(s.survey?.pending)surveyNight(s)
 if(s.cases)caseNight(s)
 if(!(s.mask&4)&&s.trust[who]>0){s.trust[who]--;event(s,'silence',who)}
 const hit=damage(s)
 s.blocks[d.region]=Math.max(0,s.blocks[d.region]-hit)
 const secondary=typeof incursion==='function'&&incursion(s)
 if(!hit&&(!secondary||secondary.id===100))s.guards++
 event(s,'night',d.region,hit)
 if(typeof spread==='function')spread(s,hit)
 if(s.day%5===4){s.phase=1;s.place=(serial?[1,28,16]:[1,21,11])[a]}
 else advance(s)
 return true
}
function ending(s){
 const intact=s.blocks.filter(v=>v>0).length,allies=s.trust.filter(v=>v>0).length,solved=s.wins.filter(Boolean).length
 if(s.expedition===-1)return 2
 if(s.expedition===1&&solved<3)return 1
 if(s.finish===0)return solved===3?(intact===3&&allies>=3?0:1):2
 if(s.finish===1)return allies>=2?3:4
 return intact>=2&&s.ammo>=2?5:6
}
function recover(obj){
 if(obj?.version!==(serial?2:1)||!Number.isInteger(obj.seed)||obj.seed<0||obj.seed>999999||!Array.isArray(obj.log)||obj.log.length>(typeof roadDay==='function'?2083:typeof kbugDay==='function'?283:typeof valleyMove==='function'?268:typeof railChoices==='function'?118:typeof mineChoices==='function'?113:typeof neptuneChoices==='function'?112:typeof canSalvage==='function'?109:typeof canPatrol==='function'?108:typeof cityOrders==='function'?100:typeof canVisitWells==='function'?98:typeof canMeetGeez==='function'?97:typeof canFightFire==='function'?96:typeof canEscape==='function'?94:typeof canFly==='function'?91:typeof canDuel==='function'?88:typeof iceTrip==='function'?86:typeof admitted==='function'?74:typeof interruption==='function'?73:70))throw Error('reel')
 const s=startGame(obj.seed)
 for(let id of obj.log)if(!decide(s,id))throw Error('move')
 return s
}
