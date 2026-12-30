// Close-cut styles use the skin as their support. Reuse the painted
// bristles in the beard atlas, but leave the original model's chin,
// lip shadow and silhouette behind. Coordinates are in 256px head space.
import {portraitAnchor,humanMale} from './portrait-anchors.mjs'
import {landmarks} from './beard-fit.mjs'
import {added} from './portrait-review.mjs'

// Corrections to the large-beard lip anchor, then clear space below the
// nose, spans to the near and far corners and the fall at the near corner.
// Measured on the bare faces. The last six are Profiles I–VI.
const sockets={
 human:[
  [0,-1,9,18,9,3],[0,-1,8,20,10,3],[0,-1,9,18,10,3],
  [0,-1,9,18,10,3],[0,-1,9,18,9,2],[0,-1,9,17,9,2],
  [0,-2,9,18,10,3],[0,-2,9,18,9,2],[0,-1,9,18,9,2],
  [2,-1,8,13,6,2],[1,-1,9,19,10,4],[2,-2,7,21,14,1],
  [1,-1,8,18,11,4],[0,-3,7,17,10,4],[-1,-3,9,17,8,4]],
 elf:[
  [0,-1,9,18,9,3],[0,-2,9,17,9,3],[0,-1,10,17,9,2],
  [0,-2,9,17,9,3],[0,-2,9,17,9,2],[0,-2,9,17,9,2],
  [0,-2,9,17,8,3],[0,-2,9,17,9,2],[0,-2,9,16,9,2],
  [1,-2,7,12,6,2],[0,-3,7,14,7,3],[1,-1,8,14,7,3],
  [0,-2,7,13,8,1],[1,-2,8,13,7,2],[1,-1,8,12,6,1]],
 dwarf:[
  [0,-2,7,18,10,4],[0,-2,7,18,10,4],[0,-2,7,22,12,1],
  [0,-2,7,18,10,3],[0,-2,7,18,10,3],[0,-2,7,18,10,3],
  [0,-2,7,20,11,3],[0,-2,8,18,11,3],[0,-2,8,18,10,2],
  [1,-2,8,19,12,4],[0,-1,6,21,13,0],[0,-2,8,16,10,4],
  [0,-1,7,17,10,3],[1,-2,8,20,12,4],[0,-2,7,20,12,5]],
 halfling:[
  [0,-1,8,17,10,2],[0,-1,8,17,10,2],[0,-1,8,16,9,2],
  [0,-1,8,18,10,0],[0,-1,8,16,9,2],[0,-1,8,17,9,0],
  [0,-2,8,19,11,2],[0,-2,8,17,10,1],[0,-2,8,14,9,2],
  [0,-3,7,17,10,4],[0,-2,8,17,9,3],[0,-1,8,16,11,2],
  [0,-1,8,17,10,3],[0,-1,7,21,12,0],[0,-1,8,17,9,3]],
 gnome:[
  [0,-1,8,19,10,2],[0,-1,8,19,9,2],[1,-1,8,18,9,2],
  [0,-2,7,21,10,5],[0,-2,7,18,10,4],[0,-1,7,18,10,2],
  [0,-1,7,21,9,-1],[0,-1,8,18,10,2],[0,-1,8,18,10,2],
  [0,-1,7,23,11,-2],[1,-1,8,14,7,2],[0,-1,8,23,12,4],
  [2,-1,7,18,9,1],[1,-1,8,17,9,2],[1,-1,8,20,10,2]],
 orc:[
  [0,-2,8,11,9,2],[0,-2,8,10,9,2],[0,-2,8,10,9,2],
  [0,-2,8,10,9,3],[0,-2,8,9,9,2],[0,-3,7,10,9,2],
  [0,-2,8,10,9,2],[0,-2,8,10,9,3],[0,-3,7,8,9,2],
  [0,-2,9,14,10,2],[0,-2,8,11,11,0],[0,-2,6,11,6,2],
  [0,-2,7,9,7,2],[0,-2,8,17,9,4],[0,-2,8,14,10,3]],
 goliath:[
  [0,-2,9,17,11,3],[0,-2,9,17,11,3],[0,-2,9,17,10,3],
  [0,-2,9,16,10,3],[0,-2,9,16,10,3],[0,-2,9,16,10,2],
  [0,-3,8,16,12,3],[0,-2,8,14,10,2],[0,-2,9,16,10,2],
  [0,-3,8,17,11,4],[0,-2,7,13,7,4],[0,-2,8,13,8,3],
  [0,-3,7,18,10,4],[0,-2,8,17,10,4],[0,-2,7,11,8,3]],
 tiefling:[
  [0,-1,9,17,9,2],[0,-2,9,17,9,3],[0,-1,9,17,9,2],
  [0,-1,9,17,9,2],[0,-1,9,15,9,2],[-10,-1,8,16,9,2],
  [0,-1,9,17,9,2],[0,-1,9,17,9,2],[0,-1,9,17,9,2],
  [0,-1,8,12,6,3],[2,-2,8,20,11,4],[1,-1,8,20,13,0],
  [2,2,7,17,9,3],[1,-3,7,19,11,4],[1,-3,8,12,8,4]]
}
const clamp=x=>Math.min(1,Math.max(0,x))
function edge(points,x){
 for(let i=1;i<points.length;i++){
  const [a,b]=points[i-1],[c,d]=points[i]
  if(x<=c)return b+(d-b)*clamp((x-a)/(c-a))
 }
 return points.at(-1)[1]
}
export function trimFit(kind,f){
 const [mx,my,e]=f<9?landmarks[kind][f]:added[kind][f-9]
 const [dx,dy,gap,near,far,fall]=sockets[kind][f]
 const {jaw}=portraitAnchor(kind,'male',Object.keys(humanMale)[f],f)
 return {lip:62+mx+dx,y:38+my+dy,ear:62+e,gap,near,far,fall,jaw}
}
// Atlas columns follow Designer stubble, Toothbrush and Pyramid.
// Each 112 x 72 crop starts at (70,88) and pivots around (58,70).
export function shortBeards(kind,heads,beards,blank){
 const out=blank(3*112,15*72)
 for(let f=0;f<15;f++){
  const {lip,y,ear,gap,near,far,fall,jaw}=trimFit(kind,f)
  // Static seed in face space keeps individual bristles stationary.
  let seed=lip*256+y+f
  const grain=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)>>>16)/65536
  const skin=(u,v)=>4*((Math.floor(f/3)*256+v)*heads.width+f%3*256+u)
  const a=heads.data
  const put=(column,x,v,value,alpha)=>{
   if(alpha<5)return
   const k=4*((f*72+v-88)*out.width+column*112+x-70)
   out.data.set([value*.62,value*.76,value*1.2,Math.round(alpha)],k)
  }
  for(let x=ear;x<179;x++){
   const dx=x-lip,t=dx/(dx<0?near:far),side=Math.abs(t)
   const smile=y+(dx<0?fall:Math.max(1,fall*.45))*Math.pow(Math.min(1,side),1.6)
   const floor=edge(jaw,x)
   for(let v=Math.max(89,y-21);v<floor-1;v++){
    const k=skin(x,v)
    if(!a[k+3]||!a[k+7]||!a[k-1]||!a[k+heads.width*4+3])continue
    const light=(a[k]+2*a[k+1]+a[k+2])/4
    // The tusks stand in front of the upper lip.
    const tusk=kind==='orc'&&(dx>far||dx< -near&&dx> -near-11)
    if(tusk&&v<y+6&&v>y-13)continue
    const up=smile-v
    const fade=clamp((x-ear)/5)*clamp((floor-v-1)/4)
    const beardTop=y-20+28*clamp((x-ear)/(lip-ear-11))
    const fringe=clamp((v-beardTop)/6)*clamp((v-smile-5+Math.max(0,side-.8)*20)/4)
    const upper=clamp((1-side)*5)*clamp(up)*clamp(gap-up-2*side)
    const coverage=Math.max(fringe,upper)*fade
    if(coverage){
     // Sample the original stippling at native scale. Tint the skin
     // underneath and retain the jaw's own shadows and highlights.
     const sample=4*((114+Math.floor(grain()*24))*beards.width+107+Math.floor(grain()*17))
     const hair=beards.data[sample+3]&&beards.data[sample+2]>50&&grain()<.7
     const strength=hair?114+beards.data[sample+2]*.36:49+grain()*35
     put(0,x,v,Math.max(26,Math.min(94,light*.44)),coverage*strength)
    }
    if(side>=1||up<0||up>gap+2)continue
    // The flat brush is foreshortened on the far side. Pyramid fans
    // out to both corners, following the smile along its entire base.
    for(const col of [1,2]){
     const brush=col===1
     const half=brush?Math.min(dx<0?7:5,Math.round((near+far)*.23)):dx<0?near:far
     const u=Math.abs(dx)/half
     const height=brush?gap-1.4*u*u:gap*(1-Math.pow(u,1.4))
     const h=brush?y-v:up
     if(u>=1||h<0||h>height)continue
     const sx=brush?159+Math.floor(dx/half*8):160+Math.floor(dx/half*(dx<0?17:10))
     const sy=brush?122-Math.round(6*h/gap):122+Math.round(5*u-6*h/gap)
     const src=4*(((brush?256:512)+sy)*beards.width+(brush?768:0)+sx)
     const shade=beards.data[src+3]?beards.data[src+2]:65
     const rim=Math.min(h,height-h,half-Math.abs(dx))
     const glint=clamp(1-Math.abs(.58-h/height)*2.3)
     const value=shade*.85+glint*(sx%3===1?23:9)
     put(col,x,v,Math.max(28,Math.min(145,value))*(dx>0?.85:1),rim<.8?126+grain()*100:244)
    }
   }
  }
 }
 return out
}
