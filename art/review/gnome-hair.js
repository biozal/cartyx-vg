// Front-view landmarks in the 256px gnome tiles. Shared by the cast book
// and the offline Monk study. Keep the painted head at its original size.
;(()=>{
 // Near temple and far hairline, then the peak of the ear rim and
 // its attachment to the cheek. Last six entries are Profiles I–VI.
 const heads={
  male:[
   [99,163,65,90,91],[100,162,67,92,94],[102,163,73,95,95],
   [98,161,63,87,90],[104,166,73,90,98],[99,163,67,90,94],
   [97,158,64,90,91],[96,158,60,90,89],[98,162,65,90,92],
   [85,153,46,90,80],[95,151,65,88,92],[87,153,52,86,80],
   [88,150,53,84,85],[93,152,54,77,90],[87,149,52,84,83]],
  female:[
   [97,162,68,91,95],[96,160,67,93,96],[99,162,73,95,96],
   [97,162,68,90,95],[98,163,67,92,96],[96,159,66,93,94],
   [100,165,68,89,98],[97,161,68,89,95],[100,164,70,91,98],
   [80,143,49,90,80],[80,143,49,88,80],[84,143,41,87,90],
   [77,141,42,86,74],[87,147,59,83,91],[82,145,48,87,85]]
 }
 // Upper outline of glasses, straps and lenses that sit above the hair.
 const goggles=[[73,93],[87,76],[98,69],[112,50],[118,47],[180,47]]
 const monocle=[[70,91],[79,85],[79,74],[89,68],[99,71],[111,65],[139,60],[143,55],[150,56],[162,71],[180,71]]
 // Extra clearance for low fringes, indexed by the creator's haircut ID.
 const lift={male:{1:10,4:5,5:5,10:9,13:9,18:-5,22:5},female:{0:10,10:8,13:2,16:7}}
 // Detached fragments in the margins of the source tiles. Coordinates
 // stay in hair space so the same cutouts follow each fitted hairstyle.
 const omit={
  male:{21:[[109,175,24,36]]},
  female:{3:[[120,174,15,18],[170,96,40,80]],6:[[0,210,256,20]],
   16:[[140,171,36,30]],17:[[0,0,78,51],[170,0,44,51]],20:[[0,0,256,28]]}
 }
 function fit(sex,face,style){
  const [temple,brow,peak,top,root]=heads[sex][face]
  // The shared hair tiles register at x=112 on the near side, x=185
  // on the far side. Draw the lining and the locks in the same space.
  const width=Math.round(256*(brow-temple)/73)
  const left=temple-Math.round(112*width/256)
  const up=(face>=9?22:18)+(lift[sex][style]??0)
  const rim=[[0,top],[peak,top],[root-9,top+3],[root,top+7],[root+2,top+12]]
  const eyewear=face===2?goggles:sex==='male'&&face===7?monocle:
   sex==='female'&&face===5?[[91,98],[112,98],[119,88],[180,88]]:null
  // One hard edge per column keeps the ear in front of side locks. Only
  // restore opaque head pixels so long hair still shows behind the ear.
  const edge=new Uint16Array(256).fill(256),end=new Uint16Array(256)
  function trace(path,bottom){
   for(let i=1;i<path.length;i++){
    const [x0,y0]=path[i-1],[x1,y1]=path[i]
    for(let x=x0;x<x1;x++){
     edge[x]=Math.min(edge[x],Math.round(y0+(y1-y0)*(x-x0)/(x1-x0)))
     end[x]=Math.max(end[x],bottom)
    }
   }
  }
  trace(rim,144)
  if(eyewear)trace(eyewear,sex==='female'&&face===5?116:102)
  trace([[brow-22,78],[210,78]],160)
  return {left,up,width,edge,end,omit:omit[sex][style]??[]}
 }
 // The reverse view shares one skull per body. Trim neighboring locks
 // from the gutter and keep the bands that join the two hanging braids.
 function rear(sex,style){
  const [start,stop]=sex==='male'?(style===18?[60,184]:[26,184]):
   ({6:[26,150],17:[45,184],20:[38,184]}[style]??[26,184])
  return {start,stop,bands:sex==='female'&&style===2?[[100,155,14,10],[145,155,14,10]]:[]}
 }
 globalThis.GnomeHair={fit,rear}
})()
