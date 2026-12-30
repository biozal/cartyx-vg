// The body owns the neck. Heads are individually registered at the top
// of that neck, behind the jaw, including when mirrored. Measurements in
// this file are in the 64px head drawing, before any display scaling.
//
// Each row follows one actor through the closed, speaking, frontal, nod
// and profile drawings. X is the axis under the skull (between the ears),
// marked by hand in the unregistered tiles. It is deliberately independent
// of the width of the jaw, hair outline, earring, hat brim and beard.
const napes={
 crew:[
  [31,31,32,31,32],[33,33,34,32,33],[32,32,32,32,34],
  [32,32,32,31,35],[34,33,32,33,35],[33,33,32,32,33],
  [33,33,32,30,34],[31,31,32,31,34],[31,31,32,31,35],
  [34,33,35,33,36],[32,33,32,32,34],[32,33,32,32,35],
  [36,36,32,34,38],[36,35,36,35,38],[33,33,32,33,36],
  [32,32,33,32,35],[34,34,32,33,36],[36,36,33,34,38]
 ],
 men:[
  [32,32,32,31,35],[31,31,32,31,33],[33,33,32,32,34],[30,30,32,31,32],
  [33,33,32,32,36],[32,32,32,32,33],[30,30,32,31,31],[34,34,32,34,37],
  [34,34,32,34,37],[31,31,32,32,33],[32,32,33,32,34],[31,31,32,31,34],
  [32,32,32,31,35],[30,30,32,31,31],[32,32,32,32,36],[32,32,32,32,34],
  [34,34,34,33,37],[32,32,32,32,34],[33,33,32,33,36],[32,32,32,32,35]
 ],
 women:[
  [34,34,32,33,36],[34,34,32,33,36],[34,34,32,33,38],[34,34,32,33,36],
  [35,35,32,34,37],[34,34,32,33,36],[36,36,32,35,38],[34,34,32,34,37],
  [35,35,32,34,37],[35,35,32,34,37],[35,35,35,34,37],[35,35,32,34,38],
  [35,35,32,34,38],[35,35,34,34,38],[34,34,32,33,37],[35,35,32,34,37],
  [35,35,33,34,37],[35,35,32,34,38],[35,35,32,34,37],[35,35,32,34,37]
 ]
}
const beard=(group,id)=>group==='crew'&&[0,5,7,10].includes(id)||group==='men'&&[1,5,6,13,15,17].includes(id)||group==='dwarf'&&[0,2,3].includes(id)
export const socket={x:96,y:88,headX:32,headY:45}
const opaque=(image,x,y)=>image.data[4*(x+y*image.width)+3]>=128
// Measure the short exposed peg above the garment. Center by its cut
// edges, not the whole sprite. Props never participate in this measurement.
export function measureNeck(image,x,y,group){
 let left=0,right=0
 for(let row=0;row<3;row++){
  let l=x,r=x
  if(!opaque(image,x,y+row))throw Error('Missing neck at '+[x,y+row])
  while(l>x-24&&opaque(image,l-1,y+row))l--
  while(r<x+24&&opaque(image,r,y+row))r++
  left+=l;right+=r
 }
 const center=Math.round((left+right)/6),width=Math.round((right-left)/3)
 if(width<5||width>(group==='dwarf'?30:22)||Math.abs(x-center)>5)throw Error('Check neck socket '+[center,width])
 return {center,width}
}
// Use the central support under the jaw. A beard, dangling ponytail or
// turned nose cannot lower the socket. Keep a few opaque rows inside
// the neck even for the broadest collar or a listener leaning forward.
export function placeHead(art,group,id,view,neckWidth,front=false){
 const x=view==='D'?napes[group][id][3]-2:napes[group][id][view]
 const half=Math.ceil(neckWidth/2)
 const covers=y=>{
  for(let u=x-half;u<x+half;u++)if(!opaque(art,u,y))return false
  return true
 }
 // Long beards hang in front of the neck, their tips are not chin marks.
 const bearded=beard(group,id)
 let end=bearded?47:52
 while(end>=35&&!covers(end))end--
 if(end<35)throw Error('Unregistered jaw '+[group,id,view,neckWidth])
 const overlap=Math.max(3,Math.round(neckWidth*.25))+(front?2:0)+(view==='D'?3:0)
 return {dx:socket.headX-x,dy:socket.headY+overlap-1-end}
}


// The drawing can include several pixels of neck beneath the ear. Its
// outlined bottom edge would otherwise sit in the middle of the throat.
// End that patch inside a fully opaque socket. Follow the actual contour
// in each column, leaving the outer silhouette, beards and chin intact.
export function featherThroat(tile,group,id,view,width,backed){
 if(beard(group,id)||view===2||view===3||view==='D')return
 const {headX,headY}=socket
 const half=Math.min(9,Math.ceil(width/2)+1)
 for(let x=headX-half;x<headX+half;x++){
  let last=headY+10
  while(last>headY&&!opaque(tile,x,last))last--
  if(last<=headY||last>=headY+10)continue
  const side=Math.min(1,(half+.5-Math.abs(x+.5-headX))/2)
  for(let y=last;y>headY&&last-y<5;y--){
   const p=(y*tile.width+x)*4
   if(!tile.data[p+3]||!backed(x,y))continue
   const keep=[.015,.12,.4,.72,.93][last-y]
   tile.data[p+3]=Math.round(255*(1-side*(1-keep)))
  }
 }
}

// Vertical nape registrations in the original 64px drawings. Each value
// was measured at the widest supporting peg across the actor's costumes.
// Stable from frame to frame even when the collar width changes. Order:
// closed, speaking, front, glance, profile, deep bend (when used).
const napeRows={
 crew:[
  [44,44,45,43,45,36],  [44,44,46,45,43,39],  [45,45,46,44,46,40],
  [44,44,46,42,46],  [46,46,46,44,46,40],  [45,45,45,45,45,41],
  [46,45,47,46,46,40],  [45,45,45,42,45,35],  [45,45,47,43,47,38],
  [46,46,49,50,47],  [45,45,45,44,45,39],  [44,44,46,43,45,39],
  [45,46,46,45,46,39],  [45,45,46,44,44,39],  [44,45,46,44,46,39],
  [45,45,48,47,45,41],  [44,44,45,43,43,38],  [46,46,46,44,46,39],
 ],
 men:[
  [42,42,45,39,45,36],  [41,40,45,37,44],  [42,44,48,43,44],
  [41,43,47,44,43,38],  [43,43,45,40,45,35],  [45,45,45,45,45],
  [43,42,45,41,42],  [44,44,45,43,46],  [44,44,46,46,45,40],
  [41,43,46,43,44,37],  [44,44,47,42,46,37],  [43,43,46,41,44,35],
  [43,43,49,43,43],  [45,44,45,42,45],  [43,43,46,42,45,37],
  [41,41,45,39,44,35],  [44,45,46,44,47,38],  [43,43,45,41,44,35],
  [42,43,45,41,44],  [43,43,45,42,45],
 ],
 women:[
  [46,47,46,46,46,41],  [45,45,45,45,46,37],  [45,45,46,45,45,39],
  [44,44,45,46,45,40],  [44,46,46,46,46],  [45,46,46,45,47],
  [45,46,43,45,47,41],  [44,45,43,46,45,40],  [46,46,43,46,44,41],
  [46,47,46,46,47],  [43,43,44,45,43],  [44,45,45,45,46],
  [45,46,46,47,46,41],  [46,46,46,46,47],  [43,43,40,45,44],
  [45,46,44,46,47],  [45,46,45,46,46,40],  [44,44,45,43,46],
  [45,46,45,46,46],  [45,45,46,44,45],
 ],
}
// The center participant faces a wider collar during group exchanges.
const frontalRows={
  'women-4':[43,43,43,44,43],
  'men-1':[41,40,43,38,43],
  'crew-12':[44,45,45,44,45],
  'women-7':[43,43,41,44,43],
  'women-17':[43,43,44,42,44],
  'crew-16':[43,42,43,42,41],
}
export function actorAnchor(group,id,view,front=false){
 const x=view==='D'?napes[group][id][3]-2:napes[group][id][view]
 const rows=front?frontalRows[group+'-'+id]:napeRows[group][id]
 const y=rows?.[view==='D'?5:view]
 if(!Number.isFinite(x+y))throw Error('Missing head anchor '+[group,id,view,front])
 return {dx:socket.headX-x,dy:socket.headY-y}
}
