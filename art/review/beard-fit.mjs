// Landmarks on the bald portraits in build-harbor's 256px tiles, measured
// from (62,38). Each entry is the center of the upper lip, front edge of
// the visible ear, far cheek and the rise of the lip toward the far cheek.
// Keep the order from People/male/heads.json.
export const landmarks={
 human:[
  [96,90,40,108,2],[96,86,35,110,2],[97,91,42,109,4],
  [97,91,40,111,2],[96,90,41,108,2],[96,91,43,110,1],
  [96,89,40,110,3],[98,90,38,109,2],[96,92,41,108,4]],
 dwarf:[
  [96,88,34,111,4],[95,89,33,111,3],[91,86,29,108,0],
  [97,87,35,112,3],[96,87,37,111,4],[95,87,35,111,3],
  [94,84,30,111,5],[92,87,35,110,4],[95,87,35,111,2]],
 elf:[
  [96,90,39,107,3],[94,92,42,105,3],[95,90,40,108,2],
  [94,90,40,107,2],[95,91,39,108,2],[96,90,40,109,3],
  [95,91,40,107,3],[95,90,40,107,4],[96,90,39,108,1]],
 gnome:[
  [90,91,31,102,2],[90,94,34,101,3],[90,94,34,102,3],
  [91,91,29,104,4],[90,93,37,103,4],[89,94,33,102,2],
  [87,90,31,99,0],[83,93,30,97,3],[88,93,31,102,2]],
 halfling:[
  [95,91,38,108,3],[95,91,39,109,3],[96,92,36,108,3],
  [93,86,38,108,0],[96,90,37,108,3],[94,90,36,107,0],
  [94,84,30,111,3],[96,90,39,110,2],[94,92,39,108,3]],
 goliath:[
  [95,87,33,111,3],[95,88,34,110,3],[95,89,38,110,4],
  [96,89,35,110,4],[96,88,35,110,3],[94,89,35,109,4],
  [94,85,33,110,2],[95,88,34,111,3],[96,89,34,110,4]],
 orc:[
  [94,84,32,110,3],[95,88,37,110,3],[94,85,37,110,2],
  [94,88,37,111,2],[93,81,33,110,2],[94,86,35,110,3],
  [94,88,36,110,3],[94,85,33,110,4],[94,86,37,111,3]],
 tiefling:[
  [96,91,39,108,1],[95,88,37,109,3],[95,91,39,108,3],
  [95,91,37,107,2],[94,91,40,106,1],[94,91,40,106,3],
  [95,90,37,107,2],[95,92,40,107,1],[96,91,40,109,2]]
}

// Each of the three sheets has a slightly different model. The first
// two columns mark the lip on that head. The third marks the parting
// between braids or center of the lower beard when visible.
const sockets=[
 [97,87],[97,87],[97,87],[97,87],[97,87],[97,87],[98,87],[99,87],
 [99,87],[97,87],[98,87],[97,87],[98,87],[98,87],[97,87],[97,87],
 [99,91],[98,91],[98,91],[98,91],[97,91],[97,91],[97,91],[98,91],
 [98,91],[97,91],[97,91],[98,91],[98,91],[98,91],[98,91],[98,91],
 [97,90,98],[97,90,88],[97,90,85],[97,90,87],[97,90,93],[97,90,85],[97,90,91],[97,90,92],
 [97,90,81],[97,90,87],[97,90,84],[97,90,83],[97,90,81],[97,90,81],[97,90,83],[97,90,83]
]
const limit=n=>Math.min(1,Math.max(0,n))
const mix=(a,b,t)=>a+(b-a)*t
const ease=n=>{const t=limit(n);return t*t*(3-2*t)}
// Fit each accessory to its own portrait before it reaches the game.
// A turned face shows a longer near cheek, a short far cheek and a lip
// which rises toward the far side. The braid part follows the chin. Its
// loose length falls vertically, so the tips do not shear with the jaw.
export function fitBeards(source,kind,blank,portraits=landmarks[kind],review=false){
 const width=160,height=168
 const atlas=blank(width*18,height*8*Math.ceil(portraits.length/3))
 for(const [face,[lip,yLip,ear,far,rise]] of portraits.entries()){
  const pageX=face%3*6,pageY=Math.floor(face/3)*8
  const n=kind==='dwarf'?48:40
  for(let id=0;id<n;id++){
   const [center,mouth,part=center]=review&&id===45?[97,90,94]:review&&id===47?[97,90,91]:sockets[id]
   const a=source.data,d=atlas.data
   const srcX=id%6*256+62,srcY=Math.floor(id/6)*256+38
   const dstX=(pageX+id%6)*width,dstY=(pageY+Math.floor(id/6))*height
   // Shave the distant side back toward the jaw. Allow the curl of a
   // moustache to project past that edge.
   const cheek=(lip-ear)/(center-41)
   const near=Math.max(.89,Math.min(1.19,cheek))
   const distant=Math.max(.68,Math.min(1,(far-lip)/(id<18?17:16)))
   for(let j=0;j<height;j++){
    const y=j+51
    const lower=ease((y-yLip-7)/39),neck=ease((y-yLip-1)/31)
    const split=mix(center,part,lower)
    const chin=mix(lip,lip-2,lower)
    const broad=mix(near,1.03,lower)
    for(let x=0;x<width;x++){
     const dx=x-chin,back=dx<0
     const t=back?ease((-dx-12)/32):0
     const sx=split+dx/(back?mix(1.01,broad,t):mix(distant,.74,lower))
     const offset=(rise-2)*Math.max(-.8,Math.min(.48,dx/32))+Math.max(0,dx)*.10
     // A high muzzle lifts the mustache without moving the sideburns
     // above the ears.
     const riseAtEar=Math.max(0,mouth-yLip-5)*t*(1-neck)
     const sy=y+mix(mouth-yLip,0,neck)+offset*(1-lower)+t*2*(1-neck)-riseAtEar
     const u=Math.round(sx)+srcX,v=Math.round(sy)+srcY
     if(u<srcX-62||u>=srcX+194||v<srcY-38||v>=srcY+218)continue
     const k=(v*source.width+u)*4
     if(!a[k+3])continue
     const target=((dstY+j)*atlas.width+dstX+x)*4
     const shade=1-.15*ease(dx/18)*(1-lower*.5)
     d[target]=Math.round(a[k]*shade);d[target+1]=Math.round(a[k+1]*shade)
     d[target+2]=Math.round(a[k+2]*shade);d[target+3]=255
    }
   }
  }
 }
 return atlas
}
