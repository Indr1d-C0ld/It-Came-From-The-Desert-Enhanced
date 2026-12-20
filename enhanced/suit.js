// Original north-facing suit with a four-frame stride.
const suit=[
'...............',
'......ddd...5..',
'.....d777d..6..',
'....d7cc77d.5..',
'....d88888d.8..',
'..881899981888.',
'.8cbb1aaa1bc86.',
'.8bba87778bb86.',
'.89aa899988988.',
'..888bcbc888...',
'....89aba98....',
'....8a999a8....',
'.....88888.....',
'...............',
'...............']
function explorer(cx,cy,s){
 const dx=[0,-1,0,1][s.dir],dy=[1,0,-1,0][s.dir]
 function stamp(x,y,c){dot(cx+x*dy+y*dx,cy-x*dx+y*dy,1,1,c)}
 const stride=s.moving?[0,1,0,-1][(s.frames>>1)%4]:0
 for(const sign of [-1,1])for(let y=3;y<=6+sign*stride;y++)for(let x=1;x<4;x++)stamp(sign*x,y,y===6+sign*stride?8:x===2?10:9)
 for(let y=0;y<suit.length;y++)for(let x=0;x<15;x++){
  const c=suit[y][x]
  if(c!=='.')stamp(x-7,y-7,parseInt(c,16))
 }
}
