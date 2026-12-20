import vm from 'node:vm'
import fs from 'node:fs'
import {createRequire} from 'node:module'
import {indexed} from './indexed.mjs'
const require=createRequire(import.meta.url)
const {PNG}=require('pngjs')
const sheet=PNG.sync.read(fs.readFileSync('interiors040.png'))
const rooms=[0,1,2].map(k=>{
 const top=[0,571,1145][k],bottom=[569,1143,1717][k]
 const samples=[]
 for(let y=0;y<200;y++)for(let x=0;x<320;x++){
  const rgb=[0,0,0]
  for(let dy=0;dy<3;dy++)for(let dx=0;dx<3;dx++){
   const u=Math.floor((x+(dx+.5)/3)*sheet.width/320),v=top+Math.floor((y+(dy+.5)/3)*(bottom-top)/200)
   for(let c=0;c<3;c++)rgb[c]+=sheet.data[4*(u+sheet.width*v)+c]
  }
  samples.push(rgb.map(v=>Math.round(v/9)))
 }
 return indexed(samples,8)
})
const read=p=>fs.readFileSync(p,'utf8')
let game=read('LeOmbreDiLizardBreath.html')
function hook(k,v){
 if(!game.includes(k))throw Error('Missing 040 hook '+k.slice(0,55))
 game=game.replace(k,()=>v)
}
hook('function archive038(chosen){','const rooms040='+JSON.stringify(rooms)+';\n'+read('legacy040.js')+read('voices040.js')+'\nfunction archive038(chosen){')
hook('townDay(s);morning039(s)','townDay(s);morning039(s);dawn040(s)')
hook('nightCircle037(s);evening039(s)','nightCircle037(s);evening039(s);dusk040(s)')
hook(' if(s.visit)return nightChoice037(s,id)',' if(s.visit)return nightChoice037(s,id)\n if(Number.isSafeInteger(id)&&id>=120000&&id<120030)return move040(s,id)')
hook('column039(s,button);','column039(s,button);button040(s,button);')
hook("  add(main,'h3',a.name)",`  add(main,'h3',a.name)
  const legacy=s.legacies.find(f=>f.heir===i)
  if(legacy)add(main,'button',names040[legacy.k]+' · '+status040(legacy),()=>{close();open040(legacy.k)})`)
hook("return ({search039:", "return ({seek040:T('Seguire le tracce del turno di notte','Search for the night worker'),search039:")
hook('const reports036={',`const reports036={
 honour040:[1,'Il Doc ha consegnato un ricordo a @.','Doc delivered a keepsake to @.','Il Doc ha bruciato i ricordi di @.','Doc burned the keepsakes of @.'],
 print040:[-1,'Il Doc ha pubblicato una confidenza destinata a @.','Doc published a secret meant for @.','Il Doc ha taciuto per proteggere @.','Doc kept quiet to protect @.'],`)
hook('  book037:T(',`  missing040:T('Nessuna notizia dal turno di notte.','No word from the night shift.'),
  resolve040:T('Ha ripreso il progetto in memoria di chi manca.','Returned to the project in memory of the lost.'),
  loss040:T('Il medico ha confermato il decesso.','The doctor confirmed the death.'),
  grudge040:T('Incolpa ','Blames ')+name,
  alive040:T('Il turno di notte è in salvo.','The night worker is safe.'),
  find040:T('Il Doc ha trovato un ricordo.','Doc found a keepsake.'),
  care040:T('Il Doc è rimasto ad ascoltare.','Doc stayed to listen.'),
  kept040:T('La promessa è stata mantenuta.','The promise was kept.'),
  printStory040:T('Lo Star ha pubblicato il segreto.','The Star printed the secret.'),
  book037:T(`)
hook('town039-v1','town040-v1')
hook('town039-shafts-v1','town040-shafts-v1')
hook("document.title=$('h1').textContent=T('Le ombre di Lizard Breath','Shadows of Lizard Breath')","document.title=$('h1').textContent=T('Ciò che resta di noi','What Remains of Us')")
new vm.Script(game.slice(game.indexOf("<script>")+8,game.lastIndexOf("</script>")))
fs.writeFileSync('CioCheRestaDiNoi.html',game)
