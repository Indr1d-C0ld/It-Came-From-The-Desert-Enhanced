const vectors=[[0,-12],[12,0],[0,12],[-12,0]]
const frames=[0,0,28,0,16,20,24,0,4,8,12]
function detect(a,p,blocked=false){
 if(a.lock){a.tx=p.x-15;a.ty=p.y-15}
 else if(!blocked&&Math.abs(a.x-p.x)<160&&Math.abs(a.y-p.y)<100)a.lock=true
}
function contact(x,y,other,old){
 if(Math.abs(x-other.x)>=30||Math.abs(y-other.y)>=30)return 0
 return (Math.abs(old.x-other.x)<30?2:0)|(Math.abs(old.y-other.y)<30?1:0)
}
function pursuit(a,others){
 const dx=a.x<a.tx?1:a.x-3>a.tx?-1:0,dy=a.y<a.ty?1:a.y-3>a.ty?-1:0
 const speed=dx&&dy?2:3
 const x=a.x+dx*speed,y=a.y+dy*speed
 let mask=0
 for(const b of others)if(b!==a)mask|=contact(x,y,b,a)
 if(!(mask&1))a.x=x
 if(!(mask&2))a.y=y
 if(dx||dy)a.frame=frames[(dx===1?1:dx===-1?2:0)+(dy===1?4:dy===-1?8:0)]
}
function escapeRun(seed,region=seed%3){
 let r=seed
 function roll(n){r=(Math.imul(r,1664525)+1013904223)>>>0;return Math.floor(r*n/4294967296)}
 const sector=[[5,6,7,8],[14,15,17,18],[31,32,33,34]][region][roll(4)]
 const y=28+12*roll(13),friend={x:268,y:28+12*roll(13)}
 const ants=[0,1,2,3].map(i=>{
  const x=93+roll(116),y=5+42*i
  return {x,y,tx:x,ty:y,frame:28,lock:false}
 })
 return {seed,region,sector,home:{x:28,y},hero:{x:28,y},friend,ants,turn:0,carrying:false,flares:2,life:3,done:0}
}
function antPose(a,turn){return a.frame+[0,1,2,1][turn%4]}
function overlap(a,p,turn){
 const [w,h]=sizes[antPose(a,turn)]
 return p.x>a.x+4&&p.x<a.x+w&&p.y>a.y+4&&p.y<a.y+h
}
function moveHero(s,id){
 if(s.done||!Number.isInteger(id)||id<0||id>4)return false
 const p=s.hero
 if(id===4){
  if(!s.flares)return false
  s.flares--;s.lure={...p,left:9}
 }else{
  const x=p.x+vectors[id][0],y=p.y+vectors[id][1]
  if(x<28||x>292||y<28||y>172)return false
  p.x=x;p.y=y;s.dir=id
 }
 s.turn++
 if(p.x===s.friend.x&&p.y===s.friend.y)s.carrying=true
 if(s.carrying&&p.x===s.home.x&&p.y===s.home.y){s.done=100;return true}
 let struck=false
 for(let k=0;k<2;k++)for(const a of s.ants){
  detect(a,s.lure||p)
  pursuit(a,s.ants)
  if(overlap(a,p,s.turn))struck=true
 }
 if(s.lure&&!--s.lure.left)s.lure=null
 if(s.safe)s.safe--
 else if(struck){s.life--;s.safe=4}
 if(!s.life||s.turn>=80)s.done=101
 return true
}
