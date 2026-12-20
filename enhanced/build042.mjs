import vm from 'node:vm'
import fs from 'node:fs'
import {createRequire} from 'node:module'
import {indexed} from './indexed.mjs'
const require=createRequire(import.meta.url)
const {PNG}=require('pngjs')
const sheet=PNG.sync.read(fs.readFileSync('mainstreet042.png'))
const pixels=[]
for(let y=0;y<270;y++)for(let x=0;x<480;x++){
 const rgb=[0,0,0]
 for(let j=0;j<4;j++)for(let i=0;i<4;i++){
  const u=Math.floor((x+(i+.5)/4)*sheet.width/480),v=Math.floor((y+(j+.5)/4)*sheet.height/270)
  for(let k=0;k<3;k++)rgb[k]+=sheet.data[4*(u+sheet.width*v)+k]
 }
 pixels.push(rgb.map(v=>Math.round(v/16)))
}
const read=p=>fs.readFileSync(p,'utf8')
let game=read('LaCittaCheRespira.html')
function hook(k,v){
 if(!game.includes(k))throw Error('Missing 042 hook '+k.slice(0,55))
 game=game.replace(k,()=>v)
}
hook('function archive038(chosen){','const street042='+JSON.stringify(indexed(pixels,8))+';\n'+read('after042.js')+read('street042.js')+'\nfunction archive038(chosen){')
hook('function options(s){','function options(s){\n if(s.dark)return nightOrders042(s).map(o=>o.id)')
hook('function decide(s,id){','function decide(s,id){\n if(s.dark||id===1800)return Number.isSafeInteger(id)&&move042(s,id)')
hook('function draw(){\n if(state.visit)', 'function draw(){\n if(state.dark){show042();return}\n if(state.visit)')
hook('if(s.invite&&begin037(s))return true\n return finishNight037(s)','if(s.invite&&begin037(s))return true\n return start042(s)')
hook('delete s.visit\n  return finishNight037(s)','delete s.visit\n  return start042(s,20*(v.items.length+Number(!!v.listen)))')
hook("add(header,'button',T('Lingua • EN','Language • IT'),()=>{it=!it;portal.close();openHome037()})",`add(header,'button',T('Lingua • EN','Language • IT'),()=>{it=!it;portal.close();openHome037()})
 add(header,'button',s.out042?T('✓ Uscita • annulla','✓ Outing • cancel'):T('Esci dopo la visita','Go out after visit'),()=>{
  if(decide(s,1800)){portal.close();openHome037()}
 }).id='afterVisit042'`)
hook('dawn040(s);dawn041(s)','dawn040(s);dawn041(s);wake042(s)')
hook("forecast041(s);alarmPanel035(s,button)","forecast041(s);alarmPanel035(s,button);button042(s,button)")
hook('const reports036={',`const reports036={
 snoop042:[-1,'Il Doc spiava @ con %.','Doc spied on @ with %.','Il Doc ha messo in guardia @.','Doc warned @.'],
 press042:[-1,'Il Doc ha raccontato allo Star della notte di @ con %.','Doc told the Star about @ and %.','Il Doc ha protetto @ dai giornalisti.','Doc shielded @ from reporters.'],`)
hook('  book037:T(',`  warn042:T('Ha annullato l’appuntamento con ','Called off the meeting with ')+name,
  met042:T('Incontro dopo il coprifuoco con ','After-hours meeting with ')+name,
  trust042:T('Il Doc ha taciuto su ','Doc kept quiet about ')+name,
  story042:T('Il Doc ha rivelato l’incontro con ','Doc exposed the meeting with ')+name,
  caught042:T('Ha sorpreso il Doc alla finestra.','Caught Doc at the window.'),
  book037:T(`)
hook("textContent=T('La città che respira','The Living Town')","textContent=T('Le voci della notte','Voices in the Night')")
hook(' if(r.file?.closed===6)lines.push',` for(const night of s.nights||[])for(const p of night.pairs){
  if(p.a!==i)continue
  if(p.warned)lines.push(T('Ha seguito il consiglio del Doc e ha spento la luce.','Took Doc’s advice and turned off the light.'))
  if(p.choice===1815)lines.push(T('Lo Star ha raccontato la sua notte con ','The Star reported the night with ')+residents[p.b].name+'.')
  if(p.choice===1814)lines.push(T('Nessuno ha saputo dell’incontro con ','Nobody heard about the meeting with ')+residents[p.b].name+'.')
 }
 if(r.file?.closed===6)lines.push`)
hook('town041-v1','town042-v1')
hook('town041-shafts-v1','town042-shafts-v1')
hook("typeof roadDay==='function'?2083","typeof roadDay==='function'?2500")
new vm.Script(game.slice(game.indexOf("<script>")+8,game.lastIndexOf("</script>")))
fs.writeFileSync('LeVociDellaNotte.html',game)
