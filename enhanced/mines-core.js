function minePlan(seed){
 let x=Math.imul(seed+1957,0x9e3779b1)>>>0
 x=Math.imul(x^(x>>>16),0x85ebca6b)>>>0
 const a=1+x%14,b=a^(1<<((x>>>8)%4))
 const marks=n=>[8,4,2,1].map(bit=>n&bit?'—':'·').join(' ')
 return {codes:[marks(a),marks(b)],target:2+((x>>>16)&1)}
}
function mineOutcome(seed,backup,id){
 const {target}=minePlan(seed)
 return {target,id,saved:id===422||id-418===target,guard:backup&&id!==422}
}
