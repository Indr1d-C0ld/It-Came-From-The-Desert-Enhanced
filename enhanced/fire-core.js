function randomFire(s,n){
 s.cursor=(s.cursor+56)%57
 const j=(s.cursor+7)%57
 s.words[j]=(s.words[j]+s.words[s.cursor])&65535
 return s.words[j]%n
}
function ignition(seed,opening=false,targets=4){
 const s={seed,words:words.slice(),cursor:0,levels:[5,0,0,0,0,0,0,0],ages:Array(8).fill(rules.wait[0]),clock:40,heat:5,done:0,jets:[],shots:0}
 for(let i=0;i<seed;i++)randomFire(s,1)
 if(!opening)for(let i=0;i<2000&&s.levels.filter(Boolean).length<targets;i++)burn(s)
 return s
}
function burn(s){
 if(s.done)return
 if(s.clock--===0){
  s.clock=4+randomFire(s,16)
  if(!randomFire(s,4))for(let j=0;j<10;j++){
   const k=randomFire(s,8)
   if(!s.levels[k]){s.levels[k]=1;break}
  }
 }
 s.heat=0
 for(let i=0;i<8;i++){
  const h=s.levels[i]
  if(!h)continue
  s.heat+=h
  if(s.ages[i]--===0){
   s.levels[i]=Math.min(h+1,rules.cap[i])
   s.ages[i]=rules.wait[s.levels[i]]
  }
 }
 if(!s.heat)s.done=110
 if(s.heat>=20)s.done=111
}
function reaches(i,x,y){
 return Math.abs(x-rules.x[i])<8&&Math.abs(y-rules.y[i]-64)<8
}
function douse(s,x,y){
 for(let i=0;i<8;i++)if(s.levels[i]&&reaches(i,x,y))s.levels[i]--
}
function jet(s,i,x=rules.x[i],y=rules.y[i]+64){
 if(s.done||s.jets.length>=5||(i>=0&&!s.levels[i]))return false
 randomFire(s,1)
 if(i<0)i=rules.x.findIndex((_,k)=>reaches(k,x,y))
 s.jets.push({i,x,y,age:0});s.shots++
 return true
}
function updateFire(s){
 if(s.done)return
 for(const j of s.jets)if(++j.age===12)douse(s,j.x,j.y)
 s.jets=s.jets.filter(j=>j.age<12)
 burn(s)
}
