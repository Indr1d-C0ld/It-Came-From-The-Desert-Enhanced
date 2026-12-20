function bout(seed,ice=true){
 const group=ice?2:Math.floor(seed/3)%4
 return {seed,ice,group,track:group*3+seed%3,index:0,round:0,health:[9,9],energy:3,done:0,log:[],opening:false}
}
function intent(s){return s.opening?0:rules.patterns[s.track][s.index]}
function canPlay(s,m){return !s.done&&[0,1,2,3,4,5].includes(m)&&(m<4||s.energy>=(m===4?2:1))}
function exchange(s,m){
 if(!canPlay(s,m))return null
 const foe=intent(s),pair=rules.contacts[m*10+foe]
 // Evaluate earlier contacts first, using a neutral tick for the later attack.
 const early=m===5&&foe===4
 const [lost,dealt]=early?rules.contacts[50]:pair
 const avoided=(foe===4&&(m===1||m===3))||(foe===5&&m===2)
 const blocked=(m===4&&(foe===1||foe===3))||(m===5&&foe===2)
 s.energy=m<4?Math.min(3,s.energy+(avoided?2:1)):s.energy-(m===4?2:1)
 s.health[0]=Math.max(0,s.health[0]-lost);s.health[1]=Math.max(0,s.health[1]-dealt)
 s.round++;s.log.push(m)
 if(!s.opening&&++s.index>=rules.patterns[s.track].length){
  s.track=3*s.group+(s.track+1+((s.seed+s.round)%2))%3;s.index=0
 }
 s.opening=avoided
 if(!s.health[0]||!s.health[1]||s.round>=18)s.done=s.health[0]>s.health[1]?1:s.health[0]<s.health[1]?-1:2
 return {m,foe,lost,dealt,avoided,blocked,contact:lost?rules.points[foe]:dealt?rules.points[m]:Math.max(rules.points[m],rules.points[foe],2)}
}
