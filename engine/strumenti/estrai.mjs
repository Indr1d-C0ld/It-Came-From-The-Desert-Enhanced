// Ricava da analysis/ ed enhanced/ le risorse che servono al motore C++.
//   data/estratti/risorse.bin   immagini, animazioni MovE, suoni, brani e strumenti, orari, luoghi
//   data/estratti/testi.tsv     chiave, italiano, inglese
// Derivano dai dischi originali e non vanno pubblicate. Uso: node engine/strumenti/estrai.mjs
import fs from 'node:fs'
import path from 'node:path'
import {fileURLToPath} from 'node:url'
import zlib from 'node:zlib'
const radice=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..')
const leggi=p=>fs.readFileSync(path.join(radice,p),'utf8')
const enh=p=>leggi('enhanced/'+p), ric=p=>leggi('analysis/research/'+p)
const dest=path.join(radice,'data/estratti');fs.mkdirSync(dest,{recursive:true})

const atlanteJs=ric('atlas.js')
const atlante=JSON.parse(atlanteJs.split('const images=')[1].split(',sounds=')[0])
const suoni=JSON.parse(atlanteJs.split(',sounds=')[1].split(',movies=')[0])
const film=JSON.parse(ric('movies.json')), luoghi=JSON.parse(ric('places.json'))
const orari=JSON.parse(enh('timetable.json'))

const pezzi=[]
const u8=v=>Buffer.from([v&255])
const u16=v=>{const b=Buffer.alloc(2);b.writeUInt16LE(v&65535);return b}
const u32=v=>{const b=Buffer.alloc(4);b.writeUInt32LE(v>>>0);return b}
const str=s=>{const b=Buffer.from(s);return Buffer.concat([u16(b.length),b])}
function aggiungi(tipo,nome,...parti){const c=Buffer.concat(parti);pezzi.push(Buffer.concat([u8(tipo),str(nome),u32(c.length),c]))}
const messe=new Set()
function immagine(nome,s){
 if(messe.has(nome))return
 messe.add(nome)
 const px=Buffer.from(s.data,'base64')
 if(px.length!==s.w*s.h)throw Error('dimensioni '+nome)
 aggiungi(1,nome,u16(s.w),u16(s.h),u16(s.ox),u16(s.oy),u16(s.key),u32(s.mask),u8(s.palette.length/3),Buffer.from(s.palette),px)
}
function pellicola(nome,f,risorse,entrata){
 const parti=[u16(f.assets.length)]
 for(const r of risorse)parti.push(str(r||''))
 parti.push(u16(entrata),u16(f.tracks.length))
 for(const [,,ops] of f.tracks){parti.push(u16(ops.length));for(const o of ops)for(let i=0;i<8;i++)parti.push(u16(o[i]))}
 aggiungi(2,nome,...parti)
}
// Un PNG a 8 bit, RGB o RGBA, senza librerie
function png(b){
 let p=8,width=0,height=0,N=4;const dati=[]
 while(p<b.length){
  const n=b.readUInt32BE(p),tipo=b.toString('latin1',p+4,p+8),d=b.subarray(p+8,p+8+n);p+=n+12
  if(tipo==='IHDR'){width=d.readUInt32BE(0);height=d.readUInt32BE(4);if(d[8]!==8||(d[9]!==6&&d[9]!==2)||d[12])throw Error('PNG non previsto');N=d[9]===6?4:3}
  if(tipo==='IDAT')dati.push(d)
 }
 const r=zlib.inflateSync(Buffer.concat(dati)),passo=width*N,data=Buffer.alloc(passo*height)
 for(let y=0;y<height;y++){
  const f=r[y*(passo+1)]
  for(let x=0;x<passo;x++){
   const a=x>=N?data[y*passo+x-N]:0,s=y?data[(y-1)*passo+x]:0,c=x>=N&&y?data[(y-1)*passo+x-N]:0
   const q=a+s-c,da=Math.abs(q-a),ds=Math.abs(q-s),dc=Math.abs(q-c)
   data[y*passo+x]=r[y*(passo+1)+1+x]+[0,a,s,(a+s)>>1,da<=ds&&da<=dc?a:ds<=dc?s:c][f]
  }
 }
 if(N===3){const v=Buffer.alloc(width*height*4,255);for(let i=0;i<width*height;i++)data.copy(v,i*4,i*3,i*3+3);return {width,height,data:v}}
 return {width,height,data}
}
// Quarantasette colori scelti sul ritratto: prima si divide a metà il gruppo più vario, poi si riassesta ogni colore sulla sua media
function riduci(tutti,quanti,ogni=1){
 const punti=tutti.filter(Boolean).filter((_,i)=>i%ogni===0),media=b=>[0,1,2].map(c=>b.reduce((s,p)=>s+p[c],0)/b.length)
 let gruppi=[punti]
 while(gruppi.length<quanti){
  let scelto=null
  for(const b of gruppi){
   if(b.length<2)continue
   const m=media(b)
   for(let c=0;c<3;c++){const v=b.reduce((s,p)=>s+(p[c]-m[c])**2,0)*[1,1.4,.8][c];if(!scelto||v>scelto.v)scelto={b,c,v,m}}
  }
  const {b,c,m}=scelto
  gruppi=gruppi.filter(g=>g!==b).concat([b.filter(p=>p[c]<=m[c]),b.filter(p=>p[c]>m[c])].filter(g=>g.length))
 }
 let colori=gruppi.map(media)
 const vicino=p=>{let k=0,d=1e9;colori.forEach((q,i)=>{const e=(p[0]-q[0])**2+1.4*(p[1]-q[1])**2+.8*(p[2]-q[2])**2;if(e<d){d=e;k=i}});return k}
 for(let giro=0;giro<4;giro++){
  const somme=colori.map(()=>[0,0,0,0])
  for(let i=0;i<punti.length;i+=3){const p=punti[i],s=somme[vicino(p)];for(let c=0;c<3;c++)s[c]+=p[c];s[3]++}
  colori=colori.map((q,i)=>somme[i][3]?somme[i].slice(0,3).map(v=>v/somme[i][3]):q)
 }
 return {palette:colori.map(q=>q.map(Math.round)),pixel:tutti.map(p=>p?vicino(p)+1:0)}
}
for(let i=1;i<=35;i++){
 const k='!B'+String(i).padStart(2,'0')
 immagine('fondo/'+i,atlante['SCENE/'+k]||atlante['BACKS/'+k])
}
;['DT','PT','KW','PK','WL','OP','BT'].forEach((k,i)=>immagine('volto/'+i,atlante['PEOPLE/PC'+k]))
immagine('mappa',atlante['ANI/MMAP'])
for(let i=1;i<=3;i++)immagine('uccello/'+i,atlante['OPEN/Bird'+i+'.win'])
const minuscole=new Map(Object.entries(atlante).map(([k,v])=>[k.toLowerCase(),[k,v]]))
;['D','L','PS','BTB','DWL'].forEach((k,i)=>{
 const f=film['Amiga/PEOPLE/!'+k]
 pellicola('attore/'+i,f,f.assets.map(a=>{const r=minuscole.get('people/'+a.toLowerCase());if(r)immagine(r[0],r[1]);return r?.[0]}),f.entry)
})
// Elmer, e Dusty al microfono: come nel prototipo, la bocca ferma lascia il posto a quella che parla
;[['E','EMouth'],['D','DMouth']].forEach(([k,bocca],i)=>{
 const f=structuredClone(film['Amiga/PEOPLE/!'+k]),posto=nome=>f.assets.length+f.tracks.findIndex(t=>t[0]===nome)
 const voce=f.tracks[f.entry-f.assets.length][2].find(([id])=>id===posto('M1b'))
 if(!voce)throw Error('bocca '+k)
 voce[0]=posto(bocca)
 pellicola('attore/'+(5+i),f,f.assets.map(a=>{const r=minuscole.get('people/'+a.toLowerCase());if(r)immagine(r[0],r[1]);return r?.[0]}),f.entry)
})
// Billy Bob senza la tunica, il giorno del coltello: la bocca ferma è la prima delle sei
{const f=structuredClone(film['Amiga/PEOPLE/!BB']),posto=n=>f.assets.length+f.tracks.findIndex(t=>t[0]===n)
 const voce=f.tracks[f.entry-f.assets.length][2].find(([id])=>id===posto('M1b'))
 if(!voce)throw Error('bocca BB')
 voce[0]=posto('BBMouth')
 pellicola('attore/7',f,f.assets.map(a=>{const r=minuscole.get('people/'+a.toLowerCase());if(r)immagine(r[0],r[1]);return r?.[0]}),f.entry)}
// i trentotto abitanti: nome|filmato|luoghi|amico e rivale|testi. Undici non hanno un volto nei dischi originali: i loro ritratti sono del prototipo
const abitanti=enh('residents.txt').trim().split('\n').map(r=>r.split('|'))
if(abitanti.length!==38)throw Error('abitanti')
abitanti.forEach(([,chiave],i)=>{
 if(chiave==='-')return
 const f=structuredClone(film['Amiga/PEOPLE/!'+chiave]),indice=n=>f.tracks.findIndex(t=>t[0].toLowerCase()===n.toLowerCase()),bocca=indice(chiave+'Mouth')
 if(bocca>=0){                                                   // la bocca ferma lascia il posto a quella che parla
  const voce=f.tracks[f.entry-f.assets.length][2].find(([id])=>['M1b','M1j','M1bi','M1e','M1h'].includes(f.tracks[id-f.assets.length]?.[0]))
  if(voce){
   voce[0]=f.assets.length+bocca
   const [,,x,,y]=f.tracks[bocca][2][0]
   if((x||y)&&x===voce[2]&&y===voce[4])voce[2]=voce[4]=0        // Biff: lo scarto è già scritto nella bocca, non va sommato due volte
  }
 }
 pellicola('abitante/'+i,f,f.assets.map(a=>{const r=minuscole.get('people/'+a.toLowerCase());if(r)immagine(r[0],r[1]);return r?.[0]}),f.entry)
})
{const foglio=png(fs.readFileSync(path.join(radice,'enhanced/cast037.png')))
 const parti=JSON.parse(/const parts=(\[[\s\S]*?\n\])/.exec(enh('atlas037.mjs'))[1])
 for(const [id,x0,y0,x1,y1,,,...segni] of parti){
  const w=x1-x0,h=y1-y0,tutti=[]
  for(let y=y0;y<y1;y++)for(let x=x0;x<x1;x++){const p=(y*foglio.width+x)*4;tutti.push(foglio.data[p+3]<128?null:[...foglio.data.subarray(p,p+3)])}
  const {palette,pixel}=riduci(tutti,47)
  aggiungi(1,'ritratto/'+id,u16(w),u16(h),u16(0),u16(0),u16(0),u32(0),u8(48),Buffer.from([0,0,0,...palette.flat()]),Buffer.from(pixel))
  aggiungi(10,'segni/'+id,...segni.map((v,k)=>u16(v-(k%2?y0:x0))))             // pupille e bocca, dentro il ritratto
 }}
function taglia041(){const s=enh('effects041.js');return s.slice(0,s.indexOf('function skyPaint041'))}
// le stanze a schermo pieno: sette case per le visite, le tre del turno di notte, Main Street dopo il coprifuoco. Centosessanta colori ciascuna.
// Per ingrandire si usa una curva morbida, per rimpicciolire la media dei pixel coperti
{const peso=t=>{t=Math.abs(t);return t<1?1.5*t**3-2.5*t*t+1:t<2?-.5*t**3+2.5*t*t-4*t+2:0}
 const presa=(n,scarto,fino,K)=>Array.from({length:n},(_,i)=>{
  if(K<1){const a=(i+scarto)/K,b=(i+scarto+1)/K,v=[];for(let k=Math.floor(a);k<Math.ceil(b)&&k<fino;k++)v.push([k,(Math.min(b,k+1)-Math.max(a,k))*K]);return v}
  const c=(i+scarto+.5)/K-.5,b=Math.floor(c);return [-1,0,1,2].map(d=>[Math.max(0,Math.min(fino-1,b+d)),peso(c-b-d)])})
 const schermo=(nome,foglio,ox,oy,W,H,cima)=>{
  const colonne=presa(960,0,W,960/W),file=presa(540,cima,H,960/W),tutti=[]
  for(let y=0;y<540;y++)for(let x=0;x<960;x++){
   const c=[0,0,0]
   for(const [v,q] of file[y])for(const [u,p] of colonne[x]){const i=((oy+v)*foglio.width+ox+u)*4;for(let j=0;j<3;j++)c[j]+=foglio.data[i+j]*p*q}
   tutti.push(c.map(v=>Math.max(0,Math.min(255,v))))
  }
  const {palette,pixel}=riduci(tutti,160,5)
  aggiungi(1,nome,u16(960),u16(540),u16(0),u16(0),u16(-1),u32(0),u8(160),Buffer.from(palette.flat()),Buffer.from(pixel.map(v=>v-1)))
 }
 const apri=f=>png(fs.readFileSync(path.join(radice,'enhanced',f)))
 {const f=apri('interiors037.png');for(let k=0;k<4;k++)schermo('interno/'+k,f,k%2*793,(k>>1)*496,793,496,45)}
 {const f=apri('interiors041.png');[[0,570],[572,1142],[1146,1717]].forEach(([a,b],k)=>schermo('interno/'+(4+k),f,0,a,916,b-a,45))}
 {const f=apri('interiors040.png');[[0,569],[571,1143],[1145,1717]].forEach(([a,b],k)=>schermo('turno/'+k,f,0,a,916,b-a,36))}
 schermo('strada',apri('mainstreet042.png'),0,0,1672,941,0)
 const diario=enh('diary037.txt').trim().split('\n').map(r=>r.split('|'))
 if(diario.length!==38)throw Error('diari')
 // chi abita dove: le tre case nuove tolgono qualche inquilino alle prime quattro
 const nuove=Function('diary037',taglia041()+';return roomId041')(diario)
 aggiungi(10,'case',...diario.map((_,i)=>u16(nuove(i))))}
// i trentotto oggetti delle piste, più la lente e la macchina fotografica: una sola tavolozza di novantacinque colori
{const foglio=png(fs.readFileSync(path.join(radice,'enhanced/items038.png'))),b=enh('build038.mjs')
 const righeO=JSON.parse(/const edges=(\[.*?\])/.exec(b)[1]),colonneO=JSON.parse(/\]=(\[\[0,241.*?\]\])\[row\]/.exec(b)[1]),figure=[]
 for(let i=0;i<40;i++){
  const r=i/5|0,ax=colonneO[r][i%5],bx=colonneO[r][i%5+1],ay=righeO[r],by=righeO[r+1],pieno=(x,y)=>foglio.data[(y*foglio.width+x)*4+3]>=128
  let x0=bx,x1=ax,y0=by,y1=ay
  for(let y=ay;y<by;y++)for(let x=ax;x<bx;x++)if(pieno(x,y)){x0=Math.min(x0,x);x1=Math.max(x1,x+1);y0=Math.min(y0,y);y1=Math.max(y1,y+1)}
  const tutti=[]
  for(let y=y0;y<y1;y++)for(let x=x0;x<x1;x++){const p=(y*foglio.width+x)*4;tutti.push(pieno(x,y)?[...foglio.data.subarray(p,p+3)]:null)}
  figure.push({w:x1-x0,h:y1-y0,tutti})
 }
 const {palette,pixel}=riduci(figure.flatMap(f=>f.tutti),95,7)
 let da=0
 figure.forEach(({w,h,tutti},i)=>{aggiungi(1,'oggetto/'+i,u16(w),u16(h),u16(0),u16(0),u16(0),u32(0),u8(96),Buffer.from([0,0,0,...palette.flat()]),Buffer.from(pixel.slice(da,da+tutti.length)));da+=tutti.length})}
{const f=film['Amiga/BIGANT/ANAN']
 pellicola('formica',f,f.assets.map(a=>{const r=atlante['BIGANT/'+a];if(r)immagine('BIGANT/'+a,r);return r&&'BIGANT/'+a}),f.assets.length+f.tracks.findIndex(t=>t[0]==='antunit'))}
for(const [k,s] of Object.entries(suoni)){
 const n=k.split('/').pop(), w=Buffer.from(s.data,'base64'), p=w.indexOf('data')
 if(messe.has('suono/'+n))continue
 messe.add('suono/'+n);aggiungi(3,'suono/'+n,u32(s.hz),w.subarray(p+8))
}
// orari[giorno][luogo] alle 9 e alle 15, -30000 se il luogo manca
aggiungi(4,'orari',...orari.flatMap(g=>Array.from({length:40},(_,l)=>Buffer.concat([u16(g[l]?.[9]??-30000),u16(g[l]?.[15]??-30000)]))))
aggiungi(5,'luoghi',...Array.from({length:40},(_,i)=>{const p=luoghi[i];return Buffer.concat([p?.bg??0,...(p?.rect??[0,0,0,0]),p?.start??0,p?.end??0].map(u16))}))
// le strade: minuti da un luogo all'altro
aggiungi(9,'strade',...JSON.parse(ric('journey.json')).flatMap(r=>r.map(u16)))
// il formicaio: sei labirinti, le tabelle dello sciame, tessere e figure
{const sotto=JSON.parse(ric('under.json')),sciame=JSON.parse(ric('swarm.json'))
 sotto.maps.forEach((m,i)=>aggiungi(6,'grotta/'+i,...m.points.map(u32),Buffer.from(m.ids,'base64'),Buffer.from(m.nav,'base64'),u16(sciame.holes[i].length),...sciame.holes[i].map(u16)))
 aggiungi(7,'sciame',Buffer.from(sciame.turn),Buffer.from(sciame.emergence))
 immagine('grotta/tessere',atlante['UNDER/tilz.pic'])
 for(const [k,v] of Object.entries(atlante)){const m=/^UNDER\/(UANT)(?: #(\d+))?$/.exec(k);if(m)immagine(m[1]+'/'+(m[2]||1),v)}}
// il duello al coltello: il filmato KFAN con le sue figure, e il terreno
{const f=film['Amiga/FIGHT/KFAN']
 pellicola('lame',f,f.assets.map(a=>{
  // le due teste sollevate nell'atlante hanno i colori guasti: al loro posto quella ferma, che ha la stessa misura
  const guasta={'HHU.win':'HH.win','OHU.win':'OH.win'}[a],r=guasta?{...atlante['FIGHT/'+guasta],ox:0,oy:0}:atlante['FIGHT/'+a]
  if(r)immagine('FIGHT/'+a,r);return r&&'FIGHT/'+a}),f.assets.length+f.tracks.findIndex(t=>t[0]==='HBobbing'))
 immagine('FIGHT/terra',atlante['FIGHT/fightback.pic'])}
// l'incendio: il filmato FIAN con le fiamme, la mano e Biff che lascia cadere la pietra. Della pietra piccola manca l'immagine: si usa l'altra
{const f=film['Amiga/FIRE/FIAN'],cerca=a=>minuscole.get('fire/'+a.toLowerCase())||minuscole.get('people/'+a.toLowerCase())
 pellicola('incendio',f,f.assets.map(a=>{
  if(a==='!B28')return 'fondo/28'
  const r=cerca(a==='GlowRockSml.win'?'GlowRock.win':a);if(r)immagine(r[0],r[1]);return r?.[0]}),f.assets.length+f.tracks.findIndex(t=>t[0]==='PunkPrelude'))}
// la valle dall'alto: carta 60x60, novantanove disegni di settore, tessere, biplano, formiche e camion
{const v=JSON.parse(ric('districts.json'))
 if(v.world.length!==3600||v.maps.length!==v.slots.length)throw Error('valle')
 aggiungi(8,'valle',Buffer.from(v.world),u16(v.slots.length),Buffer.from(v.slots),...v.maps.flatMap(m=>m.flatMap(c=>c.map(u16))))
 immagine('valle/tessere',atlante['WANI/tiles.pic'])
 for(const [k,s] of Object.entries(atlante)){const m=/^WANI\/(PLAN|ANTS|TCAN|TANK|JETS|DANT|SMOK|GREN|NEST|DUDE)(?: #(\d+))?$/.exec(k);if(m)immagine(m[1]+'/'+(m[2]||1),s)}}
// l'ospedale: le due piante intere e le tre figure. hospital.json elenca prima il piano 1, qui 0 è quello del risveglio (il secondo)
JSON.parse(ric('hospital.json')).reverse().forEach((m,i)=>{
 const d=Buffer.from(m.data,'base64'),px=Buffer.concat(Array.from({length:480},(_,y)=>d.subarray(y*m.w,y*m.w+768)))
 immagine('melville/'+i,{w:768,h:480,ox:0,oy:0,key:-1,mask:0,palette:atlante['HOSP/tiles.dat'].palette,data:px.toString('base64')})
})
// la sfida con Ice: abitacolo, montagne, l'auto azzurra in diciannove grandezze
for(const [k,v] of Object.entries(atlante)){const m=/^CHICK\/(\w+)(?: #(\d+))?$/.exec(k);if(m)immagine('ice/'+m[1]+(m[2]?'/'+m[2]:''),v)}
for(const [k,v] of Object.entries(atlante)){const m=/^HOSP\/(HERO|MDOC|MCST)(?: #(\d+))?$/.exec(k);if(m)immagine(m[1]+'/'+(m[2]||1),v)}
// La musica: gli spartiti e gli strumenti Aegis Sonix dell'Amiga, e i MIDI (per MT-32) della versione DOS
{const indice=leggi('analysis/resources.tsv').split('\n').map(r=>r.split('\t')).filter(r=>r[0]==='Amiga')
 const file=p=>fs.readFileSync(path.join(radice,'analysis/amiga/Desert1',p)),archivi={SCORES:file('SCORES'),INSTS:file('INSTS')}
 const pezzo=(a,nome)=>{const r=indice.find(q=>q[1]===a&&q[3].toLowerCase()===nome.toLowerCase());if(!r)throw Error(a+' '+nome);return archivi[a].subarray(+r[4],+r[4]+ +r[5])}
 // quale strumento va in quale casella dello spartito: la tabella è nell'eseguibile, un blocco per brano
 const d=fs.readFileSync(path.join(radice,'analysis/dshell.bin')),BASE=0x10000,TABELLA=0x3354e-BASE,PASSO=106
 const testo=a=>{let i=a-BASE,o='';while(d[i])o+=String.fromCharCode(d[i++]);return o.toLowerCase()}
 const strumenti=new Set()
 for(let b=0;b<17;b++){
  const q=TABELLA+b*PASSO,nome=testo(d.readUInt32BE(q)),quanti=d.readUInt16BE(q+4),parti=[u8(quanti)]
  if(!nome.endsWith('.tiny'))throw Error('tabella dei brani')
  for(let k=0;k<quanti;k++){
   const a=q+6+k*10,timbro=testo(d.readUInt32BE(a)),campione=testo(d.readUInt32BE(a+4))
   parti.push(u8(d.readUInt16BE(a+8)/4),str(timbro),str(campione))
   strumenti.add(timbro);if(campione!=='ft')strumenti.add(campione)
  }
  aggiungi(11,'brano/'+nome.slice(0,-5),...parti,pezzo('SCORES',nome))
 }
 for(const n of strumenti)aggiungi(11,'strumento/'+n,n.startsWith('o.')?file('sfx/'+n):pezzo('INSTS',n))
 aggiungi(11,'sonix/filtro',d.subarray(0x1fc4e-BASE,0x1fc4e-BASE+128))
 const dos=path.join(radice,'pre_assets/It Came From the Desert/desert'),lunghi={maintitl:'maintitle',overhead:'overhead2',windmusi:'windmusic'}
 for(const f of fs.readdirSync(dos).filter(f=>f.endsWith('.MID')).sort()){const n=f.slice(0,-4).toLowerCase();aggiungi(11,'midi/'+(lunghi[n]||n),fs.readFileSync(path.join(dos,f)))}
}
fs.writeFileSync(path.join(dest,'risorse.nuovo'),Buffer.concat([Buffer.from('SG57'),u32(pezzi.length),...pezzi]));fs.renameSync(path.join(dest,'risorse.nuovo'),path.join(dest,'risorse.bin'))

// Testi: si valutano le tabelle del JavaScript invece di ricopiarle.
const ui=enh('campaign-ui.js'), taglia=(s,a,b)=>s.slice(s.indexOf(a),b?s.indexOf(b,s.indexOf(a)):undefined)
const tab=Function('placeTable',`let it=true;const serial=true,T=(a,b)=>it?a:b,namesCast=['Dusty','Louie','Ken','Biff','Wells']
 ${taglia(ui,'function site(','const endings')}
 ${taglia(ui,'const endings','function request')}
 ${taglia(ui,'function request','function lineOf')}
 ${taglia(ui,'function lineOf','function note')}
 function shift(s){return s.d} function chapter(s){return s.a}
 ${enh('dialogue.js').split('function pair')[0]}
 ${enh('director.js').split('function interruption')[0]}
 return {chapters,endings,scripts,reels,area,objective,site,lineOf,request,lingua:v=>it=v}`)(luoghi)
const righe=[]
const metti=(k,a,b)=>{for(const s of [a,b])if(typeof s!=='string'||!s||/[\t\n]/.test(s))throw Error('testo '+k);righe.push([k,a,b].join('\t'))}
const due=(k,f)=>{tab.lingua(true);const a=f();tab.lingua(false);metti(k,a,f())}
tab.chapters.forEach((c,i)=>{metti(`cap.${i}.t`,c[0],c[1]);metti(`cap.${i}.x`,c[2],c[3])})
tab.endings.forEach((c,i)=>{metti(`fine.${i}.t`,c[0],c[1]);metti(`fine.${i}.x`,c[2],c[3])})
tab.reels.forEach(([,...r],i)=>['t','x','a','b','ra','rb'].forEach((k,j)=>metti(`bobina.${i}.${k}`,...r[j])))
tab.scripts.forEach((f,i)=>{
 metti(`filo.${i}.t`,...f.title);metti(`filo.${i}.ask`,...f.ask)
 for(const k of ['path','return','close','result','credit'])f[k].forEach((v,j)=>metti(`filo.${i}.${k}.${j}`,...v))
})
for(let i=0;i<3;i++){due('area.'+i,()=>tab.area(i));due('prova.'+i,()=>tab.objective(i))}
for(const i in luoghi)due('luogo.'+i,()=>tab.site(i))
for(let j=0;j<5;j++)for(let a=0;a<3;a++)due(`chiede.${j}.${a}`,()=>/[«“](.*)[»”]/.exec(tab.request({d:{contact:j,deadline:21},a,mask:0,trust:[0,0,0,0,0],hour:9}))[1])
for(let j=0;j<5;j++)due('aiuto.'+j,()=>/ · (.*?) (Fiducia|Trust) 1$/.exec(tab.lineOf([0,9,'aid',j,1]))[1])
// Ice: che cosa succede dopo la sfida, dai testi originali
{const voci=leggi('analysis/i18n/catalog.tsv').split('\n').map(l=>l.split('\t'))
 ;[['sterza','The tires on Ice'],['frena','I hit the brakes']].forEach(([k,p])=>{const [,en,it]=voci.find(([,e])=>e?.startsWith(p)&&e.includes('Drive-In'));metti('sfida.'+k,it,en)})}
// il duello: Ice prima e dopo, dai testi originali. L'italiano della sfida è rifatto: quello di bozza non si capiva
{const storia=JSON.parse(ric('story.json')).Amiga,ramo=(id,i)=>storia.find(o=>o.id===id).branches[i].lines.join(' ').replace(/^ICE · \^ -52 |^Ice · /i,'').replace(/\s+/g,' ').trim()
 const [invito,lama]=ramo('*39',1).split(/ (?=Ice drew)/)
 metti('lama.invito','«E così hai avuto il fegato di farti vedere, segaossa. Ragazzi, fatemi spazio. Questo qui lo riduco a un groviera.»','“'+invito.replaceAll('"','')+'”')
 metti('lama.estrae','Ice tira fuori il serramanico. Ormai è tardi per tornare indietro.',lama)
 metti('lama.ritiro','«Bravo, braccine secche. Lo sapevo che te la facevi sotto. Ci rivediamo...»','“'+ramo('8-39A',3)+'”')
 const [,en,it]=leggi('analysis/i18n/catalog.tsv').split('\n').map(l=>l.split('\t')).find(([,e])=>e?.startsWith('So you got lucky, I slipped'))
 metti('lama.vinta','«'+it+'»','“'+en+'”')}
// l'incendio: come comincia Biff
{const battuta=(f,id,j)=>JSON.parse(leggi('analysis/'+f)).Amiga.find(o=>o.id===id).branches[j].lines[0].replace(/^BTB · (?:\^ >4 )?/,'')
 ;[['12-24A',2],['15-24A',5]].forEach(([id,j],i)=>metti('fuoco.biff.'+i,'«'+battuta('i18n/story.it.json',id,j)+'»','“'+battuta('research/story.json',id,j)+'”'))}
// il biplano: Louie offre l'aereo, e com'è andato l'atterraggio
{const voci=leggi('analysis/i18n/catalog.tsv').split('\n').map(l=>l.split('\t'))
 const cerca=p=>{const v=voci.find(([,e])=>e?.startsWith(p));if(!v)throw Error('volo '+p);return [v[2],v[1]]}
 ;['L:Oui, oui Doc, we have plane','L:Zer iss always','L:I can still put'].forEach((p,i)=>{const [it,en]=cerca(p).map(s=>s.replace(/^L:/,''));metti('volo.louie.'+i,'«'+it+'»','“'+en+'”')})
 metti('volo.perso',...cerca('I guess my flying skills'));metti('volo.riuscito',...cerca('My flying skills were improving'))}
// il fronte di sabbia: quando il carro cede
{const [,en,it]=leggi('analysis/i18n/catalog.tsv').split('\n').map(l=>l.split('\t')).find(([,e])=>e?.startsWith('Tha tank shuddered'))
 metti('fronte.perso',it,en.replace(/^Tha /,'The '))}
// la figlia di Nettuno: le scene dei giorni 5, 6 e 7. Sull'Amiga l'insulto di chi fugge è troncato: si usa quello del DOS
{const voci=f=>JSON.parse(leggi('analysis/'+f)),it=voci('i18n/story.it.json').Amiga,storia=voci('research/story.json')
 const pulito=(v,id,b,r)=>{const [tipo,p]=v.find(o=>o.id===id).branches[b].raw[r];return [tipo,p.at(-1).replace(/^\^ (?:(?:-|>)?\d+ )+/,'').replace(/\s+/g,' ').trim()]}
 for(const [k,id,b,r] of [['invito','11-24A',2,0],['sede.0','11-27A',0,0],['sede.1','11-27A',0,1],['sede.2','11-27A',0,2],['sede.3','11-27A',0,3],['sede.4','11-27A',0,4],['capanno','11-27A',1,0],
  ['sceriffo','10-32A',0,0],['bob.0','10-27A',1,0],['bob.1','10-27A',1,1],['fuga.0','10-27A',2,0],['fuga.1','10-27A',2,1],['vinta','10-27A',3,0],['persa','10-27A',4,0],
  ['cava','9-20A',1,0],['casa.0','9-24A',0,0],['casa.1','9-24A',0,1],['casa.2','9-24A',1,0],['casa.3','9-24A',1,1]]){
  const [t,a]=pulito(it,id,b,r),[,e]=pulito(id==='10-27A'&&b===2?storia.DOS:storia.Amiga,id,b,r)
  if(/[\^>]/.test(a+e))throw Error('codici '+k)
  metti('nettuno.'+k,t==='d'?'«'+a+'»':a,t==='d'?'“'+e.replaceAll('"','')+'”':e.replace(/"([^"]*)"/g,'“$1”'))
 }}
// la scheda *30: che cosa dice Judy al risveglio, secondo la causa del ricovero
{const rami=f=>JSON.parse(leggi('analysis/'+f)).Amiga.find(o=>o.id==='*30').branches.map(b=>b.lines),it=rami('i18n/story.it.json'),en=rami('research/story.json')
 const unisci=(r,a,b)=>r.map(s=>s.startsWith('N · ')?a+s.slice(4)+b:s).join(' ').replace(/\s+/g,' ')
 it.forEach((r,i)=>{if(r.length)metti('ricovero.'+i,unisci(r,'«','»'),unisci(en[i],'“','”'))})}
// la valle libera: le trentasei emergenze e i lavori scritti per il prototipo, le quindici giornate di Dusty e le taniche di Elmer dai testi originali
{const k=enh('kbug-ui.js'),storie=Function(taglia(k,'const kbugStories','const kbugWork')+';return kbugStories')()
 storie.forEach((s,i)=>metti('kbug.'+i,...s))
 const l=Function(taglia(enh('valley.js'),'const valleyJobs','function valleyTime')+';return valleyJobs')()
 for(const i in l)metti('lavoro.'+i,l[i][0],l[i][1])
 const voci=f=>JSON.parse(leggi('analysis/'+f)).Amiga,it=voci('i18n/story.it.json'),en=voci('research/story.json')
 const dusty=(f,g)=>f.find(o=>o.id===(15-g)+'-28A').branches[0].raw.filter(([t])=>t==='d').map(([,p])=>p.at(-1)).join(' ').replace(/\s+/g,' ').trim()
 for(let g=0;g<15;g++)metti('radio.'+g,'«'+dusty(it,g).replaceAll('«','“').replaceAll('»','”')+'»','“'+dusty(en,g).replaceAll('"','')+'”')
 const elmer=(f,g)=>f.find(o=>o.id===(16-g)+'-31A').branches[1].raw[0][1].at(-1).replace(/^\^\s*>51\s*/,'')
 for(const g of Object.keys(JSON.parse(ric('fuel.json'))))metti('elmer.'+g,'«'+elmer(it,g)+'»','“'+elmer(en,g)+'”')}
// gli abitanti: progetto, chiacchiera, segreto, progetto finito, risposta dopo un aiuto, biglietto
{const risposte=enh('town-replies.txt').trim().split('\n').map(r=>r.split('|')),lettere=enh('town-letters.txt').trim().split('\n').map(r=>r.split('|'))
 abitanti.forEach(([nome,,,,...t],i)=>{metti(`gente.${i}.nome`,nome,nome);t.push(...risposte[i],...lettere[i]);if(t.length!==12)throw Error('abitante '+i);for(let k=0;k<6;k++)metti(`gente.${i}.${k}`,t[2*k],t[2*k+1])})}
// i tre nastri contesi e le chiamate che ne nascono
{const f=Function(`let it=true;const T=(a,b)=>it?a:b;${taglia(enh('secrets.js'),'function caseStory','function caseLog')}
  ${taglia(enh('echoes.js'),'function echoCall','function echoStory')}${taglia(enh('echoes.js'),'function echoItem','function echoShaft')}
  return {caseStory,echoCall,echoItem,lingua:v=>it=v}`)()
 const coppia=(k,g)=>{f.lingua(true);const a=g();f.lingua(false);metti(k,a,g())}
 for(let k=0;k<3;k++){
  ;['t','x','a','b'].forEach((c,j)=>coppia(`nastro.${k}.${c}`,()=>f.caseStory({kind:k})[j]))
  for(const v of [0,1]){coppia(`nastro.${k}.prova.${v}`,()=>f.caseStory({kind:k})[4][v]);coppia(`nastro.${k}.bene.${v}`,()=>f.caseStory({kind:k})[5][v]);coppia(`eco.${k}.${v}`,()=>f.echoCall({kind:k,end:{ok:!v}}))}
  coppia(`nastro.${k}.male`,()=>f.caseStory({kind:k})[6]);coppia(`eco.${k}.cosa`,()=>f.echoItem({kind:k}))
 }}
// le piste personali, gli oggetti, gli incendi di quartiere e le due versioni di ogni notizia
{const coppie=f=>enh(f).trim().split('\n').map(r=>r.split('|')),oggetti=coppie('keepsakes034.txt'),dopo=coppie('voices035.txt')
 if(oggetti.length!==38||dopo.length!==38)throw Error('piste')
 for(let i=0;i<38;i++){metti(`gente.${i}.6`,...oggetti[i]);metti(`gente.${i}.7`,...dopo[i])}
 const v=enh('lives034.js'),trame=Function(taglia(v,'const threads034','function number034')+leggi('enhanced/leads035.js')+';return threads034')()
 if(trame.length!==16)throw Error('trame '+trame.length)
 trame.forEach((t,k)=>{metti(`trama.${k}.0`,t[0],t[1]);metti(`trama.${k}.1`,t[2],t[3])})
 Function(enh('dispatch035.js').split('function schedule035')[0]+';return rooms035')().forEach((r,k)=>{metti(`sala.${k}.t`,...r.title);metti(`sala.${k}.x`,...r.call)})
 const altre=[['build038.mjs','leak038'],['build038.mjs','pressure038'],['build039.mjs','record039'],['build040.mjs','honour040'],['build040.mjs','print040'],['build042.mjs','snoop042'],['build042.mjs','press042']].map(([f,k])=>Function('return '+new RegExp(k+':(\\[.*?\\])[,\\n`]').exec(enh(f))[1])())
 enh('diary037.txt').trim().split('\n').forEach((r,i)=>metti(`gente.${i}.8`,...r.split('|').slice(1)))
 Object.values(Function(taglia(enh('memory036.js'),'const reports036','function')+';return reports036')()).concat(altre).forEach((r,k)=>{metti(`fama.${k}.0`,r[1],r[2]);metti(`fama.${k}.2`,r[3],r[4])})}
// il turno di notte: nome, oggetto, che cosa dice, com'è finita, il rimorso di chi resta, il segreto del rivale
{const s=enh('voices040.js'),terne=[...s.matchAll(/T\((\[(?:'[^']*',?)+\]),(\[(?:'[^']*',?)+\])\)/g)].map(m=>[1,2].map(k=>Function('return '+m[k])()))
 if(terne.length!==6||terne.some(t=>t.some(v=>v.length!==3)))throw Error('turno di notte '+terne.length)
 const nomi=Function('return '+/names040=(\[.*?\])/.exec(s)[1])()
 nomi.forEach((n,k)=>{metti(`turno.${k}.nome`,n,n);['cosa','voce','salvo','perso','rimorso','segreto'].forEach((c,j)=>metti(`turno.${k}.${c}`,terne[j][0][k],terne[j][1][k]))})}
// la revisione: refusi del 1989, grafia americana, un paio di traduzioni sbagliate
for(const l of leggi('engine/strumenti/correzioni.tsv').split('\n')){
 if(!l||l[0]==='#')continue
 const [k,lingua,da,a]=l.split('\t'),i=righe.findIndex(r=>r.startsWith(k+'\t')),r=righe[i]?.split('\t'),j=lingua==='it'?1:2
 if(!r||!a||r[j].split(da).length!==2)throw Error('correzione '+l)
 r[j]=r[j].replace(da,()=>a);righe[i]=r.join('\t')
}
righe.forEach((r,i)=>{const [k,it,en]=r.split('\t');righe[i]=[k,it,en.replaceAll("'",'’')].join('\t')})
fs.writeFileSync(path.join(dest,'testi.tsv'),righe.join('\n')+'\n')
console.log(`${pezzi.length} risorse, ${righe.length} testi`)
