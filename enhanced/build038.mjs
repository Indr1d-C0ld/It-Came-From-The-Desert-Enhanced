import vm from 'node:vm'
import fs from 'node:fs'
import {createRequire} from 'node:module'
const require=createRequire(import.meta.url)
const {PNG}=require('pngjs')
const read=p=>fs.readFileSync(p,'utf8')
const sheet=PNG.sync.read(fs.readFileSync('items038.png'))
const edges=[0,196,379,558,732,907,1071,1242,1402]
const props=Array.from({length:40},(_,i)=>{
 const row=i/5|0,y0=edges[row],y1=edges[row+1]
 const [x0,x1]=[[0,241,450,665,883,1122],[0,235,450,676,888,1122],[0,228,433,668,889,1122],[0,216,455,663,888,1122],[0,230,448,651,889,1122],[0,217,457,667,881,1122],[0,231,457,645,880,1122],[0,219,445,656,877,1122]][row].slice(i%5,i%5+2)
 const scale=Math.max((x1-x0)/78,(y1-y0)/70)
 const pixels=[]
 for(let y=0;y<72;y++)for(let x=0;x<80;x++){
  const rgb=[0,0,0];let alpha=0
  for(let dy=0;dy<3;dy++)for(let dx=0;dx<3;dx++){
   const u=Math.floor((x-40+(dx+.5)/3)*scale+(x1+x0)/2),v=Math.floor((y-36+(dy+.5)/3)*scale+(y1+y0)/2)
   if(u<x0||u>=x1||v<y0||v>=y1)continue
   const off=4*(u+sheet.width*v),a=sheet.data[off+3]/255
   alpha+=a
   for(let c=0;c<3;c++)rgb[c]+=a*sheet.data[off+c]
  }
  pixels.push(alpha<4.5?null:rgb.map(v=>v/alpha))
 }
 return pixels
})
let bins=[props.flat().filter(Boolean)]
for(let k=0;k<6;k++)bins=bins.flatMap(b=>{
 const mean=[0,1,2].map(c=>b.reduce((v,p)=>v+p[c],0)/b.length)
 const error=mean.map((v,c)=>b.reduce((s,p)=>s+(p[c]-v)**2,0))
 const idx=error.indexOf(Math.max(...error))
 b.sort((p,q)=>p[idx]-q[idx])
 return [b.slice(0,b.length>>1),b.slice(b.length>>1)]
})
const palette=bins.map((b,k)=>{
 b.forEach(p=>p.index=k+1)
 return [0,1,2].map(c=>Math.round(b.reduce((s,p)=>s+p[c],0)/b.length))
})
const sprites=props.map(arr=>Buffer.from(arr.map(p=>p?.index||0)).toString('base64'))
let game=read('APorteChiuse.html')
function hook(key,value){
 if(game.split(key).length!==2)throw Error('Missing or ambiguous 038 hook '+key.slice(0,55))
 game=game.replace(key,()=>value)
}
hook('function canBook037(s,i){','const ink038='+JSON.stringify(palette)+',props038='+JSON.stringify(sprites)+';\n'+read('case038.js')+read('archive038.js')+'\nfunction canBook037(s,i){')
hook(' if(s.visit)return nightChoice037(s,id)',' if(s.visit)return nightChoice037(s,id)\n if(Number.isSafeInteger(id)&&id>=100000&&id<100380)return move038(s,id)')
hook('  if(v.items.length)r.home={day:s.day,items:v.items,guest:v.guest}', '  if(v.items.length){r.home={day:s.day,items:v.items,guest:v.guest};file038(s,v.i)}')
hook(' g.putImageData(img,0,0)\n const menu=add(left', ' g.putImageData(img,0,0);desk038(g,s,i)\n const menu=add(left')
hook(" if(!v.items.length)add(right,'blockquote'",` add(right,'b',T('Oggetto • ','Object • ')+T(...keepsakes034[i]))
 add(left,'small',T('Porterai una copia dei documenti nell’Archivio prove.','Copies will be added to your evidence files.'))
 if(!v.items.length)add(right,'blockquote'`)
hook('boardButton036(s,button);alarmPanel035(s,button)','boardButton036(s,button);archiveButton038(s,button);alarmPanel035(s,button)')
hook('  if(r.home){\n   add(main',`  if(r.home){
   add(main,'button',T('Archivio prove','Evidence files'),()=>{close();archive038(i)})
   add(main`)
hook('const reports036={',`const reports036={
 leak038:[-1,'Il Doc ha intercettato una lettera per @.','Doc intercepted a letter for @.','Il Doc ha distrutto la posta di @.','Doc destroyed the mail of @.'],
 pressure038:[-1,'Il Doc ha ricattato @.','Doc blackmailed @.','Il Doc ha difeso @.','Doc stood up for @.'],`)
hook('  book037:T(',`  print038:T('Il Doc ha ritirato una ristampa.','Doc collected a reprint.'),
  talk038:T('Una copia della lettera da ','A copy of the letter from ')+name,
  intercept038:T('Posta intercettata allo Star.','Mail intercepted at the Star.'),
  take038:T('Reperto in borsa.','Item recovered.'),
  proof038:T('Orari verificati.','Timeline checked.'),
  retry038:T('I conti non tornano.','The times don’t add up.'),
  well038:T('Reperto al laboratorio. Ronda avvisata.','Exhibit at the lab. Watch alerted.'),
  give038:T('Oggetto restituito in privato.','Item returned privately.'),
  threat038:T('Il Doc ha ricattato ','Doc blackmailed ')+name,
  book037:T(`)
hook("function townMap(s,id,line,e){",`function townMap(s,id,line,e){
 s.town.forEach((r,i)=>{
  if(!r.file||r.file.closed||!r.file.photo||r.file.item||r.story.clue!==id)return
  const b=document.createElement('button')
  b.textContent=T('Reperto • ','Exhibit • ')+residents[i].name
  b.onclick=()=>{chart.close();archive038(i)};e.append(b)
 })
`)
hook('town037-v1','town038-v1')
hook('town037-shafts-v1','town038-shafts-v1')
hook("T('A porte chiuse','Behind Closed Doors')","T('La prova del tempo','A Matter of Time')")
new vm.Script(game.slice(game.indexOf("<script>")+8,game.lastIndexOf("</script>")))
fs.writeFileSync('LaProvaDelTempo.html',game)
