// dshell 184e4 and 1b97c. Division of signed words truncates toward zero.
function step(x,v,d,lo,hi){
 if(d>0)v+=x<hi?2:-Math.trunc(v/4)-1
 else if(d<0)v+=x>lo?-2:-Math.trunc(v/4)+1
 else if(v)v-=Math.trunc(v/4)+Math.sign(v)
 v=Math.max(-8,Math.min(8,v))
 return [x+v,v]
}
