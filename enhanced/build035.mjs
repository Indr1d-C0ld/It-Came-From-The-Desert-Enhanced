import fs from 'node:fs'
const read=p=>fs.readFileSync(p,'utf8')
function sub(s,k,v){
 if(!s.includes(k))throw Error('Missing 035 hook '+k.slice(0,55))
 return s.replace(k,()=>v)
}
let panel=read('Incendio034.html')
function scene(k,v){panel=sub(panel,k,v)}
scene(read('flashover.js').split('\n')[1],`const venue=window.fireConfig.room
Object.assign(background,parent.backs035(venue.place))
rules.x=venue.x;rules.y=venue.y
const links034=venue.edges.map(e=>Array.from(e,Number))
`.trimEnd())
scene('s=room034(seed,targets);','s=room034(seed,cfg.level);s.power=!cfg.breaker;')
scene('parent.finishFire','parent.return035')
scene("T('La stanza in fiamme','The Burning Room')",'T(...venue.title)')
scene("T('Hai recuperato una carica.','One charge recovered.')","T('Edificio salvato.','Building saved.')")
scene("T('Ti risvegli al Melville.','You wake up at Melville.')","T('Edificio danneggiato.','Building damaged.')")
scene("T('Abbandona • ricovero','Give up • hospital')","T('Ritirati • danni','Leave • damage')")
scene('requestAnimationFrame(animate)\n</script>', 'requestAnimationFrame(animate);parent.ready035(window)\n</script>')
const voices=read('voices035.txt').trim().split('\n').map(l=>l.split('|'))
if(voices.length!==38||voices.some(x=>x.length!==2||x.includes('')))throw Error('voices')
const extra='const voices035='+JSON.stringify(voices)+';\nconst incidentPage035='+JSON.stringify(panel).replaceAll('</','<\\/')+';\nwindow.backs035=id=>backs[placeTable[id].bg];\n'+read('dispatch035.js')
let game=read('CenereSuLizardBreath.html')
function hook(k,v){game=sub(game,k,v)}
hook(read('lives034.js'),read('lives034.js').replace('7-i,28','7-i,24').replace('kind=take(threads034.length)','kind=take(8)+8*(townRoll(s,i,150)%2)')+read('leads035.js')+extra)
hook('function townDay(s){','function townDay(s){\n schedule035(s)')
hook('if(s.town)townNight(s)','if(s.town){townNight(s);night035(s)}')
hook('function decide(s,id){','function decide(s,id){\n if(Number.isInteger(id)&&id>=1100&&id<=1103)return incident035(s,id)')
hook('if(!s.colony?.held.includes(place)&&','if(!closure035(s,place)&&!s.colony?.held.includes(place)&&')
hook('function townMap(s,id,line,e){',`function townMap(s,id,line,e){
 if(closure035(s,id))line('strong',T('Danni da incendio • lavori sospesi oggi','Fire damage • work suspended today'))
 const a=active035(s)
 if(a&&rooms035[a.room].place===id){
  const btn=document.createElement('button');btn.textContent=T('Incendio • centralino','Fire • switchboard')
  btn.onclick=()=>{chart.close();board035()};e.append(btn)
 }`)
hook("  salvaged:T(",`  save035:T('Hai spento le fiamme. Il lavoro continua.','You put out the flames. Work continues.'),
  local035:T('Incendio domato da ','Fire put out by ')+name,
  crew035:T('Ha salvato il posto di lavoro di ','Saved the workplace of ')+name,
  lost035:T('Danni da incendio. Domani si ripulisce.','Fire damage. Cleanup tomorrow.'),
  salvaged:T(`)
hook("['salvaged','soot','rescue'","['save035','local035','lost035','salvaged','soot','rescue'")
hook("townText(i,r.aid!=null?4:1)","voice035(s,i)")
hook("if(s.town)townPanel(s,button)","if(s.town){townPanel(s,button);alarmPanel035(s,button)}")
hook('town034-v1','town035-v1')
hook('town034-shafts-v1','town035-shafts-v1')
game=game.replaceAll('Cenere su Lizard Breath','Turno di guardia').replaceAll('Ashes over Lizard Breath','On Watch')
fs.writeFileSync('TurnoDiGuardia.html',game)
