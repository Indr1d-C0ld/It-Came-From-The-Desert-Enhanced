export function indexed(samples,bits=7){
 // Allocate more entries to frequently used and high-contrast color ranges.
 const points=samples.filter(Boolean)
 let boxes=[points]
 for(let step=0;step<bits;step++)boxes=boxes.flatMap(box=>{
  const span=[0,1,2].map(c=>{
   let min=255,max=0
   for(const p of box){min=Math.min(p[c],min);max=Math.max(p[c],max)}
   return (max-min)*[1,1.2,.9][c]
  })
  const axis=span.indexOf(Math.max(...span))
  box.sort((a,b)=>a[axis]-b[axis])
  return [box.slice(0,box.length>>1),box.slice(box.length>>1)]
 })
 const palette=[[0,0,0],...boxes.map((b,k)=>{
  for(const p of b)p.index=k+(bits<8?1:0)
  return [0,1,2].map(c=>Math.round(b.reduce((sum,p)=>sum+p[c],0)/b.length))
 })]
 const data=Buffer.from(samples.map(p=>p?.index||0)).toString('base64')
 return {data,palette:bits===8?palette.slice(1):palette}
}
