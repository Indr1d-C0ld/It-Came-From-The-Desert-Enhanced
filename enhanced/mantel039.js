// The same framed print appears behind the speaker and on the inspection view.
function mantel039(s,i,img){
 const [x,y,w,h]=[[166,2,38,33],[129,21,49,30],[2,15,51,44],[101,23,58,51]][+diary037[i][0]]
 const links=circleLinks037(s,i).filter(l=>l.k!==2)
 const j=links.length?links[townRoll({seed:s.seed,day:0},i,781)%links.length].j:residents[i].friend
 const c=document.createElement('canvas');c.width=320;c.height=200
 const g=c.getContext('2d');g.imageSmoothingEnabled=false;g.putImageData(img,0,0)
 const colors=['#1b111a','#603226','#d59856','#754127','#3e1d23','#dbb584']
 const tint=townRoll({seed:s.seed,day:0},i,782)%3
 if(tint===1)colors[2]='#be6041'
 if(tint===2)colors[2]='#849183'
 colors.forEach((v,k)=>{g.fillStyle=v;g.fillRect(x+k,y+k,w-2*k,h-2*k)})
 g.drawImage(photo038(residents[j].sites[0],j),18,0,124,100,x+6,y+6,w-12,h-12)
 g.fillStyle='#45132938';g.fillRect(x+6,y+6,w-12,h-12)
 img.data.set(g.getImageData(0,0,320,200).data)
 return {x,y,w,h,j}
}
