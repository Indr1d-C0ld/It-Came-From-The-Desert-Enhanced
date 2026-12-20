import fs from 'node:fs'
const read=p=>fs.readFileSync(p,'utf8')
let game=read('TurnoDiGuardia.html')
function hook(k,v){
 if(!game.includes(k))throw Error('Missing 036 hook '+k.slice(0,55))
 game=game.replace(k,()=>v)
}
hook(read('dispatch035.js'),read('dispatch035.js')+read('memory036.js')+read('portraits036.js'))
hook('if(typeof cast034==="function"&&!s.town[0].story)cast034(s)','if(!s.town[0].story)cast034(s);press036(s)')
hook('townNight(s);night035(s)','townNight(s);night035(s);close036(s)')
hook('function decide(s,id){',`function decide(s,id){
 if(Number.isSafeInteger(id)&&id>=2000)return pressMove036(s,id)
 if(Number.isInteger(id)&&id>=1500&&id<1538)return debt036(s,id-1500,true)`)
hook('r.aid=s.day;r.progress+=2','r.aid=s.day;r.debt=Math.min(2,r.debt+1);r.progress+=2')
hook('r.delivered=s.day','r.delivered=s.day;r.jealous=false')
hook('r.mood+r.rapport+residents[i].nerve','r.mood+r.rapport+opinion036(s,i)+residents[i].nerve')
hook('r.rapport>=2&&r.shared==null','r.rapport+Math.sign(opinion036(s,i))>=2&&r.shared==null')
hook('townPanel(s,button);alarmPanel035(s,button)','townPanel(s,button);boardButton036(s,button);alarmPanel035(s,button)')
hook('  save035:T(',`  worry036:T('In pensiero per ','Worried about ')+name,
  envy036:T('Vorrebbe le attenzioni che il Doc riserva a ','Envious of the time Doc spends with ')+name,
  rethink036:T('Ha smesso di credere a ','Stopped believing ')+name,
  air036:T('Ha trasmesso la versione verificata su ','Broadcast the confirmed account about ')+name,
  debt036:T('Ti ha restituito un favore con un ricambio.','Repaid a favor with a spare part.'),
  asked036:name?T('Ha citato come fonte ','Named a source • ')+name:T('Ha confermato il fatto di persona.','Confirmed the event firsthand.'),
  clear036:T('Avete chiarito la storia di ','You cleared up the story about ')+name,
  save035:T(`)
hook("  if(r.letter!=null){",`  if(debt036(s,i))command(1500+i,T('Chiedi un ricambio • 30 min','Call in a favor • 30 min'))
  if(r.letter!=null){`)
hook("  tag(T('RICORDI'",`  tag(T('OPINIONE DEL DOC ','OPINION OF DOC ')+opinion036(s,i)+' / 3')
  if(r.jealous)add(info,'p',T('Gelosia • prova a fare da tramite.','Jealous • try carrying a note.'))
  if(r.debt)add(info,'p',T('Favori da restituire • ','Favors owed • ')+r.debt)
  if(r.news.length)add(info,'button',T('Passaparola • ','Grapevine • ')+r.news.length,()=>{close();board036(r.news.at(-1).key,i)})
  tag(T('RICORDI'`)
hook("Math.min(2,r.rapport)+'/2'","Math.min(2,Math.max(0,r.rapport+Math.sign(opinion036(s,i))))+'/2'")
hook('Due gesti di attenzione aprono la strada a una confidenza.','La tua reputazione influenza la disponibilità a confidarsi.')
hook('Two friendly gestures can earn a confidence.','Your reputation affects how readily people confide in you.')
hook('if(actors.length)animateActor(0)','if(actors.length){animateActor(0);if(i===31)blink036(ctx,t)}else if(!where)portrait036(ctx,i,t)')
hook('if(moving&&townActors[a.actor])','if(moving)')
hook('town035-v1','town036-v1')
hook('town035-shafts-v1','town036-shafts-v1')
hook("T('Turno di guardia','On Watch')","T('La voce del paese','Word Around Town')")
fs.writeFileSync('LaVoceDelPaese.html',game)
