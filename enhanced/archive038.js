function icon038(i,side=72){
 const a=props038[i],c=document.createElement('canvas'),g=c.getContext('2d')
 c.width=80;c.height=72;c.style.cssText='width:'+side+'px;max-width:100%;height:auto;image-rendering:pixelated'
 const raw=atob(a),img=g.createImageData(80,72)
 for(let n=0;n<raw.length;n++){
  const p=raw.charCodeAt(n)
  if(p)img.data.set([...ink038[p-1],255],4*n)
 }
 g.putImageData(img,0,0)
 return c
}
function photo038(id,i){
 const bg=backs[placeTable[id].bg],raw=atob(bg.data)
 const c=document.createElement('canvas');c.width=160;c.height=100
 const g=c.getContext('2d'),img=g.createImageData(160,100)
 const frame=document.createElement('canvas');frame.width=320;frame.height=200
 const back=g.createImageData(320,200)
 for(let j=0;j<64000;j++){
  const k=3*raw.charCodeAt(j)
  back.data.set([bg.palette[k],bg.palette[k+1],bg.palette[k+2],255],4*j)
 }
 townPhoto(frame,i,null,back)()
 const pixels=frame.getContext('2d').getImageData(0,0,320,200).data
 for(let j=0;j<16000;j++){
  const x=j%160,y=Math.floor(j/160),k=4*(640*y+2*x)
  const l=Math.round((pixels[k]*.35+pixels[k+1]*.5+pixels[k+2]*.15)/13)*11
  img.data.set([l+33,l+16,l*.79+15,255],4*j)
 }
 g.putImageData(img,0,0)
 return c
}
function desk038(g,s,i){
 g.imageSmoothingEnabled=false
 g.drawImage(photo038(s.town[i].story.clue,s.town[i].story.partner),142,160,40,25)
 // The object in the room is an illustration in a file card, not the physical exhibit.
 g.fillStyle='#2c1822';g.fillRect(108,150,26,34)
 g.fillStyle='#e2bc82';g.fillRect(106,148,26,34)
 g.drawImage(icon038(i),107,150,24,22)
 g.fillStyle='#694136'
 for(let k=0;k<3;k++)g.fillRect(110,174+2*k,17-k*3,1)
}
function archive038(chosen){
 if(portal.open||aiming||state.visit)return
 const s=state,page=document.createElement('section')
 page.id='files038'
 function add(parent,tag,text,fn){
  const n=document.createElement(tag);n.textContent=text;parent.append(n)
  if(fn)n.onclick=fn
  return n
 }
 function close(){portal.close();portal.replaceChildren()}
 function locate(p){close();showMap.click();selectPlace(p)}
 function person(i){close();openTown(i)}
 add(page,'style',`
 #files038{background:#17131e;color:#ffe1b4;min-height:100%;padding:clamp(10px,2vw,24px);font:16px/1.43 monospace}
 #files038 header{display:flex;align-items:center;flex-wrap:wrap;gap:12px;border-block:2px solid #995645;padding:9px 0}
 #files038 h2{color:#ffb266;margin:0 auto 0 0;font:italic bold clamp(25px,4vw,47px) Georgia}
 #files038 button{white-space:normal;text-align:left;background:#3c2330;color:#ffe3b4;border:1px solid #985646;font:inherit;margin:3px;padding:8px;cursor:pointer}
 #files038 button:hover,#files038 button.selected{background:#783d36;border-color:#ffc072}
 #files038 .do{color:#b4ffdc;border-color:#5c9985}
 #files038 .shelf{display:grid;grid-template-columns:22% 43% minmax(0,1fr);gap:14px;margin-top:18px}
 #files038 .tabs{max-height:68svh;overflow:auto;scrollbar-color:#b7684b #221522}
 #files038 .tabs button{display:flex;align-items:center;gap:8px;width:96%}
 #files038 .paper{color:#40282a;background:repeating-linear-gradient(#ebca95 0 25px,#dfbb87 25px 26px);padding:17px;border-top:5px solid #984831;box-shadow:inset 0 0 28px #a3663e70}
 #files038 .paper b{color:#84352c}#files038 .paper h3{margin:6px 0;font:bold 29px Georgia}
 #files038 aside{background:#2c1e28;padding:14px;border-top:4px solid #d87b48}
 #files038 p{margin:8px 0 14px}#files038 b{color:#90dfcb}
 #files038 canvas{display:block;max-height:none;image-rendering:pixelated}
 #files038 aside b{display:block;margin:10px 0 5px}
 #files038 .snap{width:75%;margin:12px auto;border:7px solid #fff1ca;box-shadow:3px 4px #56312a70}
 #files038 .stamp{color:#fff3dc;background:#85372b;display:inline-block;font-size:14px;padding:2px 6px}
 @media(max-width:780px){#files038 .shelf{display:flex;flex-direction:column}#files038 .tabs{display:flex;overflow-x:auto}#files038 .tabs button{flex:0 0 170px}}
 `)
 const head=add(page,'header','')
 add(head,'h2',T('Archivio prove','Evidence files'))
 add(head,'b',T('Giorno ','Day ')+(s.day+1)+' · '+roadClock(roadNow(s)/60))
 add(head,'button',T('Chiudi','Close'),close)
 const files=s.town.flatMap((r,i)=>r.file?[i]:[]).sort((a,b)=>s.town[b].home.day-s.town[a].home.day)
 if(!files.length){
  add(page,'p',T('Passa da un abitante, ascoltalo e organizza una visita alle 21. Esamina almeno un documento. Il primo fascicolo si aprirà quando lascerai la casa.','Meet a local, listen and arrange a 9 PM visit. Inspect at least one document. Your first file opens when you leave.'))
  add(page,'button',T('Gente del posto','Townsfolk'),()=>person())
 }else{
  const shelf=add(page,'div','');shelf.className='shelf'
  const tabs=add(shelf,'div',''),doc=add(shelf,'div',''),ops=add(shelf,'aside','')
  tabs.className='tabs';doc.className='paper'
  function render(i){
   tabs.replaceChildren();doc.replaceChildren();ops.replaceChildren()
   for(const j of files){
    const t=add(tabs,'button','',()=>render(j))
    t.append(icon038(j,39),residents[j].name+(s.town[j].file.closed?' ✓':''))
    if(i===j)t.className='selected'
   }
   const r=s.town[i],f=r.file,p=r.story.partner,who=residents[p].name,clue=r.story.clue,ids=orders038(s,i)
   const job=(k,label)=>{
    if(!ids.includes(k))return
    const btn=add(ops,'button',label+' · '+(k===3?'60':'30')+' min',()=>{
     if(decide(s,100000+10*i+k)){play('click');draw();render(i)}
    });btn.className='do';btn.dataset.proof=k
   }
   function map(p){if(s.place!==p&&valleyReady(s))add(ops,'button','↗ '+site(p),()=>locate(p))}
   const pic=icon038(i,94);pic.style.float='right';doc.append(pic)
   add(doc,'div','LB–'+String(i+1).padStart(2,'0')+' / '+T('Visita ','Visit ')+(r.home.day+1)).className='stamp'
   add(doc,'h3',residents[i].name)
   add(doc,'b',T(...keepsakes034[i]))
   add(doc,'p',f.closed?T('Reperto consegnato','Exhibit handed over'):f.item?T('In borsa dal giorno ','In bag since day ')+(f.item.day+1):T('Oggetto da recuperare','Item to retrieve'))
   if(r.home.items.includes(0))add(doc,'p','«'+document037(s,i,0)+'»')
   if(f.photo){
    const c=photo038(clue,p);c.className='snap';doc.append(c)
    add(doc,'b',T('FOTO • ','PHOTO • ')+roadClock(f.start/60)+' / '+site(clue))
    add(doc,'p',T('Sul retro, il nome di ','On the back, the name of ')+who+'. '+T('Qui è stato lasciato il reperto.','The item was left here.'))
   }
   if(f.letter){
    add(doc,'b',T('LETTERA • ','LETTER • ')+roadClock(f.end/60)+' / '+site(f.to))
    add(doc,'p',who+T(' scrive «A quell’ora ero già lì. Ho preso l’auto».',' writes “I was already there. I drove.”'))
    if(f.letter==='intercept')add(doc,'small',T('Copia intercettata allo Star.','Copy intercepted at the Star.'))
   }
   if(f.closed){
    add(ops,'b',T('CHIUSO • GIORNO ','CLOSED • DAY ')+(f.finished+1))
    add(ops,'p',f.closed===6?T('Wells ha identificato una pista chimica. Ronda a ','Wells identified a chemical trail. Watch at ')+site(f.target)+T(' • forza richiesta ',' • strength required ')+f.after:f.closed===7?T('Restituzione riservata. I due hanno ripreso a collaborare.','Returned in confidence. The pair are working together again.'):T('Ricatto. Una carica ottenuta, la voce circola in paese.','Blackmail. One charge gained and the story is circulating.'))
    add(ops,'button',residents[i].name,()=>person(i));return
   }
   if(!pressReady036(s))add(ops,'p',T('Serve mezz’ora libera fuori dalle scene obbligatorie.','You need half an hour outside scripted scenes.'))
   if(!f.photo||!f.letter){
    add(ops,'b',T('DOCUMENTI MANCANTI','MISSING DOCUMENTS'))
    if(!f.photo){add(ops,'p',T('Chiedi una ristampa allo Star.','Ask the Star for a reprint.'));job(0,T('Ritira la foto','Collect print'))}
    if(!f.letter){
     add(ops,'p',T('Chiedi una copia a ','Request a copy from ')+who+T(' oppure intercettala allo Star. Intercettarla costa fiducia e può generare pettegolezzi.',' or intercept it at the Star. Interception costs trust and may start gossip.'))
     job(1,T('Chiedi la lettera','Request letter'));job(2,T('Intercetta la lettera','Intercept letter'))
     if(!ids.includes(1))add(ops,'button',who,()=>person(p))
    }
    map(33)
   }
   if(f.photo&&f.letter){
    const path=route038(clue,f.to)
    add(ops,'b',T('ALIBI • SERA PRIMA DELL’INVASIONE','ALIBI • EVE OF THE INVASION'))
    add(ops,'p',T('Tempo minimo in auto ','Minimum driving time ')+path.min+' min'+(path.via.length?T(' via ',' via ')+path.via.map(site).join(' → '):'')+'.')
    if(!f.solved){
     add(ops,'p',T('Chi compare nella foto poteva trovarsi nel luogo indicato nella lettera a quell’ora?','Could the person in the photo have reached the place in the letter on time?'))
     if(f.attempts)add(ops,'p',T('Il calcolo non torna. Sottrai i due orari e riprova.','The timing is off. Subtract the two times and try again.'))
     job(4,T('Tempi compatibili','Timing fits'));job(5,T('Tempi impossibili','Timing impossible'))
    }else add(ops,'p',(valid038(s,i)?T('Compatibile. ','Timing fits. '):T('Contraddizione. ','Contradiction. '))+T('Intervallo ','Interval ')+(f.end-f.start)+' min.')
   }
   if(f.photo&&!f.item){
    add(ops,'b',T('RECUPERO','RECOVERY'));add(ops,'p',site(clue)+T(' • 1 ora libera.',' • 1 free hour.'))
    job(3,T('Recupera il reperto','Retrieve exhibit'));map(clue)
   }
   if(f.solved&&f.item){
    add(ops,'b',T('SCEGLI A CHI CONSEGNARLO','CHOOSE A RECIPIENT'))
    add(ops,'p',T('Wells può usare le tracce sul reperto per ridurre di ','Wells can use traces on the item to reduce by ')+(r.home.items.includes(0)?15:12)+T(' la forza richiesta alla ronda di oggi. Completa entro le 18.',' the strength needed for today’s watch. Finish by 18:00.'))
    job(6,T('Consegna a Wells','Give to Wells'));map(26)
    add(ops,'p',T('Restituiscilo a ','Return it to ')+residents[i].name+T(' per ricucire il rapporto con ',' to mend fences with ')+who+'.')
    job(7,T('Restituisci','Return item'));if(!ids.includes(7))add(ops,'button',residents[i].name,()=>person(i))
    if(!valid038(s,i)){
     add(ops,'p',T('Ricatta ','Blackmail ')+who+T(' in cambio di una carica. Serve spazio. Rischi una rottura e una voce ostile.',' for a charge. Requires space. Risks a rift and damaging gossip.'))
     job(8,T('Ricatta','Blackmail'));if(!ids.includes(8))add(ops,'button',who,()=>person(p))
    }
   }
   if([clue,33,26].includes(s.place)&&(s.colony.held.includes(s.place)||s.kbug.closed===s.place||closure035(s,s.place)))add(ops,'p',T('Sito inaccessibile per occupazione o danni.','Site unavailable due to damage or occupation.'))
  }
  render(files.includes(chosen)?chosen:files[0])
 }
 portal.replaceChildren(page);portal.showModal();portal.scrollTop=0
}
