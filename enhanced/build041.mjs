import vm from 'node:vm'
import fs from 'node:fs'
import {createRequire} from 'node:module'
import {indexed} from './indexed.mjs'
const require=createRequire(import.meta.url)
const {PNG}=require('pngjs')
const sheet=PNG.sync.read(fs.readFileSync('interiors041.png'))
const rooms=[0,1,2].map(k=>{
 const top=[0,572,1146][k],bottom=[570,1142,1717][k]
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
let game=read('CioCheRestaDiNoi.html')
function hook(k,v){
 if(!game.includes(k))throw Error('Missing 041 hook '+k.slice(0,55))
 game=game.replace(k,()=>v)
}
// Give the eleven newer portraits a common four-bit-per-channel light ramp.
import {portraits} from './atlas037.mjs'
const cast=Object.fromEntries(Object.entries(portraits).map(([id,a])=>{
 const samples=Array.from(Buffer.from(a.data,'base64'),v=>v?[...a.palette[v]]:null)
 const reduced=indexed(samples,6)
 reduced.palette=reduced.palette.map(rgb=>rgb.map((v,k)=>17*Math.round(Math.max(0,Math.min(255,(v-112)*1.06+112+[1,0,3][k]))/17)))
 return [id,{...a,...reduced}]
}))
hook('const cast037='+JSON.stringify(portraits),'const cast037='+JSON.stringify(cast))
hook('function archive038(chosen){','const extra041='+JSON.stringify(rooms)+';\n'+read('climate041.js')+read('effects041.js')+'\nfunction archive038(chosen){')
hook('dawn040(s)}','dawn040(s);dawn041(s)}')
hook('evening039(s);dusk040(s)','evening039(s);dusk040(s);dusk041(s)')
hook('townRoll(s,i,6)%9<a.social','townRoll(s,i,6)%9<r.mind.care')
hook("textContent=T('Ciò che resta di noi','What Remains of Us')","textContent=T('La città che respira','The Living Town')")
hook('<figcaption></figcaption></figure>',`<figcaption></figcaption></figure>
<style>
#forecast041{width:100%;padding:7px;display:flex;align-items:center;justify-content:space-around;flex-wrap:wrap;background:#161522;color:#eacda9;border:1px solid #554152;cursor:pointer;font:14px monospace}
#forecast041[hidden]{display:none}#forecast041 b{color:#8edfcf}
#forecast041 span{display:flex;align-items:center;gap:4px;padding:4px}#forecast041 .current{color:#fff3cd;background:#563739}
#forecast041 canvas{width:23px}
@media(max-width:520px){#forecast041{font-size:12px;padding:4px}#forecast041 b{display:none}#forecast041 canvas{width:16px}}
</style><button id="forecast041"></button>`)
hook("button040(s,button);","button040(s,button);forecast041(s);")
hook("  tag(T('PROGETTO'", "  tag(mind041(r))\n  tag(T('PROGETTO'")
hook('  book037:T(',`  delay041:T('Partenza rinviata per il maltempo.','Departure delayed by rough weather.'),
  rest041:T('Ha annullato il viaggio per riposare.','Canceled the trip to rest.'),
  listen041:T('Il Doc è tornato ad ascoltare.','Doc came back to listen.'),
  book037:T(`)
hook("if(scene!==11){\n   for(let j=0;j<(shift(state).storm?38:9);j++)dot(323-(j*173+t*2)%330,136+j*19%62+Math.sin(j+t*.12)*2,2+j%3,1,6)",`if(scene!==11){
   skyPaint041(ctx,weather041(state),t,0,0,320,200,state.hour)`)
hook('scene040(c,k)\n  const item','scene040(c,k);nightAir041(c,k,s)\n  const item')
hook('room=rooms037[+diary037[i][0]]','kind=roomId041(i),room=kind<4?rooms037[kind]:extra041[kind-4]')
hook('[101,23,58,51]][+diary037[i][0]]','[101,23,58,51],[51,12,56,44],[165,26,43,35],[69,49,41,33]][roomId041(i)]')
hook('desk038(g,s,i)\n const menu','desk038(g,s,i);changes041(g,s,i,framePhoto)\n const menu')
hook('const paint=townPhoto(pc,i,null,img)',`const base=g.getImageData(0,0,320,200)
 let tick041=0
 const paint=townPhoto(pc,i,null,img)`)
hook('||!portal.open)return;paint();if(moving)setTimeout(()=>requestAnimationFrame(frame),88)',`||!portal.open)return
  g.putImageData(base,0,0);air041(g,kind,tick041++,s,i)
  img.data.set(g.getImageData(0,0,320,200).data)
  paint();if(moving)setTimeout(()=>requestAnimationFrame(frame),88)`)
hook('r.home==null&&!r.betrayed','!r.betrayed')
hook('if(!v||!Number.isInteger(id)||id<1700','if(v&&id===1704)return listen041(s)\n if(!v||!Number.isInteger(id)||id<1700')
hook('if(k!==3&&(v.items.length===2||v.items.includes(k)))','if(k!==3&&(v.items.length+Number(!!v.listen)>=2||v.items.includes(k)||r.home?.items.includes(k)))')
hook('if(v.items.length){r.home={day:s.day,items:v.items,guest:v.guest};file038(s,v.i)}',`if(r.home){
   r.home.visits=(r.home.visits||1)+1
   r.home.last=s.day
   r.home.items.push(...v.items)
   if(!r.file.closed){
    if(v.items.includes(1))r.file.photo??='home'
    if(v.items.includes(2))r.file.letter??='home'
   }
  }else if(v.items.length){r.home={day:s.day,items:v.items,guest:v.guest};file038(s,v.i)}`)
hook("townRemember(s,v.i,v.items.length?'visit037'", "townRemember(s,v.i,v.items.length||v.listen?'visit037'")
hook("String(v.items.length*20)", "String((v.items.length+Number(!!v.listen))*20)")
hook("const b=add(menu,'button',(v.items.includes(k)?","const b=add(menu,'button',(v.items.includes(k)||r.home?.items.includes(k)?")
hook('b.disabled=v.items.length===2||v.items.includes(k)','b.disabled=v.items.length+Number(!!v.listen)>=2||v.items.includes(k)||!!r.home?.items.includes(k)')
hook(" const framed=add(left",` add(left,'b','KBUG · '+sky041(weather041(s,21))+' · '+mind041(r))
 if(r.home){
  add(left,'blockquote','«'+visitText041(s,i)+'»')
  if(!v.listen&&v.items.length<2)add(left,'button',T('Resta ad ascoltare • 20 min','Stay and listen • 20 min'),()=>pick(4))
  if(v.listen)add(left,'b',T('Avete parlato a lungo.','You talked for a while.'))
 }
 const framed=add(left`)
hook("add(right,'button',v.items.length?T('Saluta","add(right,'button',v.items.length||r.home?T('Saluta")
hook("T('Visita • Giorno ','Visit • Day ')+(r.home.day+1)","T('Visite • ','Visits • ')+(r.home.visits||1)+T(' · Ultima il giorno ',' · Last on day ')+((r.home.last??r.home.day)+1)")
hook('town040-v1','town041-v1')
hook('town040-shafts-v1','town041-shafts-v1')
new vm.Script(game.slice(game.indexOf("<script>")+8,game.lastIndexOf("</script>")))
fs.writeFileSync('LaCittaCheRespira.html',game)
