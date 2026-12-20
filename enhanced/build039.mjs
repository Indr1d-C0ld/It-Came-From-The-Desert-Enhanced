import vm from 'node:vm'
import fs from 'node:fs'
const read=p=>fs.readFileSync(p,'utf8')
let game=read('LaProvaDelTempo.html')
function hook(k,v){
 if(!game.includes(k))throw Error('Missing 039 hook '+k.slice(0,55))
 game=game.replace(k,()=>v)
}
hook('function archive038(chosen){',read('shadows039.js')+read('gazette039.js')+'\nfunction archive038(chosen){')
hook("if(typeof townDay==='function')townDay(s)","if(typeof townDay==='function'){townDay(s);morning039(s)}")
hook('close036(s);nightCircle037(s)','close036(s);nightCircle037(s);evening039(s)')
hook(' if(s.visit)return nightChoice037(s,id)',' if(s.visit)return nightChoice037(s,id)\n if(Number.isSafeInteger(id)&&id>=110000&&id<110030)return move039(s,id)')
hook('archiveButton038(s,button);','archiveButton038(s,button);column039(s,button);')
hook("add(head,'h2',T('Archivio prove','Evidence files'))","add(head,'h2',chosen<0?T('Le ombre di Lizard Breath','Shadows of Lizard Breath'):T('Archivio prove','Evidence files'))")
hook(' const files=s.town.flatMap((r,i)=>r.file?',` if(chosen<0){
  gazette039(s,-chosen-1,page,add,locate,person)
  portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
  return
 }
 const files=s.town.flatMap((r,i)=>r.file?`)
hook("  add(main,'h3',a.name)",`  add(main,'h3',a.name)
  s.shadows.forEach((f,j)=>{
   if([f.a,f.target,f.scout].includes(i)||f.log&&f.copy&&f.lie&&f.b===i)
    add(main,'button',T('Inchiesta № ','Investigation № ')+(j+1),()=>{close();archive038(-j-1)})
  })`)
hook("return ({work:townText", "return ({search039:T('Cercare il registro','Find the gate log'),hide039:T('Stare alla larga','Lie low'),work:townText")
hook('const reports036={',`const reports036={
 record039:[1,'Il Doc ha pubblicato il registro. Al volante, %.','Doc published the log. At the wheel, %.','Il Doc ha nascosto il registro per %.','Doc hid the log for %.'],`)
hook('  book037:T(',`  charge039:T('Ha accusato ','Accused ')+name,
  hide039:T('Si tiene alla larga da ','Lying low to avoid ')+name,
  log039:T('Trovato il registro dei camion.','Truck log found.'),
  copy039:T('Recuperata la copia carbone.','Carbon copy recovered.'),
  talk039:T('Ha parlato col Doc di ','Talked to Doc about ')+name,
  recorded039:T('Sul giornale il nome di ','In the paper today, ')+name,
  peace039:T('Accordo privato per la consegna di ','Private deal over the shipment by ')+name,
  book037:T(`)
hook('town038-v1','town039-v1')
hook('function desk038(g,s,i){',read('mantel039.js')+'\nfunction desk038(g,s,i){')
hook('g.putImageData(img,0,0);desk038(g,s,i)','const framePhoto=mantel039(s,i,img);g.putImageData(img,0,0);desk038(g,s,i)')
hook('#room037 b{color:', '#room037 b{display:block;margin:6px 0;color:')
hook(' function target(e){',` const framed=add(left,'button',T('Guarda il ritratto alla parete','Inspect the wall portrait'),()=>{
  const j=framePhoto.j
  detail.hidden=!detail.hidden
  detail.textContent=residents[j].name+' · '+(townLike(s,i,j)<0?T('La cornice è incrinata.','The frame is cracked.'):T('Sul retro, un progetto annotato a matita. ','On the back, a plan in pencil. ')+townText(j,0))
 })
 const detail=add(left,'p','');detail.id='portrait039';detail.hidden=true
 function target(e){`)
hook('  if(y<144||y>195)return -1',`  const f=framePhoto
  if(x>=f.x&&x<f.x+f.w&&y>=f.y&&y<f.y+f.h)return 3
  if(y<144||y>195)return -1`)
hook("k>=0&&!btns[k].disabled","k===3||k>=0&&!btns[k].disabled")
hook('if(k>=0)btns[k].click()','if(k===3)framed.click();else if(k>=0)btns[k].click()')
hook('town038-shafts-v1','town039-shafts-v1')
hook("T('La prova del tempo','A Matter of Time')","T('Le ombre di Lizard Breath','Shadows of Lizard Breath')")
new vm.Script(game.slice(game.indexOf("<script>")+8,game.lastIndexOf("</script>")))
fs.writeFileSync('LeOmbreDiLizardBreath.html',game)
