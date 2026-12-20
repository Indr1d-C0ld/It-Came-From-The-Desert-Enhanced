// Each coil drives a different group of signals. The four masks are independent over GF(2).
const railMasks=[3,6,12,7]
function railStart(seed,help){
 const x=Math.imul(seed+1957,0x9e3779b1)>>>0
 const solution=[3,5,6,7,9,10,11,12,13,14][(x>>>8)%10]
 const order=[0,1,2,3]
 let r=x
 for(let i=3;i>0;i--){const j=r%(i+1);[order[i],order[j]]=[order[j],order[i]];r=r>>>4}
 const masks=order.map(i=>railMasks[i])
 const red=masks.reduce((n,m,i)=>solution&(1<<i)?n^m:n,0)
 return {red,masks,left:help?4:3,help,moves:[]}
}
function railPull(q,i){
 if(!q.red||!q.left||!Number.isInteger(i)||i<0||i>3)return false
 q.red^=q.masks[i];q.left--;q.moves.push(i)
 return true
}
function railHint(q){
 for(let bits=1;bits<16;bits++){
  if(q.masks.reduce((n,m,i)=>bits&(1<<i)?n^m:n,q.red)===0)return Math.log2(bits&-bits)
 }
 return -1
}
