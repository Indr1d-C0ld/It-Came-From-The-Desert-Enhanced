function cityOpen(s){
 return !s.phase&&!s.decree&&!admitted(s)&&!active(s)&&!interruption(s)
}
function fileReports(s){
 const files=s.files??=[false,false,false,false]
 const before=files.filter(Boolean).length
 for(const [day,,key,id] of s.events){
  if(day!==s.day-1)continue
  if(key==='shot'||key==='front'&&id===80){
   if(files[0])files[2]=true
   else files[0]=true
  }
  if(key==='flight'&&id===90)files[1]=true
 }
 if(s.neptune?.path===411&&s.day>=5)files[2]=true
 if(s.wreckTape)files[1]=true
 if(s.recheck||s.lab?.ready&&s.lab.slide===labCase(s).match)files[3]=true
 const n=files.filter(Boolean).length
 if(n>before)event(s,'files',n)
}
function cityOrders(s){
 if(!cityOpen(s)||s.hour!==15||!s.files)return []
 const n=s.files.filter(Boolean).length
 if(n===4)return [140,141,142,143].filter((id,i)=>(i===3?s.ammo:s.blocks[i])<4)
 if(n>=2&&!s.files[3]&&!s.recheck&&s.ammo&&s.day>=6&&s.day<14)return [144]
 return []
}
function cityResult(s,id){
 s.place=34
 if(id===144){s.recheck=true;s.ammo--;event(s,'city',id);return}
 s.decree=id
 const i=id-140,amount=4-(i===3?s.ammo:s.blocks[i])
 if(i===3)s.ammo=4
 else s.blocks[i]=4
 event(s,'city',id,amount)
}
function cityLog(id,amount){
 if(id===144)return T('Seconda perizia del calco. Una carica spesa. Referto domani.','Cast reexamined. One charge spent. Report tomorrow.')
 return T('Decreto • ','Decree • ')+(id===143?T('Cariche','Charges'):area(id-140))+' +'+amount
}
function cityPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('I pieni poteri','Full Authority')
 if(s.phase===3&&s.decree){
  const p=document.createElement('p')
  p.textContent=T('Il sindaco ha lasciato le chiavi sul tavolo. Il decreto porta la tua firma.','The mayor left the keys on the desk. Your signature is on the decree.')
  $('#line').append(p)
 }
 if(!aiming&&cityOpen(s)){
  const n=s.files?.filter(Boolean).length||0
  button(T('Dossier del sindaco','Mayor’s file'),n+'/4 • '+T('Udienza alle 15','Hearing at 15:00'),openCity,true)
  if(n===4&&s.hour===15)$('nav').prepend($('nav').lastChild)
 }
}
function openCity(){
 if(aiming||portal.open||!cityOpen(state))return
 const cfg={it,sound,moving,files:state.files||[false,false,false,false],hour:state.hour,day:state.day+1,orders:cityOrders(state),recheck:!!state.recheck,values:[...state.blocks,state.ammo]}
 const f=document.createElement('iframe')
 f.title=T('Municipio','Town Hall')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=cityPage.replace('<script>',()=>'<script>window.cityConfig='+JSON.stringify(cfg)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closeCity=(source,id,language,audio)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!cityOpen(state)||id&&!cityOrders(state).includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio
 if(id)act(id);else draw()
}
