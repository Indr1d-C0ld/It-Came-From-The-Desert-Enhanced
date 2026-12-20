import fs from 'node:fs'
const read=p=>fs.readFileSync(p,'utf8')
function sub(s,needle,to){
 if(!s.includes(needle))throw Error('Missing 034 hook '+needle.slice(0,60))
 return s.replace(needle,()=>to)
}
const core=read('fire-core.js').replace('s.jets.push({i,x,y,age:0})','s.jets.push({i,x,y,age:0,tool:s.tool})')
const ui=read('fire-ui.js')
 .replace(' const u=manual?', ' air034()\n const u=manual?')
 .replace(' blit({id:16},u,v+64)',' blit({id:16},u,v+64);nozzle034(u,v)')
 .replace('  const water=','  if(j.tool)continue\n  const water=')
 .replace('  if(!h)return\n  const x=','  if(!h||s.smog[i]>=7)return\n  const x=')
 .replace(' })\n}\nfunction loopAudio',' })\n ui034()\n}\nfunction loopAudio')
 .replace('s=ignition(seed,false,targets)','s=room034(seed,targets)')
 .replace(' updateFire(s)',' tick034(s)')
 .replace(' if(i!==-1){',` if(i!==-1){
  if(s.stun||s.tool&&!s.cans||i>=0&&s.smog[i]>=7)return`)
 .replace('  if(i>=0){hand=',`  if(s.tool){s.cans--;s.foamShots=true}
  if(i===-2&&s.jets.at(-1).i>=0)s.precise=true
  if(timed)s.real=true
  if(i>=0){hand=`)
 .replace('reset(cfg?.seed',`for(const key of ['power','vent','tool'])$('#'+key).onclick=()=>action034(key)
reset(cfg?.seed`)
 .replace('111:0),it,audio)','111:0),it,audio,s)')
const gear='<div class="row" style="margin:8px 0"><button id="power"></button><button id="vent"></button><button id="tool"></button></div>'
function room(page){
 page=sub(page,read('fire-core.js')+read('fire-ui.js'),core+read('flashover.js')+ui)
 return sub(page,'<div id="controls">',gear+'<div id="controls">')
}
const quote=s=>JSON.stringify(s).replaceAll('</','<\\/')
let game=read('LeFinestreDiLizardBreath.html')
game=sub(game,quote(read('Biff.html')),quote(room(read('Biff.html'))))
const objects=read('keepsakes034.txt').trim().split('\n').map(l=>l.split('|'))
if(objects.length!==38||objects.some(o=>o.length!==2))throw Error('Missing keepsake')
game=sub(game,read('town-core.js'),'const keepsakes034='+JSON.stringify(objects)+';\n'+read('lives034.js')+read('medals034.js')+read('town-core.js'))
const bridge=read('fire-bridge.js')
game=sub(game,bridge,bridge.replace('s.fire=id','s.fire=id;aftermath034(s,id)').replace('language,audio)=>','language,audio,roomState)=>')
 .replace('if(id)act(id)','if(id&&roomState)fireMedals034(roomState)\n if(id)act(id)'))
game=sub(game,'function newGame(){reset(Math.floor(Math.random()*1000000))}','function newGame(){reset((state.seed+1+Math.floor(Math.random()*999999))%1000000)}')
game=game.replace('town-v1','town034-v1').replace('town-shafts-v1','town034-shafts-v1')
 .replace("['rescue','done','clash','help','flight','work']","['salvaged','soot','rescue','done','pact','rift','clash','help','flight','work']")
 .replaceAll('Le finestre di Lizard Breath','Cenere su Lizard Breath').replaceAll('The Windows of Lizard Breath','Ashes over Lizard Breath')
fs.writeFileSync('CenereSuLizardBreath.html',game)
fs.writeFileSync('Incendio034.html',room(read('Incendio.html')))
