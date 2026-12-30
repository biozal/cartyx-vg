// Rebuild the game's clothing, head layers and motion strips from the artist atlases.
// Run with Node from art/review. No engine, API keys or image service required.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs'
import {PNG} from 'pngjs'
import {townSlots,crewSlots,styles,wardrobe} from './harbor-cast.mjs'
import {fitBeards,landmarks} from './beard-fit.mjs'
import {gesture,workPose} from './work-poses.mjs'
import {buildPortraits} from './portrait-review.mjs'
import {measureNeck,placeHead,featherThroat,socket,actorAnchor} from './neck-rig.mjs'
import {facePalette,skinColor} from './skin-palette.mjs'
const anchors=process.argv.includes('--anchors')
const review=anchors||process.argv.includes('--review')
const resources=new URL('../../Harbour/Plugins/CartyxPartner/Resources/',import.meta.url)
const dir=new URL('Quay/',resources)
const output=review?new URL('harbor-v2/preview/',import.meta.url):dir
mkdirSync(output,{recursive:true})
const clamp=(n,a=0,b=255)=>Math.min(b,Math.max(a,n))
const byte=n=>clamp(Math.round(n))
const blank=(w,h)=>new PNG({width:w,height:h})
const cache=new Map()
function read(name){
  if(!cache.has(name)){
    const file=name.startsWith('v2/')?'./harbor-v2/'+name.slice(3):'./harbor/'+name
    const pic=PNG.sync.read(readFileSync(new URL(file+'.png',import.meta.url)))
    cache.set(name,pic)
  }
  return cache.get(name)
}
// Keep the approved sheets separate. The diagnostic copy uses the measured
// endpoints of the peg and the actual pivot used for this pose.
const contacts=new WeakMap()
function contactAt(art,x,y,width){
  if(!anchors)return
  if(!contacts.has(art))contacts.set(art,[])
  contacts.get(art).push([x,y,width])
}
function save(name,art){
  if(anchors){
    if(name==='sidearms')return
    const write=key=>writeFileSync(new URL('review-'+key+'-'+name+'.png',output),PNG.sync.write(art,{deflateLevel:6}))
    const points=contacts.get(art)
    if(!points?.length)throw Error('Unregistered actor '+name)
    write('anchored')
    for(const [x,y,width] of points){
      const half=Math.round(width/2)
      for(let u=-half;u<=half;u++)art.data.writeUInt32BE(0x53f6f4ff,pixels(art,x+u,y))
      for(const dx of [-half,0,half])for(let u=-1;u<=1;u++)for(let v=-1;v<=1;v++)
        art.data.writeUInt32BE(dx?0xffc657ff:0xffffffff,pixels(art,x+dx+u,y+v))
    }
    write('pinned')
    return
  }
  writeFileSync(new URL((review?'review-':'')+name+'.png',output),PNG.sync.write(art,{deflateLevel:6}))
}
const rect=(x,y,w,h)=>({x,y,w,h})
const pixels=(p,x,y)=>(y*p.width+x)*4
function box(pic,area,ok=()=>true){
  const {x,y,w,h}=area
  let l=x+w,t=y+h,r=-1,b=-1,n=0
  for(let v=y;v<y+h;v++)for(let u=x;u<x+w;u++){
    const i=pixels(pic,u,v),a=pic.data
    if(a[i+3]<148||!ok(a[i],a[i+1],a[i+2],u,v))continue
    l=Math.min(l,u);r=Math.max(r,u);t=Math.min(t,v);b=Math.max(b,v);n++
  }
  return n?{...rect(l,t,r+1-l,b+1-t),n}:null
}
// Find real gutter positions near the nominal grid. A boot or a hat often
// extends into a neighboring grid square. Split the least opaque column.
function cuts(pic,count,vertical,from,to){
  const length=vertical?pic.height:pic.width, span=length/count
  const split=[0], ink=new Uint32Array(length)
  for(let q=0;q<length;q++)for(let v=from;v<to;v++){
    const k=vertical?pixels(pic,v,q):pixels(pic,q,v)
    if(pic.data[k+3]>=148)ink[q]++
  }
  for(let c=1;c<count;c++){
    let low=Infinity,best
    for(let p=Math.round((c-.30)*span);p<=Math.round((c+.30)*span);p++){
      const weight=ink[p]+Math.abs(p-c*span)/span*4
      if(weight<low){low=weight;best=p}
    }
    split.push(best)
  }
  split.push(length)
  return split
}
function cells(key,cols,rows){
  const pic=read(key)
  if(pic.parts)return pic.parts
  let ys=cuts(pic,rows,true,0,pic.width)
  const parts=[]
  for(let j=0;j<rows;j++){
    const xs=cuts(pic,cols,false,ys[j],ys[j+1])
    for(let i=0;i<cols;i++){
      const cell=rect(xs[i],ys[j],xs[i+1]-xs[i],ys[j+1]-ys[j])
      const shape=box(pic,cell)
      if(!shape||shape.n<cell.w*cell.h*.02)throw Error('Empty cell '+key+' '+i+','+j)
      parts.push({pic,cell,...shape})
    }
  }
  pic.parts=parts
  return parts
}
function draw(out,part,tx,ty,scale,map,clip,sub=2){
  const {x,y,w,h,pic}=part, a=pic.data,b=out.data
  const x0=Math.max(clip.x,Math.floor(tx)),x1=Math.min(clip.x+clip.w,Math.ceil(tx+w*scale))
  const y0=Math.max(clip.y,Math.floor(ty)),y1=Math.min(clip.y+clip.h,Math.ceil(ty+h*scale))
  for(let v=y0;v<y1;v++)for(let u=x0;u<x1;u++){
    let r=0,g=0,blue=0,n=0
    for(let j=0;j<sub;j++)for(let i=0;i<sub;i++){
      const sx=x+Math.floor((u-tx+(i+.5)/sub)/scale),sy=y+Math.floor((v-ty+(j+.5)/sub)/scale)
      if(sx<x||sx>=x+w||sy<y||sy>=y+h)continue
      const k=pixels(pic,sx,sy)
      if(a[k+3]<136)continue
      r+=a[k];g+=a[k+1];blue+=a[k+2];n++
    }
    if(n<sub*sub*.42)continue
    let rgba=map?map(r/n,g/n,blue/n,(u-tx)/(w*scale),(v-ty)/(h*scale)):[r/n,g/n,blue/n]
    if(!rgba)continue
    const k=pixels(out,u,v)
    b[k]=byte(rgba[0]);b[k+1]=byte(rgba[1]);b[k+2]=byte(rgba[2]);b[k+3]=255
  }
}
const square=(index,cols,size)=>rect(index%cols*size,Math.floor(index/cols)*size,size,size)


// Art direction per registration. A cap or plait can extend beyond the chin.
// Fractions map the common nape anchor, never the end of the hair.
const headFit={
 crew:[[.52,.98,46],[.57,.92,43],[.51,.98,41],[.50,.99,41],[.59,.98,41],[.43,.81,47],
       [.57,.90,44],[.49,.99,39],[.51,.98,40],[.56,.84,47],[.52,.98,43],[.52,.99,40],
       [.55,.98,43],[.53,.99,43],[.53,.98,46],[.55,.91,44],[.52,.99,42],[.52,.98,42]],
 men:[[.51,1,40],[.48,1,41],[.54,.91,44],[.58,.94,44],[.50,1,41],
      [.57,.91,45],[.53,.99,42],[.54,.98,41],[.55,.92,44],[.52,.99,42],
      [.55,.97,43],[.49,.99,39],[.57,.91,43],[.46,.95,41],[.49,.99,41],
      [.52,.99,41],[.54,.92,44],[.51,.99,42],[.51,.99,42],[.52,.99,42]],
 women:[[.54,.98,42],[.52,.98,42],[.53,.99,42],[.55,.99,43],[.51,.98,42],
        [.51,.99,41],[.53,.98,42],[.50,1,44],[.52,.98,42],[.53,.99,42],
        [.55,.98,41],[.53,.99,43],[.53,.98,43],[.53,.98,42],[.54,.98,42],
        [.53,.99,42],[.51,.99,42],[.52,.99,41],[.53,.99,42],[.52,.99,42]]
}
const complexions={
 crew:[.94,.42,.99,.8,.84,.76,.99,.48,.84,.95,.94,.82,.81,.45,.94,.9,.93,.65],
 men:[.99,.53,.97,.96,.77,.94,.94,.85,.42,.99,.88,.43,.95,.84,.99,.84,.78,.51,.99,.87],
 women:[.91,.47,.98,.89,.97,.49,.96,.99,.76,.9,.76,.5,.98,.83,.99,.94,.96,.53,.84,.88]
}
// Index zero keeps the natural fabric. Then indigo, wine, ochre, moss, teal.
const pigments=[null,[.33,.47,.61],[.63,.34,.37],[.62,.51,.29],[.39,.51,.38],[.30,.51,.52]]
function ramp(x,a,b){return clamp((x-a)/(b-a),0,1)}
function material(tone,dye,cx,width,height,top,gesture,frontal){
  return (r,g,b,x,y)=>{
    const peak=Math.max(r,g,b),sat=peak-Math.min(r,g,b)
    if(review){
      const skin=skinColor(tone,r,g,b,x*width-cx,y*height-top,y,gesture,frontal)
      if(skin)return skin
    }
    // A hand can cross the entire torso while hauling a line. Use the
    // warm orange range of exposed skin and taper into adjacent linen.
    const exposed=ramp(r-g,32,52)*ramp(g-b,15,33)*ramp(r,72,144)*ramp(y,.59,.49)
    if(!review&&exposed>0){
      const value=1+(tone-1)*exposed
      return [r*value,g*value**1.15,b*value**1.18]
    }
    // Use one coherent fabric color across folds and moving seams. Leave
    // natural hide, paper, linen, gloves, metal and boots in the source palette.
    if(!dye||y>.80||peak<36||sat<9)return [r,g,b]
    const p=pigments[dye], v=(r+2*g+b)/4
    const k=Math.min(.72,(sat-9)/28,(peak-36)/40,(256-peak)/55,(.80-y)*12)*ramp(r-b,28,5)
    return [r,g,b].map((c,i)=>c*(1-k)+v*p[i]*1.97*k)
  }
}
// Some props rise above the collar. Use the painted neck in those poses
// instead of centering the jaw over a rope, mallet, raised hand or bottle.
// Each override records the center and top of the nape in a 140px pose.
const raisedTools={
  'seamen-1':[[-2,4],[-1,4],[1,5],[-1,4]],
  'seawomen-2':[[0,0],[0,0],[1,0],[0,0]],
  'men-3':[[1,7]],
  'men-17':[,,,[-4,0]],
  'women-4':[,,,[-1,0]]
}
function drawBody(out,frame,body,face,fit,tone,dye,{lift=1,front=false,step=0,offset=0,peg,rig,gesture}={}){
  const tile=square(frame,4,272)
  const {x,y,w,h,pic}=body
  const scale=(140*lift+step+(peg?.[1]??0))/h
  // Find the neck on the first occupied scan lines above the collar.
  let neck=box(pic,rect(x,y,w,Math.max(2,Math.round(h*.026))))
  const px=peg?w/2+peg[0]*h/140:neck.x+neck.w*.5-x
  const at=tile.x+136+offset
  const top=tile.y+228-h*scale
  draw(out,body,at-px*scale,top,scale,material(tone,dye,px*scale,w*scale,h*scale,peg?.[1]??0,gesture,front),tile)
  if(!face)return
  const [cx,cy,size]=fit
  const hs=Math.min(size/face.h,53/face.w)
  const headX=at+(front?0:2)
  const headY=top+(peg?.[1]??0)+5
  if(rig||anchors){
    let row=Math.round(headY-5)
    const {group,head,view}=rig??{}
    // Raised props have an explicit body socket above. Measuring the
    // silhouette there would include a mallet or the top of a line.
    const known=peg||lift!==1||rig?.crate||!rig
    if(!known)for(let padding=0;padding<3&&!out.data[pixels(out,at,row)+3];padding++)row++
    const contact=known?{center:at,width:group==='women'?11:13}:measureNeck(out,at,row)
    contactAt(out,contact.center,row,contact.width)
    if(!rig){
      // Horizon and porter turns have dedicated drawings. Their nape
      // landmarks are fractions of the source crop, not the shared 64px
      // head tiles. Register the same pivot through each hold.
      draw(out,face,contact.center-cx*face.w*hs,row+5-cy*face.h*hs,hs,null,tile,3)
      return
    }
    const part=registeredHead(face,group,head,view,contact.width,false)
    const dx=contact.center-socket.headX,dy=row-socket.headY
    featherThroat(part,group,head,view,contact.width,(x,y)=>out.data[pixels(out,dx+x,dy+y)+3]===255)
    for(let y=0;y<64;y++)for(let x=0;x<64;x++){
      const k=pixels(part,x,y)
      const o=pixels(out,dx+x,dy+y),a=part.data[k+3]/255
      if(a===1)out.data.writeUInt32BE(part.data.readUInt32BE(k),o)
      else if(a>0)for(let c=0;c<3;c++)out.data[o+c]=byte(a*part.data[k+c]+(1-a)*out.data[o+c])
    }
    return
  }
  draw(out,face,headX-cx*face.w*hs,headY-cy*face.h*hs,hs,null,tile,3)
}
function outfit(type,index){
  const count=type.startsWith('sea')?3:4,key=type+'-'+Math.floor(index/count)
  const row=index%count
  const walk=cells(key,4,count).slice(4*row,4*row+4)
  const job=cells(key+'-job',4,count).slice(4*row,4*row+4)
  return {walk,job}
}
const skinCache=new Map()
function skinFor(group,head){
  const id=group+'-'+head
  if(!skinCache.has(id)){
    const crew=group==='crew'
    const portrait=cells(group+'-heads',crew?6:5,crew?3:4)[head]
    skinCache.set(id,facePalette(registeredHead(portrait,group,head,0,12,false)))
  }
  return skinCache.get(id)
}
function resident(type,index,head,dye){
  const {walk,job}=outfit(type,index)
  const group=type.startsWith('sea')?'crew':type, porter=type==='seamen'&&index===0
  const face=cells(group+'-heads',group==='crew'?6:5,group==='crew'?3:4)[head]
  const fit=headFit[group][head],tone=review?skinFor(group,head):complexions[group][head]
  const art=blank(272*4,272*(porter?6:review?5:3))
  const views={N:face}
  if(review){
    for(const [code,key] of [['G','glance'],['D','bend'],['F','front']])
      views[code]=cells('v2/'+group+'-'+key,group==='crew'?6:5,group==='crew'?3:4)[head]
    if((type==='seamen'&&index===3)||(type==='men'&&index===17)){
      const row=type==='men'?2:head===3?0:1
      for(const [i,code] of [...'LCRP'].entries())views[code]=cells('v2/horizon',4,3)[4*row+i]
    }
  }
  const pegs=raisedTools[type+'-'+index]
  const paint=(frame,body,props={},angle=-1)=>{
    const anchor={F:.50,L:.57,C:.50,R:.47,P:.43}[props.key]
    const fitForView=anchor?[anchor,group==='crew'&&head===5?.82:.96,fit[2]]:fit
    const viewId={N:0,F:2,G:3,D:'D'}[props.key??'N']
    if(review&&angle<0&&viewId!==undefined)props={...props,rig:{group,head,view:viewId,crate:porter&&(frame<4||frame>=16)}}
    if(angle<0)return drawBody(art,frame,body,views[props.key??'N'],fitForView,tone,dye,props)
    const view=cells('porters',3,2)[(head===0?0:3)+angle]
    drawBody(art,frame,body,view,[angle===1?.53:.5,angle===2?.94:1,head===0?45:42],tone,dye,props)
  }
  for(let i=0;i<4;i++){
    paint(i,job[0],{step:[0,1,1,0][i],peg:pegs?.[0]})
    paint(4+i,walk[i],{step:i%2?1:-3})
    if(!review)paint(8+i,job[i],{peg:pegs?.[i]})
  }
  if(review&&!porter){
    const cycle=type==='seamen'&&index===3?[0,0,0,1,2,2,1,0]:gesture
    cycle.forEach((body,beat)=>{
      const pose=workPose(type,index,beat)
      paint(8+beat,job[body],{peg:pegs?.[body],...pose})
    })
    // Eyes up while working. Conversation uses the separate empty-handed set.
    for(let i=0;i<4;i++)paint(16+i,job[i],{peg:pegs?.[i],step:[0,1,0,-1][i]})
  }
  if(porter){
    const haul=cells('freight',4,4)
    for(let i=0;i<4;i++){
      paint(i,haul[i],{step:i%2?1:-3})
      paint(8+i,haul[i+8],{front:true,step:i%2?1:-3},0)
      paint(12+i,haul[i+4],{front:true,step:i%2?1:-3},2)
      const look=review?workPose(type,index,i*2):{}
      paint(16+i,haul[i+12],{lift:[.69,.83,.94,1][i],offset:[18,14,9,0][i],...look},!review&&i<3?1:-1)
      paint(20+i,job[i],review&&i===1?{key:'G'}:{})
    }
  }
  return art
}
function collectCast(){
  const cast=[]
  for(let shift=0;shift<=1;shift++){
    for(let [slot,a,b] of townSlots){
      const id=shift?b:a, type=id[0]==='m'?'men':'women', index=Number(id.slice(1))
      const head=(index*7+3)%20
      cast.push({shift,slot,type,index,head,dye:shift?(index%5)+1:0})
    }
    crewSlots.forEach((slot,i)=>{
      const type=i<6?'seamen':'seawomen',index=i<6?i:i-6
      const head=(i<6?6*shift+i:12+3*shift+index)
      cast.push({shift,slot,type,index,head,dye:shift?1+(i%5):0})
    })
  }
  return cast
}
function compilePeople(){
  const cast=collectCast()
  const hair={},faces={}
  for(const sex of ['male','female']){
    const catalog=JSON.parse(readFileSync(new URL('People/'+sex+'/heads.json',resources)))
    hair[sex]=catalog.hair
    faces[sex]=Object.fromEntries(kinds.map(s=>[s,catalog.parts.filter(p=>p.startsWith('faces/'+s+'_')).map(p=>p.split('_')[1])]))
  }
  const data={hair,faces,wardrobe,styles,cast,species:kinds}
  if(!review)writeFileSync(new URL('harbor-data.js',import.meta.url),'// Generated by build-harbor.mjs for offline review.\nwindow.Boston='+JSON.stringify(data,null,2)+'\n')
  for(let {shift,slot,type,index,head,dye} of cast){
    const image=resident(type,index,head,dye)
    save('cast-'+shift+'-'+slot,image)
  }
  if(!review)writeFileSync(new URL('cast.json',dir),JSON.stringify(cast,null,2)+'\n')
}
function compileParty(){
  for(const who of ['joey','sandra','guide']){
    if(review&&who==='guide')continue
    const source=(review?'v2/':'')+who
    const poses=[...cells(source,4,4),...cells(source+'-run',4,3)]
    const atlas=blank(1088,1904)
    poses.forEach((p,i)=>{
      const tile=square(i,4,272),run=i>=16
      const scale=(i<4?178:run?(i%2?177:164):(i%2?178:173))/p.h
      draw(atlas,p,tile.x+136-p.w*scale*.5,tile.y+228-p.h*scale-(run&&!(i%2)?5:0),scale,null,tile)
    })
    save(who,atlas)
  }
}


// A player layer occupies a 256px square, anchored at x=128, chin y=158.
// Front hair is inset another (12,20) to leave room above and behind the head.
// The original mannequin skin is only used to locate hair, never as a face.
const kinds=JSON.parse(readFileSync(new URL('Catalog.json',resources))).species.map(s=>s.id)
const blue=(r,g,b)=>b>r+5&&b>g+3
const peach=(r,g,b)=>r>b+45&&r>g+25
const ink=(r,g,b)=>blue(r,g,b)?[r,g,b]:null
function compileHeads(){
  for(const kind of kinds){
    const tiles=cells('face-'+kind,6,3),dst=blank(6*256,3*256)
    tiles.forEach((p,i)=>{
      let tile=square(i,6,256)
      const scale=kind==='tiefling'?116/235:110/p.h
      // Extra length on an elf is the ear, and on a dragon it's the muzzle.
      let center=kind==='dragonborn'?.48:1-47/(p.w*scale)
      draw(dst,p,tile.x+128-p.w*scale*center,tile.y+158-p.h*scale,scale,null,tile)
    })
    save('base-'+kind,dst)
  }
  for(const body of ['male','female']){
    const dst=blank(6*256,4*256),back=blank(6*256,4*256)
    const hair=cells('hair-'+body,6,4)
    function attach(p,tile){
      const skin=box(p.pic,p,peach)
      if(!skin)throw Error('Missing hair mannequin '+body+' '+hair.indexOf(p))
      const scale=(body==='male'?104:99)/skin.w
      draw(dst,p,tile.x+184-(skin.x+skin.w-p.x)*scale,
        tile.y+178-(skin.y+skin.h-p.y)*scale,scale,ink,tile)
    }
    hair.forEach((p,i)=>{
      const tile=square(i,6,256)
      // Fit cropped sides under the mohawks, undercut and sidecut. This
      // keeps their raised crests attached on the narrower skulls.
      if(body==='male'&&[11,20].includes(i))attach(hair[3],tile)
      if(body==='female'&&[1,3,11,12,19,21,23].includes(i))attach(hair[4],tile)
      attach(p,tile)
      // A few loose curls from the preceding row cross the sheet gutter.
      if((body==='male'&&i===18)||(body==='female'&&[17,19].includes(i))){
        const bounds=largestComponent({pic:dst,...tile})
        for(let y=tile.y;y<bounds.y-2;y++)
          dst.data.fill(0,pixels(dst,tile.x,y),pixels(dst,tile.x+tile.w,y))
      }
    })
    cells('back-'+body,6,4).forEach((p,i)=>{
      let tile=square(i,6,256)
      const scale=Math.min(143/p.w,158/p.h)
      draw(back,p,tile.x+128-p.w*scale*.5,tile.y+158-Math.min(p.h*scale,132),scale,null,tile)
    })
    save('hair-'+body,dst)
    save('back-'+body,back)
  }
  const out=blank(6*256,8*256)
  for(let page=0;page<3;page++)cells('beards-'+page,4,4).forEach((part,i)=>{
    const id=16*page+i,tile=square(id,6,256)
    const brow=box(part.pic,rect(part.x,part.y,part.w,Math.round(part.h*.43)),peach)
    const scale=page===0?110/239:page===1?110/236:110/178
    const x=tile.x+128-(brow.x-part.x+brow.w*.5)*scale
    const y=tile.y+48
    draw(out,part,x,y,scale,(r,g,b,u,v)=>{
      const rel=v*part.h*scale
      if(rel<46)return null
      if(id===0&&rel>61&&b>g*.85&&b>r*.52&&r<180)return [b*.5,b*.7,b*1.05]
      // Preserve braid clasps below the chin, even if warm in tone.
      if(page===2&&(rel>110||(id===41&&rel>102)||(id===47&&u<.36&&rel>88)))return [r,g,b]
      return ink(r,g,b)
    },tile)
  })
  save('beards',out)
  for(const kind of Object.keys(landmarks))save('jaw-'+kind,fitBeards(out,kind,blank))
  writeFileSync(new URL('styles.json',dir),JSON.stringify({beards:styles},null,2)+'\n')
}
function compileBack(){
  const bald=blank(1536,768)
  cells('bald-back',6,3).forEach((p,i)=>{
    let tile=square(i,6,256),scale=110/p.h
    draw(bald,p,tile.x+128-p.w*scale*.5,tile.y+158-p.h*scale,scale,null,tile)
  })
  save('bare',bald)
}
// A peg sometimes has a dark border or a glint that survives a chroma
// test. Register the connected garment so no detached mark can move the
// collar or the sole line. Ignore specks belonging to the next cell.
function largestComponent(part){
  const {pic,x,y,w,h}=part
  const seen=new Uint8Array(w*h), queue=new Int32Array(w*h)
  for(let i=0;i<seen.length;i++){
    const k=pixels(pic,x+i%w,y+Math.floor(i/w)),a=pic.data
    if(a[k+3]<136||marker(a[k],a[k+1],a[k+2]))seen[i]=1
  }
  let largest=0, bounds
  for(let start=0;start<seen.length;start++){
    if(seen[start])continue
    let left=w,right=0,top=h,bottom=0,n=1
    seen[start]=1;queue[0]=start
    for(let q=0;q<n;q++){
      const i=queue[q],u=i%w,v=Math.floor(i/w)
      left=Math.min(left,u);right=Math.max(right,u);top=Math.min(top,v);bottom=Math.max(bottom,v)
      for(let dy=-1;dy<=1;dy++)for(let dx=-1;dx<=1;dx++){
        const j=i+dy*w+dx
        if(u+dx<0||u+dx>=w||j<0||j>=seen.length||seen[j])continue
        seen[j]=1;queue[n++]=j
      }
    }
    if(n>largest){bounds=rect(x+left,y+top,right-left+1,bottom-top+1);largest=n}
  }
  if(!bounds)throw Error('No connected pixels in cell '+[x,y])
  return bounds
}
const marker=(r,g,b)=>r>148&&g<109&&b>120
function compileClothes(){
  for(const sex of ['female','male'])for(let g=0;g<3;g++){
    const key=sex+'-'+g, kit=blank(384*4,384*7)
    const parts=[...cells(key,4,4),...cells(key+'-run',4,3)]
    parts.forEach((part,i)=>{
      const tile=square(i,4,384),{pic}=part
      const top=rect(part.x,part.y,part.w,Math.floor(part.h*.21))
      const peg=box(pic,top,marker)
      const figure=largestComponent(part)
      if(figure.h<part.h*.65)throw Error('No continuous garment on '+key+' '+i)
      // A thin dark rim from a registration peg can touch the collar.
      // Start on the first substantial scanline of the garment itself.
      while(figure.h>part.h*.65){
        const edge=box(pic,rect(figure.x,figure.y,figure.w,1),(r,g,b)=>!marker(r,g,b))
        if(edge?.n>=6)break
        figure.y++;figure.h--
      }
      // Use the collar edge on sheets with a missing or misplaced dot.
      const line=box(pic,rect(figure.x,figure.y,figure.w,Math.round(figure.h*.04)))
      const collar=peg&&Math.abs(peg.x-line.x)<part.w*.38?peg:line
      const anchor=collar.x+collar.w/2
      draw(kit,{pic,...figure},tile.x+192-(anchor-figure.x)*260/figure.h,tile.y+60,260/figure.h,
        (r,g,b)=>marker(r,g,b)?null:[r,g,b],tile)
    })
    save(key,kit)
  }
}
// Independent, hand-drawn upper-body and head poses. The six gestures
// share the same planted stance so the feet cannot slide during a reply.
// Three columns of two rows of 192x240, followed by five 64px heads.
function compileSocial(){
  const middle=['0-33','1-22','0-28','1-7','0-9','1-4']
  for(const {type,index,head,shift,slot,dye} of collectCast()){
    const sea=type.startsWith('sea'),rows=sea?3:4
    const key=type+'-'+Math.floor(index/rows)
    const group=sea?'crew':type
    const id=shift+'-'+slot
    const actor={group,head,dye}
    save('social-'+id,registerPoses(actor,cells('v2/talk-'+key,6,rows).slice(index%rows*6,index%rows*6+6)))
    // The person at the apex faces both partners. Never rotate a head
    // through 120 degrees on top of a sideways collar.
    const center=middle.indexOf(id)
    if(center>=0){
      const row=center%3*6
      const front=cells(center<3?'v2/straight-deck':'v2/straight-town',6,3)
      save('center-'+id,registerPoses(actor,front.slice(row,row+6),true))
    }
  }
}
function registerPoses({group,head,dye},poses,front=false){
  const sea=group==='crew'
  const out=blank(576,544)
  const bodies=blank(1088,544)
  let neck=0,stance=0
  for(const [i,pose] of poses.entries()){
    drawBody(bodies,i,pose,null,null,skinFor(group,head),dye,{gesture:i,front})
    const src=square(i,4,272),dx=i%3*192,dy=Math.floor(i/3)*240
    const peg=measureNeck(bodies,src.x+136,src.y+socket.y)
    neck=Math.max(neck,peg.width)
    const left=peg.center-socket.x
    if(i===0)stance=left
    PNG.bitblt(bodies,out,left,src.y,192,168,dx,dy)
    PNG.bitblt(bodies,out,stance,168,192,72,dx,dy+168)
  }
  const heads=[group+'-heads',...['speak','front','glance','profile'].map(v=>'v2/'+group+'-'+v)]
  for(const [i,key] of heads.entries()){
    const part=cells(key,sea?6:5,sea?3:4)[head]
    const tile=registeredHead(part,group,head,i,neck,front)
    featherThroat(tile,group,head,i,neck,(x,y)=>{
      // Every gesture must cover the joint, even after a mirrored turn.
      for(let j=0;j<6;j++)for(const col of [x,63-x]){
        const px=j%3*192+socket.x+col-socket.headX
        const py=Math.floor(j/3)*240+socket.y+y-socket.headY
        if(out.data[pixels(out,px,py)+3]!==255)return false
      }
      return true
    })
    PNG.bitblt(tile,out,0,0,64,64,i*64,480)
    contactAt(out,i*64+socket.headX,480+socket.headY,neck)
  }
  return out
}
function registeredHead(part,group,head,i,neck,front){
  const [cx,cy,height]=headFit[group][head]
  const scale=Math.min(height/part.h,53/part.w)
  const center=i===2?.5:i===4?cx-.045:cx
  const source=blank(64,64),out=blank(64,64)
  draw(source,part,32+(i===2?0:2)-part.w*scale*center,
    50-part.h*scale*cy,scale,null,rect(0,0,64,64),3)
  const {dx,dy}=anchors?actorAnchor(group,head,i,front):placeHead(source,group,head,i,neck,front)
  PNG.bitblt(source,out,Math.max(0,-dx),Math.max(0,-dy),64-Math.abs(dx),64-Math.abs(dy),
    Math.max(dx,0),Math.max(dy,0))
  return out
}

// Keep the grip empty. The cast book draws a separate item at the
// knuckles for each pose, so both shifts can share the same equipment.
function compileGuard(){
  const steel=blank(256,128)
  const parts=cells('v2/sidearms',2,1)
  for(const [id,part] of parts.entries()){
    const scale=(id===0?96:48)/part.h
    const grip=id===0?[.47,.883]:[.51,.76]
    draw(steel,part,id*128+64-grip[0]*part.w*scale,96-grip[1]*part.h*scale,
        scale,null,square(id,2,128),4)
  }
  save('sidearms',steel)
  for(const {type,index,head,shift,slot,dye} of collectCast()){
    if(!type.startsWith('sea'))continue
    const kit=cells('v2/guard-'+type+'-'+Math.floor(index/3),4,3)
    const sheet=blank(1088,272)
    const face=cells('crew-heads',6,3)[head]
    const rig={group:'crew',head,view:0}
    for(let i=0;i<4;i++){
      const body=kit[(index%3)*4+i]
      drawBody(sheet,i,{...body,...largestComponent(body)},face,headFit.crew[head],skinFor('crew',head),dye,{rig})
    }
    save('guard-'+shift+'-'+slot,sheet)
  }
}
// Lip centers in the registered 272px tiles, starting at the closed and
// open references, then the seven active hand poses. Adam's first two
// gestures and his lowered palm were drawn shut under his moustache.
const lips={
  guide:       [[146,75],[145,75],[147,75],[148,75],[146,75],[145,75],[144,75],[145,75],[143,75]],
  sandra:      [[147,82],[147,82],[148,83],[147,82],[146,82],[146,82],[145,82],[146,82],[145,82]],
  joey:        [[139,82],[139,81],[140,81],[139,81],[138,81],[139,80],[138,81],[138,81],[139,81]],
  ranger:      [[146,75],[146,76],[146,76],[146,76],[146,76],[146,75],[145,76],[144,75],[144,75]],
  'ranger-low':[[147,83],[148,84],[147,84],[148,84],[148,84],[147,84],[148,84],[147,84],[146,84]]
}
function speechFrames(sheet,who){
  const [closed,open,...marks]=lips[who]
  // Hold a pose for several syllables. Only the lip pixels may change
  // within a hold, never the whole face, chin or body.
  for(const [index,i] of [1,2,4,5,6,7,14].entries()){
    const a=square(i,4,272),b=square(16+index,4,272)
    PNG.bitblt(sheet,sheet,a.x,a.y,272,272,b.x,b.y)
    const shut=who==='guide'&&[1,2,14].includes(i)
    const dest=shut?a:b
    const ref=square(shut?5:0,4,272)
    const [x,y]=marks[index],[u,v]=shut?open:closed
    for(let j=-2;j<=2;j++)for(let k=-4;k<=3;k++){
      const from=pixels(sheet,ref.x+u+k,ref.y+v+j),to=pixels(sheet,dest.x+x+k,dest.y+y+j)
      if(!sheet.data[from+3]||!sheet.data[to+3])continue
      const weight=(Math.abs(j)===2||k===-4||k===3) ? .4 : 1
      for(let c=0;c<3;c++)sheet.data[to+c]=byte(sheet.data[to+c]*(1-weight)+sheet.data[from+c]*weight)
    }
  }
}

// Companion dialogue uses whole drawings for the chin, collar and shoulders.
// Measure the stance below the hem so that an extended hand or a head tilt
// does not change the anchor. Use the same ground plane as the walking sets.
function compileDialogue(){
  for(const who of ['guide','sandra','joey','ranger','ranger-low']){
    const key='dialogue-'+who
    const sheet=blank(1088,1632)
    const frames=cells('v2/'+key,4,4)
    for(const [i,pose] of frames.entries()){
      const p={...pose,...largestComponent(pose)}
      const tile=square(i,4,272)
      const leg=Math.floor(p.h*.88)
      const boots=box(p.pic,rect(p.x,p.y+leg,p.w,p.h-leg))
      const anchor=boots.x+boots.w/2-p.x
      const height=i===10||i===13?174:i===9?177:178
      const scale=height/p.h
      // Joey leans away as he opens his hands. Register the scarf over
      // the coat buttons to keep it from sliding sideways during a word.
      const dx=who==='joey'&&i>=14?3:0
      draw(sheet,p,tile.x+136+dx-anchor*scale,tile.y+228-height,scale,null,tile,3)
      if(i)PNG.bitblt(sheet,sheet,0,184,272,88,tile.x,tile.y+184)
    }
    speechFrames(sheet,who)
    save(key,sheet)
  }
}
const actions=anchors?{people:compilePeople,social:compileSocial,guard:compileGuard}:review?{
  dialogue:compileDialogue,
  guard:compileGuard,
  social:compileSocial,
  party:compileParty,people:compilePeople,
  heads:()=>buildPortraits({dir,output,blank,cells,draw,box,rect,square,save,kinds,styles,ink,peach})
}:{heads:compileHeads,back:compileBack,party:compileParty,people:compilePeople,clothes:compileClothes}
const tasks=process.argv.slice(2).filter(t=>t!=='--review'&&t!=='--anchors')
for(const [task,action] of Object.entries(actions)){
  if(tasks.length&&!tasks.includes(task))continue
  cache.clear()
  action()
  console.log('Built',task)
}
