function mineBackup(s){return !!s.neptune?.found||s.files?.filter(Boolean).length>=2}
function mineChoices(s){
 if(s.day!==8||s.hour!==15||s.phase||s.mine||active(s)||admitted(s)||interruption(s))return []
 return mineBackup(s)?[420,421,422]:[420,421]
}
function mineResult(s,id){
 const m=s.mine=mineOutcome(s.seed,mineBackup(s),id)
 s.place=id===422?12:id-418
 event(s,'mine',m.saved,m.target,m.guard)
}
function mineReport(s){
 if(s.day!==9||!s.mine?.saved)return
 const i=s.blocks.indexOf(Math.min(...s.blocks))
 if(s.blocks[i]<4){s.blocks[i]++;event(s,'repair',i)}
 event(s,'mine',2,s.mine.target)
}
function mineLog(saved,target,guard){
 if(saved===2)return T('Alba. I minatori della M-','Dawn. The miners from M-')+target+T(' sono al lavoro sulle barricate.',' are working on the barricades.')
 return (saved?T('Minatori in salvo alla M-','Miners rescued at M-'):T('Troppo tardi. Il segnale veniva dalla M-','Too late. The signal came from M-'))+target+(guard?T('. Quindici vice in città, danni −1 stasera.','. Fifteen deputies in town, damage −1 tonight.') : '.')
}
function minePanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('Quindici distintivi','Fifteen Badges')
 if(!aiming&&mineChoices(s).length){
  button(T('SOS dalle miniere','Mine distress call'),T('Impianto minerario • 0 ore','Ore plant • 0 hours'),openMine,true)
  $('nav').prepend($('nav').lastChild)
 }
 if(s.phase===3&&s.mine?.saved){
  const p=document.createElement('p')
  p.textContent=T('Nei titoli di coda, un minatore batte quattro colpi sulla rotaia. Dalle profondità del pozzo qualcuno risponde.','Over the credits a miner taps four beats on the rail. Deep in the shaft, something answers.')
  $('#line').append(p)
 }
}
function openMine(){
 if(aiming||portal.open||!mineChoices(state).length)return
 const config={it,sound,moving,seed:state.seed,backup:mineBackup(state),jackie:!!state.neptune?.found}
 const f=document.createElement('iframe')
 f.title=T('SOS dalle miniere','Mine distress call')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=minePage.replace('<script>',()=>'<script>window.mineConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closeMine=(source,id,language,audio,motion)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||id&&!mineChoices(state).includes(id))return
 portal.close();portal.replaceChildren()
 it=language;sound=audio;moving=motion
 if(id)act(id);else draw()
}
