import {indexed} from "./indexed.mjs"
// Compile the artist's sheet directly to indexed sprites on the game's pixel grid.
import fs from 'node:fs'
import {createRequire} from 'node:module'
const require=createRequire(import.meta.url)
const {PNG}=require('pngjs')
const sheet=PNG.sync.read(fs.readFileSync('cast037.png'))
// resident, cell left/top/right/bottom, scene anchor, height, pupils, lip seam
const parts=[
 [8,40,7,315,358,146,153,196,77,230,85,209,115],
 [14,400,5,699,358,160,161,540,69,574,81,556,101],
 [15,746,7,1065,358,162,150,878,86,914,77,901,119],
 [16,8,364,348,719,155,158,201,423,235,429,211,456],
 [28,359,364,722,719,148,158,550,414,582,425,558,448],
 [29,727,364,1084,719,164,154,913,419,947,427,922,455],
 [30,26,724,312,1081,162,154,189,784,224,791,206,820],
 [34,319,724,705,1081,163,150,533,788,566,797,538,827],
 [35,727,724,1083,1081,152,156,905,792,941,799,916,829],
 [36,5,1087,353,1446,161,160,179,1158,214,1150,210,1180],
 [37,358,1087,692,1446,161,155,526,1168,558,1178,531,1209]
]
export const portraits={}
for(const [id,x0,y0,x1,y1,center,h,...pins] of parts){
 const scale=(y1-y0)/h,w=Math.round((x1-x0)/scale)
 const samples=[]
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const rgb=[0,0,0];let alpha=0
  for(let dy=0;dy<4;dy++)for(let dx=0;dx<4;dx++){
   const u=x0+Math.floor((x+(dx+.5)/4)*scale),v=y0+Math.floor((y+(dy+.5)/4)*scale)
   const p=(u+sheet.width*v)*4,a=sheet.data[p+3]/255
   alpha+=a
   for(let c=0;c<3;c++)rgb[c]+=a*sheet.data[p+c]
  }
  samples.push(alpha<8?null:rgb.map(v=>Math.max(0,Math.min(255,Math.round(v/alpha)))))
 }
 portraits[id]={...indexed(samples),x:center-Math.floor(w/2),w,h,marks:pins.map((n,k)=>Math.floor((n-(k%2?y0:x0))/scale))}
}
const rooms=PNG.sync.read(fs.readFileSync('interiors037.png'))
export const interiors=Array.from({length:4},(_,k)=>{
 const pixels=[]
 for(let y=0;y<200;y++)for(let x=0;x<320;x++){
  const rgb=[0,0,0]
  for(let dy=0;dy<3;dy++)for(let dx=0;dx<3;dx++){
   const u=(k%2)*793+Math.floor((x+(dx+.5)/3)*793/320)
   const v=(k>>1)*496+Math.floor((y+(dy+.5)/3)*496/200)
   for(let c=0;c<3;c++)rgb[c]+=rooms.data[4*(v*rooms.width+u)+c]
  }
  pixels.push(rgb.map(v=>Math.round(v/9)))
 }
 return indexed(pixels)
})
