function railChoices(s){
 if(s.phase||active(s)||admitted(s)||interruption(s))return []
 const q=s.rail
 if(s.day===11&&(!q||q.red&&q.left))return [430,431,432,433]
 if(s.day===12&&q&&!q.red&&!q.cargo)return [434,435]
 return []
}
function railResult(s,id){
 const q=s.rail??=railStart(s.seed,!!s.mine?.saved)
 if(id<434){
  railPull(q,id-430);s.place=16
  if(!q.red||!q.left)event(s,'rail',q.red?0:1)
  return
 }
 s.place=2;q.cargo=id
 const i=s.blocks.indexOf(Math.min(...s.blocks))
 const n=Math.min(2,4-(id===434?s.blocks[i]:s.ammo))
 if(id===434)s.blocks[i]+=n
 else s.ammo+=n
 event(s,'rail',id,n)
}
function railLog(id,n){
 if(id===0)return T('La volta ha ceduto. Il treno è rimasto sepolto.','The roof caved in. The train is buried.')
 if(id===1)return T('Binari liberi. Ritira il carico alla M-2 il giorno 13.','Tracks clear. Collect the cargo at M-2 on day 13.')
 return (id===434?T('Traversine alle barricate +','Barricade timbers +'):T('Cariche dalla M-2 +','Charges from M-2 +'))+n
}
function railPanel(s,button){
 if(!secret(s))document.title=$('h1').textContent=T('L’ultimo convoglio','The Last Train')
 if(aiming||!railChoices(s).length)return
 button(s.day===11?T('Segnali in galleria','Tunnel signals'):T('Ritira il carico','Collect cargo'),s.day===11?T('Scambi • 0 ore','Switches • 0 hours'):T('M-2 • 0 ore','M-2 • 0 hours'),openRail,true)
 $('nav').prepend($('nav').lastChild)
}
function openRail(){
 if(aiming||portal.open||!railChoices(state).length)return
 const config={it,sound,moving,seed:state.seed,q:state.rail||railStart(state.seed,!!state.mine?.saved),cargo:state.day===12,room:[4-Math.min(...state.blocks),4-state.ammo]}
 const f=document.createElement('iframe')
 f.title=T('Galleria della M-2','M-2 tunnel')
 f.style.cssText='width:100%;height:100%;display:block;border:0'
 f.srcdoc=railPage.replace('<script>',()=>'<script>window.railConfig='+JSON.stringify(config)+';')
 portal.replaceChildren(f);portal.showModal();f.focus()
}
window.closeRail=(source,ids,language,audio,motion)=>{
 if(!portal.open||source!==portal.firstChild.contentWindow||!Array.isArray(ids)||ids.length>4)return
 const copy=structuredClone(state)
 for(const id of ids)if(!railChoices(copy).includes(id)||!decide(copy,id))return
 if(ids.length&&railChoices(copy).length)return
 portal.close();portal.replaceChildren()
 it=language;sound=audio;moving=motion;state=copy;draw()
}
