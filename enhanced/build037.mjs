import vm from 'node:vm'
import fs from 'node:fs'
import {portraits,interiors} from './atlas037.mjs'
const read=p=>fs.readFileSync(p,'utf8')
let game=read('LaVoceDelPaese.html')
function hook(k,v){
 if(!game.includes(k))throw Error('Missing 037 hook '+k.slice(0,55))
 game=game.replace(k,()=>v)
}
hook(read('portraits036.js'),'const cast037='+JSON.stringify(portraits)+';\n'+read('portraits037.js')+read('portraits036.js').slice(read('portraits036.js').indexOf('function blink036'))+read('rooms037.js'))
hook('else if(!where)portrait036(ctx,i,t)','else actor037(ctx,i,t)')
hook('town036-v1','town037-v1')
hook('town036-shafts-v1','town037-shafts-v1')
hook("T('La voce del paese','Word Around Town')","T('A porte chiuse','Behind Closed Doors')")
const diary=read('diary037.txt').trim().split('\n').map(l=>l.split('|'))
if(diary.length!==38||diary.some(d=>d.length!==3||!interiors[d[0]]))throw Error('diary')
hook(read('rooms037.js'),'const rooms037='+JSON.stringify(interiors)+',diary037='+JSON.stringify(diary)+';\n'+read('rooms037.js'))
hook('function decide(s,id){',`function decide(s,id){
 if(s.visit)return nightChoice037(s,id)
 if(Number.isInteger(id)&&id>=1600&&id<1638)return book037(s,id-1600)`)
hook('function options(s){','function options(s){\n if(s.visit)return [1703]')
hook('if(s.day%5===4){s.phase=1;',`if(s.invite&&begin037(s))return true
 return finishNight037(s)
}
function finishNight037(s){
 const a=chapter(s)
 if(s.day%5===4){s.phase=1;`)
hook('\nfunction draw(){','\nfunction draw(){\n if(state.visit){openHome037();return}')
hook('return !!s.valley?.seen.includes(p.clue)','return !!p.photo||!!s.valley?.seen.includes(p.clue)')
hook('  worry036:T(',`  book037:T('Vi siete dati appuntamento alle 21.','You arranged to meet at 9 PM.'),
  rain037:T('Appuntamento annullato.','Visit canceled.'),
  visit037:T('Una serata a casa insieme.','An evening together at home.'),
  leave037:T('Il Doc è andato via presto.','Doc left early.'),
  journal037:T('Ha letto una pagina del diario al Doc.','Read a diary entry to Doc.'),
  photo037:T('Ha mostrato la foto al Doc.','Showed Doc the photograph.'),
  letter037:T('Ha aperto una lettera di ','Opened a letter from ')+name,
  guest037:T('Ha trascorso la serata da ','Spent the evening with ')+name,
  worry036:T(`)
hook('  if(debt036(s,i))',`  if(canBook037(s,i))command(1600+i,T('Organizza visita alle 21 • 30 min','Arrange 9 PM visit • 30 min'))
  if(s.invite?.i===i)add(main,'small',T('Appuntamento stasera alle 21.','Visit tonight at 9 PM.'))
  if(r.home){
   add(main,'div',T('Visita • Giorno ','Visit • Day ')+(r.home.day+1)).className='tag'
   for(const k of r.home.items)add(main,'blockquote',document037(s,i,k))
  }
  if(debt036(s,i))`)
hook("  tag(T('RICORDI'",`  if(!r.home&&!r.betrayed&&!s.invite)add(info,'small',T('Dopo un primo gesto amichevole puoi chiedere un invito per le 21.','After a friendly gesture you may ask to visit at 9 PM.'))
  tag(T('RICORDI'`)
hook(" $('#auto').disabled=false",` if(s.invite)$('#brief').textContent+=' • 21:00 '+residents[s.invite.i].name
 $('#auto').disabled=false`)
hook('function townPhoto(canvas,i,where){','function townPhoto(canvas,i,where,roomImage){')
hook('ctx.putImageData(img,0,0)\n  if(actors.length)','ctx.putImageData(roomImage||img,0,0)\n  if(actors.length)')
hook('const paint=townPhoto(pc,i)\n function frame()', 'const paint=townPhoto(pc,i,null,img)\n function frame()')
hook('townNight(s);night035(s);close036(s)','townNight(s);night035(s);close036(s);nightCircle037(s)')
hook("r.rapport++;r.mood=townLimit(r.mood+1)\n  if(r.done==null)", "r.rapport++;delete r.shaken;r.mood=townLimit(r.mood+1)\n  if(r.done==null)")
hook("  book037:T(",`  call037:T('Ha telefonato per sapere come stava ','Called to check on ')+name,
  support037:T('È arrivata una telefonata da ','Received a call from ')+name,
  date037:T('Ha incontrato in segreto ','Met in secret with ')+name,
  cold037:T('Ha evitato lo sguardo di ','Avoided the gaze of ')+name,
  book037:T(`)
hook("  tag(T('LEGAMI'",`  if(r.shaken!=null)add(info,'p',T('Scosso dagli eventi del giorno ','Troubled by events on day ')+(r.shaken+1)+T('. Prova a leggere insieme il diario.','. Try reading the diary together.'))
  for(const {j,k} of circleLinks037(s,i)){
   if(k===2&&r.shared==null&&!r.home&&!r.diary.some(n=>n.what==='date037'))continue
   const label=T(['Famiglia','Lavoro e amicizie','Vecchia fiamma'],['Family','Work and friends','Old flame'])[k]
   add(info,'button',label+' • '+residents[j].name,()=>{local=false;input.value='';show(j)})
  }
  tag(T('LEGAMI'`)
hook('r.aid=s.day;r.debt=', 'r.aid=s.day;delete r.shaken;r.debt=')
hook('Scosso dagli eventi del giorno ','Restano i segni del giorno ')
hook('Prova a leggere insieme il diario.','Aiuta il progetto o leggete insieme il diario.')
hook('Try reading the diary together.','Help with the project or read the diary together.')
new vm.Script(game.slice(game.indexOf("<script>")+8,game.lastIndexOf("</script>")))
fs.writeFileSync('APorteChiuse.html',game)
