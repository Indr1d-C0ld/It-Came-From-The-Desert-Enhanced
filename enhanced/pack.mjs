import fs from 'node:fs'
const read=p=>fs.readFileSync(p,'utf8'),png=fs.readFileSync('scena.png')
const rgb=png.subarray(png.indexOf('PLTE')+4,png.indexOf('PLTE')+772)
const palette=Array.from({length:256},(_,i)=>[...rgb.subarray(i*3,i*3+3)])
const atlas=JSON.parse(read('../analysis/research/atlas.js').split('const images=')[1].split(',sounds=')[0])
const film=JSON.parse(read('../analysis/research/movies.json'))['Amiga/BIGANT/ANAN']
const n=film.assets.length,sprites={},seen=new Set()
function visit(id){
 if(seen.has(id))return
 seen.add(id)
 if(id<n){
  sprites[id]=atlas['BIGANT/'+film.assets[id]]
  if(!sprites[id])throw Error(film.assets[id])
 }else for(let [child,w] of film.tracks[id-n][2]){
  if((w&255)===1)visit(child)
  if(![1,2,3,8,14].includes(w&255))throw Error(w)
 }
}
film.entry=n+film.tracks.findIndex(t=>t[0]==='antunit')
visit(film.entry)
film.tracks=film.tracks.map((t,i)=>seen.has(i+n)?t:null)
for(let i=1;i<=3;i++)sprites[-i]=atlas['OPEN/Bird'+i+'.win']
const vm=read('move.js')
const runtime=vm.slice(vm.indexOf('function obj'),vm.indexOf('let frame'))+vm.slice(vm.indexOf('function tick'),vm.indexOf('let screen8'))
const program='(()=>{const {film,n,sprites,palette}='+JSON.stringify({film,n,sprites,palette})+';\n'+runtime+read('motion.js')+'\n})()'
fs.writeFileSync('Segnale57.html',read('game.html').replace('src="scena.png"','src="data:image/png;base64,'+png.toString('base64')+'"').replace('<script src="motion.js"></script>',()=>'<script>'+program+'</script>'))

const soundBank=JSON.parse(read('../analysis/research/atlas.js').split(',sounds=')[1].split(',movies=')[0])
const sounds={}
for(const [k,s] of Object.entries(soundBank)){
 const name=k.split('/').pop()
 if(['click','ants','biplane','elbell','wooosh','exp','met','gunshot','compair'].includes(name))sounds[name]=s.data
}
const backs=['SCENE/!B06','SCENE/!B13','SCENE/!B12','BACKS/!B14','BACKS/!B21','BACKS/!B28','BACKS/!B22','BACKS/!B20'].map(k=>atlas[k])
const times=read('../analysis/research/hours.tsv').trim().split('\n')[610].split('\t')
if(times[1]!=='15-28A')throw Error('schedule')
const cast={film,n,sprites,backs,sounds,radio:times.slice(2).map(Number)}
const js='const {film,n,sprites,backs,sounds,radio}='+JSON.stringify(cast)+';\n'+runtime+read('reel.js')+read('projector.js')
fs.writeFileSync('UltimaOnda.html',read('reel.html').replace('/*BUNDLE*/',()=>js))

// Generate playable sites from both daily time slots of the verified selector.
const locations={},schedule=Array.from({length:15},()=>({}))
for(let id=1;id<=35;id++){
 const key='!B'+String(id).padStart(2,'0')
 locations[id]=atlas['SCENE/'+key]||atlas['BACKS/'+key]
}
for(const line of read('../analysis/research/hours.tsv').trim().split('\n').slice(1)){
 const [,id,...hours]=line.split('\t'),m=/^(\d+)-(\d+)A$/.exec(id)
 if(!m)continue
 const i=+m[2]
 if(!locations[i]||hours[15]<0||![1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,18,21,22,25,29,30,31,32,33,34,35].includes(i))continue
 schedule[15-m[1]][i]={9:+hours[9],15:+hours[15]}
}
if(schedule.some(d=>!Object.keys(d).length))throw Error('day')
const people=['DT','PT','KW','PK','WL','OP','BT'].map(k=>atlas['PEOPLE/PC'+k])
const portraitPalette=atlas['PEOPLE/PCBT'].palette
const campaign={film,n,sprites,backs:locations,sounds,schedule,people,portraitPalette}
const projector=read('projector.js').split('function wave()')[0]
const game='const {film,n,sprites,backs,sounds,schedule,people,portraitPalette}='+JSON.stringify(campaign)+';\n'+runtime+read('campaign-core.js')+read('campaign-ui.js')+projector+read('campaign-view.js')
fs.writeFileSync('QuindiciGiorni.html',read('campaign.html').replace('/*BUNDLE*/',()=>game))
fs.writeFileSync('schedule.json',JSON.stringify(schedule))

// The second edition keeps place indices distinct from background indices.
const placeTable=JSON.parse(read('../analysis/research/places.json'))
const timetable=Array.from({length:15},()=>({}))
for(const line of read('../analysis/research/hours.tsv').trim().split('\n').slice(1)){
 const [,id,...hours]=line.split('\t'),m=/^(\d+)-(\d+)A$/.exec(id)
 if(!m)continue
 const i=+m[2],p=placeTable[i],open=h=>p.start>p.end?h>=p.start||h<p.end:h>=p.start&&h<p.end
 if(!locations[p.bg]||!open(15)||hours[15]<0)continue
 timetable[15-m[1]][i]={9:open(9)?+hours[9]:-100,15:+hours[15]}
}
if(timetable.some(d=>!Object.keys(d).length))throw Error('timetable')
const movies=JSON.parse(read('../analysis/research/movies.json'))
const resources=new Map(Object.entries(atlas).map(([k,v])=>[k.toLowerCase(),v]))
const actors=['D','L','PS','BTB','DWL'].map(key=>{
 const film=movies['Amiga/PEOPLE/!'+key]
 const sprites=film.assets.map(k=>resources.get('people/'+k.toLowerCase())||null)
 for(const [,h,ops] of film.tracks)for(const [id,w] of ops){
  if(![1,3,8,14,16,18,19].includes(w&255))throw Error(key)
  if((w&255)===1&&id<sprites.length&&!sprites[id])throw Error(film.assets[id])
 }
 return {film,sprites}
})
const edition={...campaign,mapData:atlas['ANI/MMAP'].data,placeTable,schedule:timetable,actors}
const extended='const {film,n,sprites,backs,sounds,schedule,people,portraitPalette,actors,placeTable,mapData}='+JSON.stringify(edition)+';\n'+runtime+read('serial.js')+read('campaign-core.js')+read('dialogue.js')+read('campaign-ui.js')+read('chart.js')+projector+read('actors.js').replace('/*VM*/',()=>runtime)+read('campaign-view.js')
fs.writeFileSync('LaVoce.html',read('campaign.html').replace('/*BUNDLE*/',()=>extended))
fs.writeFileSync('timetable.json',JSON.stringify(timetable))

const caves=JSON.parse(read('../analysis/research/under.json')).maps
const art=Object.fromEntries(Object.entries(atlas).filter(([k])=>k.startsWith('UNDER/')).map(([k,v])=>[k.slice(6),v]))
const deepSource='const {caves,art,sounds}='+JSON.stringify({caves,art,sounds})+';\n'+read('deep-core.js')+read('deep-ui.js')+read('suit.js')+read('deep-render.js')+read('deep-play.js')
const deep=read('deep.html').replace('/*DEEP*/',()=>deepSource)
fs.writeFileSync('Formicaio.html',deep)
const expeditionSource='const expeditionPage='+JSON.stringify(deep).replaceAll('</','<\\/')+';\n'+read('bridge.js')
fs.writeFileSync('LaDiscesa.html',read('campaign.html').replace('/*BUNDLE*/',()=>expeditionSource+extended))

// Keep the previous standalone releases and save slots available.
const swarmData=JSON.parse(read('../analysis/research/swarm.json'))
const echoSource='const swarmData='+JSON.stringify(swarmData)+';\n'+read('echo.js')+deepSource.replace('under-57-v1','echo-57-v1')
const echo=read('deep.html').replace('/*DEEP*/',()=>echoSource)
fs.writeFileSync('SOS.html',echo)
const broadcast='const liveRadio=true,expeditionPage='+JSON.stringify(echo).replaceAll('</','<\\/')+';\n'+read('bridge.js')
fs.writeFileSync('RadioBuio.html',read('campaign.html').replace('/*BUNDLE*/',()=>broadcast+extended.replace('under-campaign-v3','echo-campaign-v4')))
const fourth=read('director.js')+'\n'+broadcast+extended.replace('under-campaign-v3','fourth-reel-v1')
fs.writeFileSync('QuartaBobina.html',read('campaign.html').replace('/*BUNDLE*/',()=>fourth))

const floors=JSON.parse(read('../analysis/research/hospital.json'))
const admissions=JSON.parse(read('../analysis/research/admissions.json'))
const dialogues=[fs.existsSync('../analysis/i18n/story.it.json')?'i18n/story.it.json':'research/story.json','research/story.json'].map(file=>JSON.parse(read('../analysis/'+file)).Amiga.find(o=>o.id==='*30').branches.map(b=>b.lines))
const wardArt=Object.fromEntries(Object.entries(atlas).filter(([k])=>/^HOSP\/(HERO|MDOC|MCST|tiles)/.test(k)).map(([k,v])=>[k.slice(5),v]))
const ward=read('ward.html').replace('/*WARD*/',()=> 'const {floors,admissions,dialogues,wardArt}='+JSON.stringify({floors,admissions,dialogues,wardArt})+';\n'+read('ward-core.js')+read('ward-ui.js'))
fs.writeFileSync('Melville.html',ward)
const wardSource='const {wardPage,causes,caseNotes}='+JSON.stringify({wardPage:ward,causes:admissions,caseNotes:dialogues}).replaceAll('</','<\\/')+';\n'+read('ward-bridge.js')
fs.writeFileSync('TurnoDiNotte.html',read('campaign.html').replace('/*BUNDLE*/',()=>wardSource+fourth.replace('fourth-reel-v1','night-shift-v1')))

const iceData=JSON.parse(read('../analysis/research/ice.json'))
const garage=Object.fromEntries(Object.entries(atlas).filter(([k])=>k.startsWith('CHICK/')).map(([k,v])=>[k.slice(6),v]))
const iceSounds={click:sounds.click,skid:soundBank['Desert3/sfx/skid'].data,carcrash:soundBank['Desert3/sfx/carcrash'].data}
const messages=[
 ['Ice ha sterzato davanti al drive-in. Per un soffio siamo ancora vivi.','Ice swerved outside the drive-in. We made it by inches.'],
 ['Ho inchiodato e sterzato appena in tempo per evitare Ice.','I hit the brakes and swerved just in time to miss Ice.']
]
messages.push(['Un lampo bianco. Poi una voce fra le sirene. «Avvisate Judy. Sta arrivando un altro paziente.»','A white flash. Then a voice through the sirens. “Tell Judy we have another patient coming in.”'])
const icePage=read('ice.html').replace('/*ICE*/',()=> 'const {iceData,garage,iceSounds,messages}='+JSON.stringify({iceData,garage,iceSounds,messages})+';\n'+read('ice-core.js')+read('ice-render.js')+read('ice-ui.js'))
fs.writeFileSync('Ice.html',icePage)
const roadSource='const {roadPage,iceCalendar}='+JSON.stringify({roadPage:icePage,iceCalendar:iceData}).replaceAll('</','<\\/')+';\n'+read('ice-bridge.js')
fs.writeFileSync('PolvereECromo.html',read('campaign.html').replace('/*BUNDLE*/',()=>roadSource+wardSource+fourth.replace('fourth-reel-v1','chrome-reel-v1')))

const kfan=JSON.parse(read('../analysis/research/movies.json'))['Amiga/FIGHT/KFAN']
const rules=JSON.parse(read('../analysis/research/blades.json'))
const parts=Object.fromEntries(kfan.assets.map((k,i)=>[i,atlas['FIGHT/'+k]]).filter(([,v])=>v))
const effects={click:sounds.click,compair:sounds.compair,wooosh:sounds.wooosh,stab1:soundBank['Desert3/sfx/stab1'].data}
const bladeSrc="const $=q=>document.querySelector(q);const {film,rules,sprites,background,effects}="+JSON.stringify({film:kfan,rules,sprites:parts,background:atlas['FIGHT/fightback.pic'],effects})+';\n'+runtime+read('blade-core.js')+read('blade-render.js')+read('blade-ui.js')
const bladePage=read('blade.html').replace('/*BLADES*/',()=>bladeSrc)
fs.writeFileSync('Duello.html',bladePage)
const bladeBridge='const duelPage='+JSON.stringify(bladePage).replaceAll('</','<\\/')+';\n'+read('blade-bridge.js')
fs.writeFileSync('LameAlDriveIn.html',read('campaign.html').replace('/*BUNDLE*/',()=>bladeBridge+roadSource+wardSource+fourth.replace('fourth-reel-v1','blades-campaign-v1')))

// AntBeBig and detachable tips, with their own MovE namespace.
const giant=JSON.parse(read('../analysis/research/movies.json'))['Amiga/BIGANT/ANAN']
const closeSprites={}
giant.assets.forEach((name,id)=>{
 if(/^(BA[LR]|BigGuy|BigMouth|Pistol)/i.test(name))closeSprites[id]=atlas['BIGANT/'+name]
})
const closeSource='const closeShot=(()=>{const {film,sprites}='+JSON.stringify({film:giant,sprites:closeSprites})+';const n=film.assets.length,render=true;\n'+runtime+read('inertia.js')+read('sights.js')+'\n})();\n'
const hunt=bladeBridge+roadSource+wardSource+fourth.replace('fourth-reel-v1','sights-v1')
fs.writeFileSync('Antenne.html',read('campaign.html').replace('/*BUNDLE*/',()=>hunt.replace(read('campaign-view.js'),()=>closeSource+read('campaign-view.js')).replace('Lame al drive-in','Antenne').replace('Drive-in Blades','Antennae')))

const field=JSON.parse(read('../analysis/research/districts.json'))
const units=Object.fromEntries(Object.entries(atlas).filter(([k])=>/^WANI\/(ANTS|TCAN|TANK|JETS|SMOK|tiles.pic)/.test(k)).map(([k,v])=>[k.slice(5),v]))
const fx=Object.fromEntries(['tank','jet','exp'].map(k=>[k,soundBank['Desert3/sfx/'+k].data]))
const front=read('front.html').replace('/*FRONT*/',()=> 'const {units,fx,maps}='+JSON.stringify({units,fx,maps:field.maps})+';\n'+read('front-core.js')+read('front-ui.js'))
fs.writeFileSync('Convoglio.html',front)
const frontBridge='const frontPage='+JSON.stringify(front).replaceAll('</','<\\/')+';\n'+read('front-bridge.js')
fs.writeFileSync('FronteDiSabbia.html',read('Antenne.html').replace('<script>',()=>'<script>'+frontBridge).replace('sights-v1','front-v1'))

const aircraft=Object.fromEntries(Object.entries(atlas).filter(([k])=>/^WANI\/(PLAN|tiles.pic)/.test(k)).map(([k,v])=>[k.slice(5),v]))
const {words}=JSON.parse(read('../analysis/research/terrain.json'))
const flight=read('flight.html').replace('/*FLIGHT*/',()=> 'const {units,words,world,slots,maps,engine}='+JSON.stringify({units:aircraft,words,...field,engine:sounds.biplane})+';\n'+read('flight-core.js')+read('flight-ui.js'))
fs.writeFileSync('Biplano.html',flight)
const flightBridge='const flightPage='+JSON.stringify(flight).replaceAll('</','<\\/')+';\n'+read('flight-bridge.js')
fs.writeFileSync('AliSullaValle.html',read('FronteDiSabbia.html').replace('<script>',()=>'<script>'+flightBridge).replace('front-v1','flight-v1'))

const groundUnits=Object.fromEntries(Object.entries(atlas).filter(([k])=>/^WANI\/(ANTS|DUDE|tiles.pic)/.test(k)).map(([k,v])=>[k.slice(5),v]))
const chase=read('chase.html').replace('/*CHASE*/',()=> 'const {units,maps,voices,faces,portraitPalette,sizes}='+JSON.stringify({units:groundUnits,sizes:JSON.parse(read('../analysis/research/chase.json')).sizes,maps:field.maps,voices:{ants:sounds.ants,click:sounds.click,elbell:sounds.elbell},faces:people,portraitPalette})+';\n'+read('campaign-view.js').split('let targetX')[0]+read('chase-core.js')+read('chase-ui.js'))
fs.writeFileSync('Soccorso.html',chase)
const chaseBridge='const chasePage='+JSON.stringify(chase).replaceAll('</','<\\/')+';\n'+read('chase-bridge.js')
fs.writeFileSync('LaStradaDelRitorno.html',read('AliSullaValle.html').replace('<script>',()=>'<script>'+chaseBridge).replace('flight-v1','chase-v1'))

const fian=JSON.parse(read('../analysis/research/movies.json'))['Amiga/FIRE/FIAN']
const {x:fireX,y:fireY,wait,cap}=JSON.parse(read('../analysis/research/embers.json'))
const flames=Object.fromEntries(fian.assets.map((name,i)=>[i,atlas[Object.keys(atlas).find(k=>k.toLowerCase()==='fire/'+name.toLowerCase())]]).filter(([,v])=>v))
const fireData={film:fian,n:fian.assets.length,sprites:flames,background:atlas['BACKS/!B28'],rules:{x:fireX,y:fireY,wait,cap},words,fx:{fire:soundBank['Desert3/sfx/fire'].data,water:sounds.compair,end:sounds.elbell}}
const firePage=read('fire.html').replace('/*FIRE*/',()=> 'const {film,n,sprites,background,rules,words,fx}='+JSON.stringify(fireData)+';\n'+runtime+read('inertia.js')+read('fire-core.js')+read('fire-ui.js'))
fs.writeFileSync('Incendio.html',firePage)
const fireBridge='const firePage='+JSON.stringify(firePage).replaceAll('</','<\\/')+';\n'+read('fire-bridge.js')
fs.writeFileSync('StanzaInFiamme.html',read('LaStradaDelRitorno.html').replace('<script>',()=>'<script>'+fireBridge).replace('chase-v1','fire-v1'))

const btb=JSON.parse(read('../analysis/research/movies.json'))['Amiga/PEOPLE/!BTB']
const portraitAssets=btb.assets.map(name=>atlas['PEOPLE/'+name])
const prelude=fian.assets.map((name,i)=>flames[i]??atlas['PEOPLE/'+name]??null)
prelude[0]=fireData.background
// FIAN references a missing small falling stone. Use the actual glowing sample.
prelude[15]=prelude[14]
const scripts=[fs.existsSync('../analysis/i18n/story.it.json')?'i18n/story.it.json':'research/story.json','research/story.json'].map(f=>JSON.parse(read('../analysis/'+f)).Amiga)
const lines=[['12-24A',2],['15-24A',5]].map(([id,j])=>scripts.map(records=>records.find(a=>a.id===id).branches[j].lines[0].replace(/^BTB · (?:\^ >4 )?/,'')))
const sceneData={talk:portraitAssets,btb,prelude,lines,impact:sounds.met}
const shot=read('fire.html').replace('</style>',()=>read('prelude.css')+'</style>').replace('</main>',()=>'</main>'+read('prelude.html')).replace('/*FIRE*/',()=> 'const {film,n,sprites,background,rules,words,fx}='+JSON.stringify(fireData)+';\nconst prologueData='+JSON.stringify(sceneData)+';\n'+read('prelude.js').replace('/*VM*/',()=>runtime)+runtime+read('inertia.js')+read('fire-core.js')+read('fire-ui.js'))
fs.writeFileSync('Biff.html',shot)
const prologueBridge='const cinematicFire=true,firePage='+JSON.stringify(shot).replaceAll('</','<\\/')+';\n'+read('fire-bridge.js')
fs.writeFileSync('LaPietraDiBiff.html',read('LaStradaDelRitorno.html').replace('<script>',()=>'<script>'+prologueBridge).replace('chase-v1','biff-v1'))

const archive=JSON.parse(read('../analysis/research/movies.json'))
const geezFilms={},castImages={}
for(const [key] of JSON.parse(read('../analysis/research/geez.json')).matching){
 const scene=geezFilms[key]=archive['Amiga/PEOPLE/!'+key]
 for(const name of scene.assets){
  castImages[name]=atlas[Object.keys(atlas).find(k=>k.toLowerCase()==='people/'+name.toLowerCase())]
  if(!castImages[name])throw Error(name)
 }
}
const speech=[[1,1],[1,4],[4,0]].map(([b,l])=>scripts.map(records=>records.find(a=>a.id==='15-24A').branches[b].lines[l].split(' · ')[1]))
const visitData={films:geezFilms,castImages,speech,bg:atlas["BACKS/!B14"],map:edition.mapData,rects:Array.from({length:5},(_,i)=>placeTable[i+1].rect),bray:soundBank['Desert2/sfx/donkey'].data}
const visitPage=read('geez.html').replace('/*GEEZ*/',()=> 'const data='+JSON.stringify(visitData)+';\n'+read('geez-ui.js').replace('/*VM*/',()=>runtime))
fs.writeFileSync('Geez.html',visitPage)
const geezBridge='const geezPage='+JSON.stringify(visitPage).replaceAll('</','<\\/')+';\n'+read('geez-bridge.js')
fs.writeFileSync('LaMappaDiGeez.html',read('LaPietraDiBiff.html').replace('<script>',()=>'<script>'+geezBridge).replace('biff-v1','geez-v1'))

const labLines=[['12-26A',0],['9-24Z',1],['12-35A',0]].map(([key,index])=>scripts.map(records=>records.find(a=>a.id===key).branches[0].lines[index].split(' · ')[1]))
const labActors=['DWL','DW','G'].map(key=>{
 const film=structuredClone(movies['Amiga/PEOPLE/!'+key])
 const index=name=>film.assets.length+film.tracks.findIndex(t=>t[0]===name)
 const mouth=film.tracks[film.entry-film.assets.length][2].find(([id])=>id===index('M1b'))
 mouth[0]=index(key+'Mouth')
 return {film,sprites:film.assets.map(k=>resources.get('people/'+k.toLowerCase()))}
})
const wellData={actors:labActors,backs:[atlas['BACKS/!B19'],atlas['BACKS/!B28'],atlas['BACKS/!B14']],labLines,click:sounds.click,bell:sounds.elbell}
const labShot=read('wells.html').replace('/*LAB*/',()=> 'const {actors,backs,labLines,click,bell}='+JSON.stringify(wellData)+';\n'+read('wells-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime)))
fs.writeFileSync('Wells.html',labShot)
const labBridge='const labPage='+JSON.stringify(labShot).replaceAll('</','<\\/')+';\n'+read('wells-bridge.js')
fs.writeFileSync('IlCalcoDiWells.html',read('LaMappaDiGeez.html').replace('<script>',()=>'<script>'+labBridge).replace('geez-v1','wells-v1'))

const cityActors=['May','BS','PS'].map(key=>{
const mayorFilm=structuredClone(movies['Amiga/PEOPLE/!'+key])
const mayIndex=name=>mayorFilm.assets.length+mayorFilm.tracks.findIndex(t=>t[0]===name)
mayorFilm.tracks[mayorFilm.entry-mayorFilm.assets.length][2].find(([id])=>id===mayIndex('M1b'))[0]=mayIndex(key.toUpperCase()+'Mouth')
return {film:mayorFilm,sprites:mayorFilm.assets.map(k=>resources.get('people/'+k.toLowerCase()))}
})
const statements=scripts.map(records=>[['*25',2],['*32',1]].map(([key,b])=>records.find(a=>a.id===key).branches[b].raw[1][1].at(-1)))
const hearing=scripts.map(records=>records.find(a=>a.id==='*34').branches.map(b=>b.raw.map(([,parts])=>parts.at(-1).replace(/^\^ [>+]\d+ /,''))))
const reports=scripts.map(records=>[8,9,10,11].map(i=>records.find(a=>a.id==='*26').branches[i].raw[0][1].at(-1)))
const cityData={actors:cityActors,backs:[locations[27],locations[18],locations[25]],statements,hearing,reports,click:sounds.click,bell:sounds.elbell}
const cityShot=read('mayor.html').replace('/*MAYOR*/',()=> 'const {actors,backs,statements,hearing,reports,click,bell}='+JSON.stringify(cityData)+';\n'+read('mayor-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime)))
fs.writeFileSync('Sindaco.html',cityShot)
const cityBridge='const cityPage='+JSON.stringify(cityShot).replaceAll('</','<\\/')+';\n'+read('mayor-bridge.js')
fs.writeFileSync('IPieniPoteri.html',read('IlCalcoDiWells.html').replace('<script>',()=>'<script>'+cityBridge).replace('wells-v1','mayor-v1'))

const patrolData=JSON.parse(read('../analysis/research/command.json'))
const patrolAssets={actors:[cityActors[2]],backs:[locations[25]],map:edition.mapData,places:placeTable,
 icons:['AMAN','PMAN','CMAN','TMAN','SANT'].map(k=>atlas['ANI/'+k]),
 call:scripts.map(records=>records.find(a=>a.id==='*32').branches[2].raw[0][1].at(-1)),click:sounds.click,bell:sounds.elbell}
const patrolShot=read('dispatch.html').replace('/*PATROL*/',()=> 'const {actors,backs,map,places,icons,call,click,bell}='+JSON.stringify(patrolAssets)+';\nconst patrolData='+JSON.stringify(patrolData)+';\n'+read('dispatch-core.js')+read('dispatch-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime)))
fs.writeFileSync('Pattuglie.html',patrolShot)
const wreckData={actors:patrolAssets.actors,backs:patrolAssets.backs,
 speech:scripts.map(records=>records.find(a=>a.id==='12-32A').branches[0].raw[0][1].at(-1).replace(/^\^ >236 /,'')),
 clips:['screeeems','carcrash','ants'].map(k=>soundBank['Desert3/sfx/'+k].data)}
const wreckShot=read('dispatch.html').replace('/*PATROL*/',()=> 'const {actors,backs,speech,clips}='+JSON.stringify(wreckData)+';\n'+read('wreck-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime)))
fs.writeFileSync('IlNastro.html',wreckShot)
const patrolBridge='const wreckPage='+JSON.stringify(wreckShot).replaceAll('</','<\\/')+';\nconst patrolPage='+JSON.stringify(patrolShot).replaceAll('</','<\\/')+';\nconst patrolData='+JSON.stringify(patrolData)+';\n'+read('dispatch-core.js')+read('dispatch-bridge.js')
fs.writeFileSync('LeUltimeSetteNotti.html',read('IPieniPoteri.html').replace('<script>',()=>'<script>'+patrolBridge).replace('mayor-v1','patrol-v1'))

const alertInfo=JSON.parse(read('../analysis/research/alert.json'))
const alertAssets={film,n,sprites,street:locations[30],news:alertInfo.text,fx:[sounds.ants,soundBank['Desert3/sfx/carcrash'].data,sounds.click]}
const antRender=read('projector.js').split('function dot(')[0]
const alertShot=read('alert.html').replace('/*CAR*/',()=> 'const {film,n,sprites,street,news,fx}='+JSON.stringify(alertAssets)+';\n'+read('alert-ui.js').replace('/*ANT*/',()=>runtime+antRender))
fs.writeFileSync('LaMacchina.html',alertShot)
const alertBridge='const alertPage='+JSON.stringify(alertShot).replaceAll('</','<\\/')+';\nconst {day:alertDay,text:alertText}='+JSON.stringify(alertInfo)+';\n'+read('alert-bridge.js')
fs.writeFileSync('LaMacchinaDelSindaco.html',read('LeUltimeSetteNotti.html').replace('<script>',()=>'<script>'+alertBridge).replace('patrol-v1','alert-v1'))

const hallCast=['J','BBB','BB','PS'].map(key=>{
 const film=structuredClone(movies['Amiga/PEOPLE/!'+key])
 const index=name=>film.assets.length+film.tracks.findIndex(t=>t[0]===name)
 film.tracks[film.entry-film.assets.length][2].find(([id])=>id===index(key==='J'?'M1j':'M1b'))[0]=index(key+'Mouth')
 return {film,sprites:film.assets.map(k=>resources.get('people/'+k.toLowerCase()))}
})
const hallText=Object.fromEntries(['11-24A','11-27A','10-32A','10-27A','9-20A','9-24A'].map(key=>[key,scripts.map((records,lang)=>{
 const lines=records.find(r=>r.id===key).branches.map(b=>b.raw.map(([,p])=>p.at(-1).replace(/^\^\s*(?:[+>\-]\d+\s*)+/,'')))
 if(key==='10-27A'&&lang===1)lines[2][0]=JSON.parse(read('../analysis/research/story.json')).DOS.find(r=>r.id===key).branches[2].raw[0][1].at(-1)
 return lines
})]))
const hallData={actors:hallCast,backs:[28,20,25,13].map(k=>locations[k]),lines:hallText,duel:bladePage,click:sounds.click}
const hallShot=read('neptune.html').replace('/*HALL*/',()=> 'const {actors,backs,lines,duel,click}='+JSON.stringify(hallData).replaceAll('</','<\\/')+';\n'+read('neptune-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime)))
fs.writeFileSync('Nettuno.html',hallShot)
const neptuneBridge='const neptunePage='+JSON.stringify(hallShot).replaceAll('</','<\\/')+';\n'+read('neptune-bridge.js')
fs.writeFileSync('LaFigliaDiNettuno.html',read('LaMacchinaDelSindaco.html').replace('<script>',()=>'<script>'+neptuneBridge).replace('alert-v1','neptune-v1'))
const mineCast=['MS','PS'].map(key=>{
 const film=structuredClone(movies['Amiga/PEOPLE/!'+key])
 const index=name=>film.assets.length+film.tracks.findIndex(t=>t[0]===name)
 film.tracks[film.entry-film.assets.length][2].find(([id])=>id===index(key==='J'?'M1j':'M1b'))[0]=index(key+'Mouth')
 return {film,sprites:film.assets.map(k=>resources.get('people/'+k.toLowerCase()))}
})
const mineLines=scripts.map(records=>['7-12A','7-32A'].map(key=>records.find(r=>r.id===key).branches.map(b=>b.raw.map(([,p])=>p.at(-1)))))
const mineData={actors:mineCast,backs:[7,25,2,3].map(k=>locations[k]),lines:mineLines}
const mineShot=read('mines.html').replace('/*MINES*/',()=> 'const {actors,backs,lines}='+JSON.stringify(mineData)+';\n'+read('mines-core.js')+read('mines-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime)))
fs.writeFileSync('SOSMiniera.html',mineShot)
const mineBridge='const minePage='+JSON.stringify(mineShot).replaceAll('</','<\\/')+';\n'+read('mines-core.js')+read('mines-bridge.js')
fs.writeFileSync('QuindiciDistintivi.html',read('LaFigliaDiNettuno.html').replace('<script>',()=>'<script>'+mineBridge).replace('neptune-v1','mines-v1'))
const railData={backs:[locations[11],locations[2]],click:sounds.click}
const railShot=read('rail.html').replace('/*RAIL*/',()=> 'const {backs,click}='+JSON.stringify(railData)+';\n'+read('rail-core.js')+read('rail-ui.js'))
fs.writeFileSync('GalleriaM2.html',railShot)
const railBridge='const railPage='+JSON.stringify(railShot).replaceAll('</','<\\/')+';\n'+read('rail-core.js')+read('rail-bridge.js')
fs.writeFileSync('UltimoConvoglio.html',read('QuindiciDistintivi.html').replace('<script>',()=>'<script>'+railBridge).replace('mines-v1','rail-v1'))
fs.writeFileSync('ValleLibera.html',read('UltimoConvoglio.html').replace('<script>',()=>'<script>'+read('valley.js')+'\n').replace('rail-v1','valley-v1'))
const kbugActor=structuredClone(actors[0])
const dust=kbugActor.film
const dustIndex=name=>dust.assets.length+dust.tracks.findIndex(t=>t[0]===name)
dust.tracks[dust.entry-dust.assets.length][2].find(([id])=>id===dustIndex('M1b'))[0]=dustIndex('DMouth')
const kbugArchive=scripts.map(records=>Array.from({length:15},(_,day)=>records.find(r=>r.id===(15-day)+'-28A').branches[0].raw.filter(([tag])=>tag==='d').map(([,p])=>p.at(-1)).join(' ')))
const kbugCode='const {kbugActor,kbugBg,kbugArchive}='+JSON.stringify({kbugActor,kbugBg:locations[21],kbugArchive})+';\n'+read('kbug-core.js')+read('kbug-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime))
fs.writeFileSync('LaValleInOnda.html',read('ValleLibera.html').replace('<script>',()=>'<script>'+kbugCode+'\n').replace('valley-v1','kbug-v1'))
const journey='const journeyTable='+read('../analysis/research/journey.json')+';\n'+read('journey.js')
fs.writeFileSync('StradeDiPolvere.html',read('LaValleInOnda.html').replace('<script>',()=>'<script>'+journey+'\n').replace('kbug-v1','journey-v1'))
const fuelWindows=JSON.parse(read('../analysis/research/fuel.json'))
const fuelLines=scripts.map(rs=>Object.fromEntries(Object.keys(fuelWindows).map(d=>[d,rs.find(r=>r.id===(16-d)+'-31A').branches[1].raw[0][1].at(-1).replace(/^\^\s*>51\s*/,'')])))
const elmer=structuredClone(movies['Amiga/PEOPLE/!E'])
const elmerIndex=name=>elmer.assets.length+elmer.tracks.findIndex(t=>t[0]===name)
elmer.tracks[0][2].find(([id])=>id===elmerIndex('M1b'))[0]=elmerIndex('EMouth')
const fuelActor={film:elmer,sprites:elmer.assets.map(k=>resources.get('people/'+k.toLowerCase()))}
const fuelCode='const {fuelWindows,fuelLines,fuelActor,fuelBg}='+JSON.stringify({fuelWindows,fuelLines,fuelActor,fuelBg:locations[24]})+';\n'+read('fuel.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime))
const tank=echo.replace('<script>','<script>const meteredFuel=true;').replace('<button id="flare">','<button id="mode"></button><button id="flare">').replace('echo-57-v1','tank-v1')
fs.writeFileSync('Serbatoio.html',tank)
const dustGame=read('StradeDiPolvere.html')
const encodedEcho=JSON.stringify(echo).replaceAll('</','<\\/')
if(!dustGame.includes(encodedEcho))throw Error('Missing expedition')
fs.writeFileSync('LaRiservaDiElmer.html',dustGame.replace(encodedEcho,()=>JSON.stringify(tank).replaceAll('</','<\\/')).replace('<script>',()=>'<script>'+fuelCode+'\n').replace('journey-v1','fuel-v1'))
const shaftMaps=Function('caves','swarmData',read('echo.js')+read('deep-core.js')+`
return caves.map((m,index)=>{
 prepareEcho({index,seed:0,support:0},m)
 return {nav:m.nav,points:m.points,trail:path(m,...m.points),sites:m.sites}
})`)(structuredClone(caves),swarmData)
const surveyCode='const shaftMaps='+JSON.stringify(shaftMaps)+';\n'+read('survey-core.js')+read('survey-ui.js')
const surveyTank=tank.replace('tank-v1','shafts-v1')
fs.writeFileSync('LeBoccheDelDeserto.html',read('LaRiservaDiElmer.html').replace(JSON.stringify(tank).replaceAll('</','<\\/'),()=>JSON.stringify(surveyTank).replaceAll('</','<\\/')).replace('<script>',()=>'<script>'+surveyCode+'\n').replace('fuel-v1','survey-v1'))

const atlasIntro='const placeTable='+JSON.stringify(placeTable)+',expeditionPage='+JSON.stringify(surveyTank.replace('shafts-v1','atlas-v1')).replaceAll('</','<\\/')+';\n'+surveyCode
fs.writeFileSync('AtlanteDelNido.html',read('survey.html').replace('/*ATLAS*/',()=>atlasIntro))

fs.writeFileSync('LaRondaDelleSei.html',read('LeBoccheDelDeserto.html')
 .replace('<script>',()=>'<script>'+read('ronda.js')+'\n')
 .replace('survey-v1','watch-v1').replace('shafts-v1','watch-shafts-v1'))

fs.writeFileSync('LaLungaMarcia.html',read('LaRondaDelleSei.html')
 .replace('<script>',()=>'<script>'+read('colony.js')+'\n')
 .replace('watch-v1','march-v1').replace('watch-shafts-v1','march-shafts-v1'))

fs.writeFileSync('LaSecondaChiamata.html',read('LaLungaMarcia.html')
 .replace('<script>',()=>'<script>'+read('ties.js')+'\n')
 .replace('march-v1','ties-v1').replace('march-shafts-v1','ties-shafts-v1'))

fs.writeFileSync('VociNellaPolvere.html',read('LaSecondaChiamata.html')
 .replace('<script>',()=>'<script>'+read('secrets.js')+'\n')
 .replace('ties-v1','rumors-v1').replace('ties-shafts-v1','rumors-shafts-v1'))

fs.writeFileSync('LaSciaDelSegnale.html',read('VociNellaPolvere.html')
 .replace('<script>',()=>'<script>'+read('echoes.js')+'\n')
 .replace('rumors-v1','echoes-v1').replace('rumors-shafts-v1','echoes-shafts-v1'))

// Sociability, nerve. The names and personal histories are adaptations.
const dispositions=['52','34','24','42','13','32','51','52','33','21','43','13','41','23','54','22','32','51','44','23','34','24','24','32','43','12','31','23','52','51','22','13','34','14','21','43','53','31']
const townReplies=read('town-replies.txt').trim().split('\n')
const townLetters=read('town-letters.txt').trim().split('\n')
const residents=read('residents.txt').trim().split('\n').map((line,i)=>{
 const [name,actor,route,relations,...text]=line.split('|')
 const [friend,rival]=relations.split(' ').map(Number)
 const [social,nerve]=dispositions[i].split('').map(Number)
 if(text.length!==8||friend===i||rival===i||friend===rival)throw Error(name)
 text.push(...townReplies[i].split("|"),...townLetters[i].split("|"))
 if(text.length!==12||text.some(t=>!t))throw Error(name)
 return {name,actor,sites:route.split(' ').map(Number),friend,rival,social,nerve,text}
})
const townActors={}
for(const {actor:key} of residents){
 if(key==='-'||townActors[key])continue
 const film=structuredClone(movies['Amiga/PEOPLE/!'+key])
 const index=name=>film.tracks.findIndex(t=>t[0].toLowerCase()===name.toLowerCase())
 const mouth=index(key+'Mouth')
 if(mouth>=0){
  const cue=film.tracks[film.entry-film.assets.length][2].find(([id])=>['M1b','M1j','M1bi','M1e','M1h'].includes(film.tracks[id-film.assets.length]?.[0]))
  if(cue)cue[0]=film.assets.length+mouth
 }
 const sprites=film.assets.map(k=>resources.get('people/'+k.toLowerCase())||null)
 if(key!=="L"&&sprites.some(s=>!s)){console.log(key,film.assets.filter((_,k)=>!sprites[k]));continue}
 townActors[key]={film,sprites}
}
const townCode='const {residents,townActors}='+JSON.stringify({residents,townActors})+';\n'+read('town-core.js')+read('town-ui.js').replace('/*ACTORS*/',()=>read('actors.js').replace('/*VM*/',()=>runtime))
fs.writeFileSync('LeFinestreDiLizardBreath.html',read('LaSciaDelSegnale.html')
 .replace('<script>',()=>'<script>'+townCode+'\n')
 .replace('echoes-v1','town-v1').replace('echoes-shafts-v1','town-shafts-v1'))
await import('./build034.mjs')
await import('./build035.mjs')
await import('./build036.mjs')
await import('./build037.mjs')
await import('./build038.mjs')
await import('./build039.mjs')
await import('./build040.mjs')
await import('./build041.mjs')
await import('./build042.mjs')
