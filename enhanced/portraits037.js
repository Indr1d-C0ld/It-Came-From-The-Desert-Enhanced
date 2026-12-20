function actor037(ctx,i,t){
 const a=cast037[i]
 if(!a)return
 if(!a.sprite){
  const c=document.createElement('canvas');c.width=a.w;c.height=a.h
  const g=c.getContext('2d'),im=g.createImageData(a.w,a.h),bytes=atob(a.data)
  for(let j=0;j<bytes.length;j++){
   const v=bytes.charCodeAt(j)
   if(v)im.data.set([...a.palette[v],255],4*j)
  }
  g.putImageData(im,0,0);a.sprite=c
 }
 const x=a.x,y=200-a.h
 ctx.drawImage(a.sprite,x,y)
 const [lx,ly,rx,ry,mx,my]=a.marks
 // Sparse cels, with colors sampled from this character's own face.
 const tick=t+(i*19)%53
 const blink=t>0&&(tick%79<2||tick%137===12)
 if(blink)for(const [u,v] of [[lx,ly],[rx,ry]]){
  ctx.drawImage(a.sprite,u-3,v+2,7,1,x+u-3,y+v-1,7,2)
  ctx.drawImage(a.sprite,u-3,v-3,7,1,x+u-3,y+v+1,7,1)
 }
 const syllable=[0,1,1,2,1,0,0,1,0,1,1,0,0,0,0,0,0,0,0]
 const gap=t?syllable[tick%syllable.length]:0
 if(gap){
  ctx.drawImage(a.sprite,mx-5,my+1,11,3,x+mx-5,y+my+gap+1,11,3)
  const [r,g,b]=a.palette[1]
  ctx.fillStyle='rgb('+r+','+g+','+b+')'
  for(let dx=-2-gap;dx<=2+gap;dx++){
   const slope=Math.round(dx*(ry-ly)/(rx-lx))
   ctx.fillRect(x+mx+dx,y+my+slope,1,Math.abs(dx)<3?gap+1:1)
  }
  if(gap===2)ctx.drawImage(a.sprite,lx-1,ly+3,4,1,x+mx-2,y+my,4,1)
 }
}
