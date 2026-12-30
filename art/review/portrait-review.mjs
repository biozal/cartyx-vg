import {foregroundHorns,reverseHorns} from './horn-masks.mjs'
// The review build extends the previous catalogs without moving saved IDs.
import {readFileSync,writeFileSync} from 'node:fs'
import {PNG} from 'pngjs'
import {fitBeards,landmarks} from './beard-fit.mjs'

const profiles=['Profile I','Profile II','Profile III','Profile IV','Profile V','Profile VI']
export const cuts={male:profiles,female:profiles}
const get=(dir,key)=>PNG.sync.read(readFileSync(new URL(key+'.png',dir)))
const offset=(sheet,x,y)=>(y*sheet.width+x)*4
const pad=(n,lo,hi)=>Math.max(lo,Math.min(hi,n))

// A front hair tile only contains the locks in front of the brow and ears.
// Register a second, shadowed layer between those locks and the rear skull.
// Draw it *under* the face so the ear and forehead retain their silhouette.
function lining(locks,rear,blank,sex){
 const out=blank(locks.width,locks.height)
 for(let cell=0;cell<24;cell++){
  const u=cell%6*256,v=Math.floor(cell/6)*256
  const pixel=(x,y)=>offset(locks,u+x,v+y)
  // Expose the shaved crown of the tonsure.
  for(let y=sex==='male'&&cell===18?79:48;y<159;y++){
   // Borrow depth and direction from the actual reverse view of this
   // cut. A curved nape joins the hairline behind the ear.
   const breadth=55*Math.sqrt(Math.max(0,1-((y-103)/55)**2))
   const left=Math.round(139-breadth),right=Math.round(139+breadth*.73)
   let start=left
   // Short cuts taper under the ear. Join their inner edge all the
   // way to the nape, even on the most hollow-cheeked profiles.
   for(let x=left;x>=55;x--)
    if(locks.data[pixel(x,y)+3]){start=x;break}
   for(let x=start;x<right;x++){
    const k=pixel(x,y)
    const sample=pixel(Math.round(85+(x-74)*.63),Math.round(50+(y-48)*.65))
    if(locks.data[k+3])continue
    // Some rear sprites have painted skin inside a part. Sample only
    // shadowed hair when the back layer will be visible under the ear.
    const valid=rear.data[sample+3]&&rear.data[sample+2]>rear.data[sample]+4
    const factor=.84-.28*pad((y-95)/60,0,1)
    for(let c=0;c<3;c++){
     out.data[k+c]=Math.round((valid?rear.data[sample+c]:[49,51,78][c])*factor)
    }
    out.data[k+3]=255
   }
  }
 }
 return out
}

// Each new face has its own upper lip, near ear, far cheek and smile slope.
// Coordinates share the original beard-fit.mjs system.
export const added={
 human:[[95,92,55,104,3],[91,80,31,108,3],[88,70,31,108,1],[94,87,43,108,4],[97,79,39,110,3],[94,91,39,104,4]],
 dwarf:[[91,80,31,109,3],[89,81,32,109,1],[94,78,30,110,3],[91,88,33,105,4],[87,77,23,108,3],[92,80,25,109,3]],
 elf:[[96,85,49,105,2],[99,84,48,107,2],[95,82,48,105,4],[97,82,48,107,1],[96,78,44,108,3],[90,94,49,100,3]],
 gnome:[[76,89,22,94,-2],[78,91,34,90,3],[83,80,20,101,2],[76,88,25,90,3],[77,84,29,89,3],[80,77,23,96,2]],
 halfling:[[98,85,38,110,3],[96,90,40,107,2],[94,82,43,109,2],[96,88,38,109,2],[92,80,29,108,1],[93,92,37,104,2]],
 goliath:[[96,81,35,109,2],[101,83,54,109,3],[100,82,42,110,3],[94,80,39,108,1],[94,84,26,106,3],[97,89,43,106,3]],
 orc:[[94,84,28,110,2],[90,80,34,110,0],[97,91,41,106,3],[94,88,41,104,3],[96,84,34,111,3],[95,82,35,111,1]],
 tiefling:[[94,87,43,102,3],[89,78,30,107,4],[86,74,36,108,2],[93,83,39,107,3],[93,76,34,109,0],[90,93,40,104,3]]
}
export function newFaces(ctx,kind){
 const {dir,blank,cells,draw,square}=ctx
 const old=get(dir,'base-'+kind),base=blank(1536,1280)
 old.data.copy(base.data)
 const source=['human','tiefling'].includes(kind)?'sculpts':'people'
 const parts=cells('v2/'+source+'-'+kind,4,3)
 parts.forEach((p,i)=>{
  const n=Math.floor(i/4)*2+i%2
  const index=(3+Math.floor(n/3))*6+(i%4<2?0:3)+n%3
  const tile=square(index,6,256)
  // Crop only below the jaw. A few sheets include a narrow neck stub.
  if(kind!=='dragonborn'){
   const chin=ctx.box(p.pic,ctx.rect(p.x+Math.floor(p.w*.70),p.y,Math.ceil(p.w*.30),p.h))
   p={...p,h:Math.min(p.h,chin.y+chin.h-p.y+1)}
  }
  const height=kind==='tiefling'?[140,124,136,120,113,116,119,120,136,116,132,119][i]:110
  const scale=height/p.h
  const edge=kind==='dragonborn'?128+.50*p.w*scale:175
  draw(base,p,tile.x+edge-p.w*scale,tile.y+158-height,scale,null,tile)
 })
 return base
}
function simpleBeards(ctx){
 const {dir,cells,draw,square,ink}=ctx
 const src=get(dir,'beards')
 const parts=cells('v2/plain-beards',2,1)
 for(const [side,id] of [45,47].entries()){
  const tile=square(id,6,256),part=parts[side]
  for(let i=0;i<256;i++)src.data.fill(0,offset(src,tile.x,tile.y+i),offset(src,tile.x+256,tile.y+i))
  const scale=115/part.w
  draw(src,part,tile.x+77,tile.y+48,scale,ink,tile)
 }
 return src
}
export function buildPortraits(ctx){
 const {dir,blank,save,kinds,styles}=ctx
 for(const sex of ['male','female']){
  const locks=get(dir,'hair-'+sex)
  // Two stray tufts from the long cut above cross the short cut's gutter.
  if(sex==='female'){
   for(let y=0;y<49;y++)locks.data.fill(0,offset(locks,1280,512+y),offset(locks,1536,512+y))
   for(let y=0;y<31;y++)locks.data.fill(0,offset(locks,256,768+y),offset(locks,512,768+y))
  }
  save('hair-'+sex,locks)
  const back=get(dir,'back-'+sex)
  save('lining-'+sex,lining(locks,back,blank,sex))
  for(let k=0;k<back.data.length;k+=4){
   if(!ctx.ink(back.data[k],back.data[k+1],back.data[k+2]))back.data[k+3]=0
  }
  save('rear-'+sex,back)
 }
 for(const kind of kinds){
  const base=newFaces(ctx,kind)
  save('base-'+kind,base)
  if(kind==='tiefling')save('horns',foregroundHorns(base,blank))
 }
 save('reverse-horns',reverseHorns(ctx))
 const beards=simpleBeards(ctx)
 const options=styles.slice()
 options[45]='Swept point'
 options[47]='Short twists'
 save('beards',beards)
 save('jaw-dwarf',fitBeards(beards,'dwarf',blank,landmarks.dwarf,true))
 for(const kind of Object.keys(added)){
  save('extra-'+kind,fitBeards(beards,kind,blank,added[kind],true))
 }
 const catalog={beards:options,male:cuts.male,female:cuts.female}
 writeFileSync(new URL('review-styles.json',ctx.output),JSON.stringify(catalog,null,2)+'\n')
}
