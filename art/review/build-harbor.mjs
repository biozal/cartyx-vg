// Rebuild the game's clothing, head layers and motion strips from the artist atlases.
// Run with Node from art/review. No engine, API keys or image service required.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs'
import {PNG} from 'pngjs'
import {townSlots,crewSlots,styles,wardrobe} from './harbor-cast.mjs'
import {fitBeards,landmarks} from './beard-fit.mjs'
import {gesture,workPose} from './work-poses.mjs'
import {buildPortraits} from './portrait-review.mjs'
import {shortBeards} from './short-beards.mjs'
import {measureNeck,placeHead,featherThroat,socket,actorAnchor} from './neck-rig.mjs'
import {facePalette,skinColor} from './skin-palette.mjs'
import {animateTile} from './motion-fx.mjs'
import './cast-species.js'
const {identity,samples,species,faces,scale:worldScale,anatomy}=globalThis.CastSpecies
const anchors=process.argv.includes('--anchors')
const review=anchors||process.argv.includes('--review')
const resources=new URL('../../Harbour/Plugins/CartyxPartner/Resources/',import.meta.url)
// Unreal stages every file under Resources. Keep both generations of
// comparison art outside the plugin. Only the installer publishes assets.
const output=new URL('harbor-v2/preview/',import.meta.url)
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
  const px=body.pin?w*body.pin[0]:peg?w/2+peg[0]*h/140:neck.x+neck.w*.5-x
  const at=tile.x+136+offset+(body.pin?.[2]??0)
  const top=tile.y+228-h*scale
  draw(out,body,at-px*scale,top,scale,rig?.group==='folk'?null:material(tone,dye,px*scale,w*scale,h*scale,peg?.[1]??0,gesture,front),tile)
  if(!face)return
  const [cx,cy,size]=fit
  const hs=Math.min(size/face.h,53/face.w)
  const headX=at+(front?0:2)
  const headY=top+(body.pin?.[1]??peg?.[1]??0)+5
  if(rig||anchors){
    let row=Math.round(headY-5)
    const {group,head,view}=rig??{}
    // Raised props have an explicit body socket above. Measuring the
    // silhouette there would include a mallet or the top of a line.
    const known=body.pin||peg||lift!==1||rig?.crate||!rig
    if(!known)for(let padding=0;padding<3&&!out.data[pixels(out,at,row)+3];padding++)row++
    const contact=known?{center:at,width:body.pin?.[3]??(group==='women'?11:13)}:measureNeck(out,at,row,group)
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
// The dwarf body atlases follow identity rows, including when the outfit
// turns up in another shift. Only the two sailors need guard gestures.
function dwarfPoses(name,row,count=4){
  const kit=cells('v2/dwarf-'+name,count,name==='guard'?4:6)
  return kit.slice(row*count,(row+1)*count).map(p=>p.clean??={...p,...largestComponent(p)})
}
// Pin the head on the exposed neck instead of the high point of a shell.
function folkPoses(name,row){
  const count=name==='talk'?6:4
  if(row>=6){
    const set=name==='talk'?cells('v2/robot-panel-talk',6,2):cells('v2/robot-panel-motion',4,6)
    const index=(row-6)*(name==='talk'?6:12)+({walk:0,work:4,rear:8,talk:0})[name]
    return set.slice(index,index+count).map(p=>p.clean??={...p,...largestComponent(p)})
  }
  const kit=cells('v2/folk-'+name,count,6)
  return kit.slice(row*count,(row+1)*count).map((part,i)=>{
    const body=part.clean??={...part,...largestComponent(part)}
    if(row<4)return body
    // The neck is the rightmost ridge at the shoulder. A reaching
    // forearm changes the crop width, so sample each pose separately.
    const ridge=box(body.pic,rect(body.x,body.y+Math.floor(body.h*21/140),body.w,Math.ceil(body.h*3/140)))
    const x=(ridge.x+ridge.w-body.x-9*body.h/140)/body.w
    return {...body,pin:[x,25,30,16]}
  })
}
function outfit(type,index,group,head){
  if(group==='folk')return {walk:folkPoses('walk',head),job:folkPoses('work',head)}
  if(group==='dwarf')return {walk:dwarfPoses('walk',head),job:dwarfPoses('work',head)}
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
    const portrait=drawing(group,head,0)
    const tile=registeredHead(portrait,group,head,0,12,false)
    skinCache.set(id,['folk','visitors','travelers'].includes(group)?sampleCoat(tile,head):facePalette(tile))
  }
  return skinCache.get(id)
}
function resident({type,index,head,dye,group=type.startsWith('sea')?'crew':type}){
  const {walk,job}=outfit(type,index,group,head)
  const porter=type==='seamen'&&index===0
  const face=drawing(group,head,0)
  const fit=headFit[group]?.[head]??[.5,.94,43],tone=review?skinFor(group,head):complexions[group][head]
  const art=blank(272*4,272*(porter?6:review?5:3))
  const views={N:face}
  if(review){
    for(const [code,view] of [['G',3],['D','D'],['F',2]])
      views[code]=drawing(group,head,view)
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
  return anchors?[...cast.map(identity),...samples]:cast
}
const actorId=actor=>actor.sample??actor.shift+'-'+actor.slot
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
  for(const actor of cast){
    const sheet=resident(actor)
    save('cast-'+actorId(actor),sheet)
    if(review&&!anchors){
      // Build 3 extra gait rows (12 frames): 4 odd walk in-betweens + 8 energetic run frames
      // with real-life head bob/pitch, hair bounce, and cloth/coat wave.
      const gait=blank(1088,816)
      for(let i=0;i<4;i++){
        animateTile(sheet,4+i,gait,i,{dir:1,step:i*2+1,run:false,headY:88,hipY:148,soleY:228,hasCape:true,hasHair:true,isResident:true})
      }
      for(let s=0;s<8;s++){
        animateTile(sheet,4+(s>>1),gait,4+s,{dir:1,step:s,run:true,headY:88,hipY:148,soleY:228,hasCape:true,hasHair:true,isResident:true})
      }
      save('gait-'+actorId(actor),gait)
    }
  }
  if(!review)writeFileSync(new URL('cast.json',output),JSON.stringify(cast,null,2)+'\n')
}
function compileParty(){
  for(const who of ['joey','sandra','guide']){
    const source=(review&&who!=='guide'?'v2/':'')+who
    const poses=[...cells(source,4,4),...cells(source+'-run',4,3)]
    const raw=blank(1088,1904)
    poses.forEach((p,i)=>{
      const tile=square(i,4,272),run=i>=16
      const scale=(i<4?178:run?(i%2?177:164):(i%2?178:173))/p.h
      draw(raw,p,tile.x+136-p.w*scale*.5,tile.y+228-p.h*scale-(run&&!(i%2)?5:0),scale,null,tile)
    })
    const atlas=blank(1088,1904)
    // Copy idle poses verbatim
    PNG.bitblt(raw,atlas,0,0,1088,272,0,0)
    // Apply subtle organic head/cloak motion to even walk frames (4..15)
    // and full running head bob/pitch + hair bounce + cape wave to even run frames (16..27)
    const headY=who==='joey'?104:who==='sandra'?98:90
    const hipY=who==='joey'?160:who==='sandra'?156:148
    for(let d=0;d<3;d++){
      for(let i=0;i<4;i++){
        animateTile(raw,4+d*4+i,atlas,4+d*4+i,{dir:d,step:i*2,run:false,headY,hipY,soleY:228,hasCape:true,hasHair:true})
        animateTile(raw,16+d*4+i,atlas,16+d*4+i,{dir:d,step:i*2,run:true,headY,hipY,soleY:228,hasCape:true,hasHair:true})
      }
    }
    save(who,atlas)
    if(review&&!anchors){
      // 6 rows (24 frames): odd walk in-betweens (0..11) + odd run in-betweens (12..23)
      const inbetween=blank(1088,1632)
      for(let d=0;d<3;d++){
        for(let i=0;i<4;i++){
          animateTile(raw,4+d*4+i,inbetween,d*4+i,{dir:d,step:i*2+1,run:false,headY,hipY,soleY:228,hasCape:true,hasHair:true})
          animateTile(raw,16+d*4+i,inbetween,12+d*4+i,{dir:d,step:i*2+1,run:true,headY,hipY,soleY:228,hasCape:true,hasHair:true})
        }
      }
      save('inbetween-'+who,inbetween)
      // 4 rows (16 frames): fluent sit-down transitions (3/4 & side) + seated pew/chair poses
      const sitPoses=cells('v2/sit-'+who,4,4)
      const sit=blank(1088,1088)
      // Keep anatomical scale constant from the standing-start frame (index 0 -> 174px)
      // so the character's head stays true-to-size while smoothly descending onto the pew/chair!
      const refScale=174/sitPoses[0].h
      // Target max heights per pose keep boots planted cleanly at y=228 without shrinking/growing head
      const heights=[174,160,147,142, 142,142,142,142, 174,160,147,142, 142,142,142,142]
      sitPoses.forEach((p,i)=>{
        const tile=square(i,4,272)
        const scale=Math.min(refScale,heights[i]/p.h)
        // Register at the planted boots (bottom 15% of figure) so feet stay anchored during sit-down!
        const leg=Math.floor(p.h*.85)
        const boots=box(p.pic,rect(p.x,p.y+leg,p.w,p.h-leg))
        const anchor=boots?boots.x+boots.w*.5-p.x:p.w*.5
        draw(sit,p,tile.x+136-anchor*scale,tile.y+228-p.h*scale,scale,null,tile,3)
      })
      save('sit-'+who,sit)
    }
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
  writeFileSync(new URL('styles.json',output),JSON.stringify({beards:styles},null,2)+'\n')
}
function compileBack(){
  const bald=blank(1536,768)
  cells('bald-back',6,3).forEach((p,i)=>{
    let tile=square(i,6,256),scale=110/p.h
    draw(bald,p,tile.x+128-p.w*scale*.5,tile.y+158-p.h*scale,scale,null,tile)
  })
  save('bare',bald)
  // Straight-ahead front-facing species heads (6x3 = 18 cells, matching bald-back order)
  const frontBare=blank(1536,768)
  cells('v2/front-bare',6,3).forEach((p,i)=>{
    const tile=square(i,6,256)
    // Tieflings (indices 14,15) have horns above the crown; give them extra height so the face matches humans
    const targetH=(i===14||i===15)?128:(i===16||i===17)?118:110
    const scale=targetH/p.h
    draw(frontBare,p,tile.x+128-p.w*scale*.5,tile.y+158-p.h*scale,scale,null,tile,3)
  })
  save('front-bare',frontBare)
  // Straight-ahead front-facing hairstyles (6x4 = 24 cuts per sex, extracted from peach mannequins)
  for(const body of ['male','female']){
    const dst=blank(6*256,4*256)
    cells('v2/front-hair-'+body,6,4).forEach((p,i)=>{
      const tile=square(i,6,256)
      const skin=box(p.pic,p,peach)
      if(!skin)throw Error('Missing front hair mannequin '+body+' '+i)
      // Align mannequin face center to x=128 and chin to y=158 (matching front-bare)
      const scale=(body==='male'?94:90)/skin.w
      const faceCx=skin.x+skin.w*.5-p.x
      const faceChin=skin.y+skin.h-p.y
      draw(dst,p,tile.x+128-faceCx*scale,tile.y+158-faceChin*scale,scale,ink,tile,2)
      // Remove any loose curls leaking from the row above into the top gutter.
      if((body==='male'&&i===18)||(body==='female'&&[17].includes(i))){
        const bounds=largestComponent({pic:dst,...tile})
        for(let y=tile.y;y<bounds.y-2;y++)
          dst.data.fill(0,pixels(dst,tile.x,y),pixels(dst,tile.x+tile.w,y))
      }
    })
    save('front-hair-'+body,dst)
  }
  // Straight-ahead front-facing beard archetypes (4x2 = 8 archetypes, extracted from peach mannequins)
  const frontBeards=blank(4*256,2*256)
  cells('v2/front-beards',4,2).forEach((p,i)=>{
    const tile=square(i,4,256)
    const skin=box(p.pic,p,peach)
    if(!skin)throw Error('Missing front beard mannequin '+i)
    const scale=94/skin.w
    const faceCx=skin.x+skin.w*.5-p.x
    const faceTop=skin.y-p.y
    const y0=tile.y+48
    draw(frontBeards,p,tile.x+128-faceCx*scale,y0-faceTop*scale,scale,(r,g,b,u,v)=>{
      const rel=(v*p.h-faceTop)*scale
      if(rel<48)return null
      // Preserve brass clasps on braided dwarf beard (index 7) without catching chin skin
      if(i===7&&rel>124&&!peach(r,g,b)&&r>110&&g>80&&b<95)return [r,g,b]
      return ink(r,g,b)
    },tile,2)
  })
  save('front-beards',frontBeards)
}
// A peg sometimes has a dark border or a glint that survives a chroma
// test. Register the connected garment so no detached mark can move the
// collar or the sole line. Ignore specks belonging to the next cell.
function largestComponent(part,isolate=false){
  const {pic,x,y,w,h}=part
  const seen=new Uint8Array(w*h), queue=new Int32Array(w*h)
  for(let i=0;i<seen.length;i++){
    const k=pixels(pic,x+i%w,y+Math.floor(i/w)),a=pic.data
    if(a[k+3]<136||marker(a[k],a[k+1],a[k+2]))seen[i]=1
  }
  let largest=0, bounds, component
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
    if(n>largest){
      bounds=rect(x+left,y+top,right-left+1,bottom-top+1)
      largest=n
      if(isolate)component=queue.slice(0,n)
    }
  }
  if(!bounds)throw Error('No connected pixels in cell '+[x,y])
  if(isolate){
    // A neighboring ear or nose can enter the rectangular crop without
    // touching this head. Only the connected drawing belongs in its tile.
    seen.fill(0)
    for(const i of component)seen[i]=1
    for(let i=0;i<seen.length;i++)if(!seen[i])pic.data[pixels(pic,x+i%w,y+Math.floor(i/w))+3]=0
  }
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
    // Also compile headless sitting & sit-down garment sheet (4x4 = 16 tiles at 384x384).
    // Collar stays registered at (192, 60) with uniform anatomical scale from pose 0 (254px)
    // so PartnerTailor keeps head size & shoulder width 100% consistent while lowering onto a seat!
    const sitParts=cells('v2/sit-'+key,4,4)
    const sitFigures=sitParts.map((part,i)=>{
      const {pic}=part
      const top=rect(part.x,part.y,part.w,Math.floor(part.h*.24))
      const peg=box(pic,top,marker)
      const figure=largestComponent(part)
      if(figure.h<part.h*.55)throw Error('No continuous sit garment on '+key+' '+i)
      while(figure.h>part.h*.55){
        const edge=box(pic,rect(figure.x,figure.y,figure.w,1),(r,g,b)=>!marker(r,g,b))
        if(edge?.n>=6)break
        figure.y++;figure.h--
      }
      const line=box(pic,rect(figure.x,figure.y,figure.w,Math.round(figure.h*.05)))
      const collar=peg&&Math.abs(peg.x-line.x)<part.w*.38?peg:line
      return {pic,figure,anchor:collar.x+collar.w/2}
    })
    const sitKit=blank(384*4,384*4)
    const refScale=254/sitFigures[0].figure.h
    sitFigures.forEach(({pic,figure,anchor},i)=>{
      const tile=square(i,4,384)
      // Keep constant anatomical scale, clamping only if boots would exceed y=320
      const scale=Math.min(refScale,260/figure.h)
      draw(sitKit,{pic,...figure},tile.x+192-(anchor-figure.x)*scale,tile.y+60,scale,
        (r,g,b)=>marker(r,g,b)?null:[r,g,b],tile)
    })
    save('sit-'+key,sitKit)
    // Also compile TRUE hand-painted 8-frame Walk & Run breakdown poses (4x6 = 24 tiles at 384x384):
    // Rows 0..2 = Walk Down/Recoil & High/Push-Off (Front, Side, Rear)
    // Rows 3..5 = Run Down/Absorb & Airborne/Flight (Front, Side, Rear)
    const midMarker=(r,g,b)=>marker(r,g,b)||(r>135&&b>135&&r>g+14&&b>g+10)
    const midKit=blank(384*4,384*6)
    const midParts=[...cells('v2/walk-mid-'+key,4,3),...cells('v2/run-mid-'+key,4,3)]
    midParts.forEach((part,i)=>{
      const tile=square(i,4,384),{pic}=part
      const top=rect(part.x,part.y,part.w,Math.floor(part.h*.22))
      const peg=box(pic,top,midMarker)
      const figure=largestComponent(part)
      if(figure.h<part.h*.60)throw Error('No continuous mid garment on '+key+' '+i)
      while(figure.h>part.h*.60){
        const edge=box(pic,rect(figure.x,figure.y,figure.w,1),(r,g,b)=>!midMarker(r,g,b))
        if(edge?.n>=20)break
        figure.y++;figure.h--
      }
      const line=box(pic,rect(figure.x,figure.y,figure.w,Math.round(figure.h*.04)))
      const collar=peg&&Math.abs(peg.x-line.x)<part.w*.38?peg:line
      const anchor=collar.x+collar.w/2
      draw(midKit,{pic,...figure},tile.x+192-(anchor-figure.x)*260/figure.h,tile.y+60,260/figure.h,
        (r,g,b)=>midMarker(r,g,b)?null:[r,g,b],tile)
    })
    save('mid-'+key,midKit)
  }
}
// Independent, hand-drawn upper-body and head poses. The six gestures
// share the same planted stance so the feet cannot slide during a reply.
// Three columns of two rows of 192x240, followed by five 64px heads.
function compileSocial(){
  const middle=['0-33','1-22','0-28','1-7','0-9','1-4']
  for(const person of collectCast()){
    const {type,index,head,dye}=person
    const sea=type.startsWith('sea'),rows=sea?3:4
    const key=type+'-'+Math.floor(index/rows)
    const group=person.group??(sea?'crew':type)
    const id=actorId(person)
    const actor={group,head,dye,joint:person.joint}
    const poses=group==='folk'?folkPoses('talk',head):group==='dwarf'?dwarfPoses('talk',head,6):cells('v2/talk-'+key,6,rows).slice(index%rows*6,index%rows*6+6)
    save('social-'+id,registerPoses(actor,poses))
    // The person at the apex faces both partners. Never rotate a head
    // through 120 degrees on top of a sideways collar.
    const center=middle.indexOf(id)
    if(center>=0){
      const row=center%3*6
      const front=cells(center<3?'v2/straight-deck':'v2/straight-town',6,3)
      if(group==='dwarf'){
        const set=dwarfPoses('guard',head+1)
        save('center-'+id,registerPoses(actor,[...set,set[1],set[0]],true))
      }else save('center-'+id,registerPoses(actor,front.slice(row,row+6),true))
    }
  }
}
function registerPoses({group,head,dye,joint=[socket.x,socket.y]},poses,front=false){
  const out=blank(576,544)
  const bodies=blank(1088,544)
  let neck=0
  // A dwarf's resting hands reach below the belt. Keep the entire
  // gesture down to the boots, sharing only the feet across poses.
  const seam=group==='dwarf'?201:group==='folk'&&head>=4?205:168
  const planted=seam===168?0:2
  const pegs=[]
  for(const [i,pose] of poses.entries()){
    drawBody(bodies,i,pose,null,null,skinFor(group,head),dye,{gesture:i,front,rig:{group,head}})
    const src=square(i,4,272)
    const peg=pose.pin?{center:src.x+136+pose.pin[2],width:pose.pin[3]}:measureNeck(bodies,src.x+136,src.y+socket.y,group)
    neck=Math.max(neck,peg.width)
    pegs.push({left:peg.center-joint[0],top:src.y})
  }
  for(const [i,p] of pegs.entries()){
    const dx=i%3*192,dy=Math.floor(i/3)*240,feet=pegs[planted]
    PNG.bitblt(bodies,out,p.left,p.top,192,seam,dx,dy)
    PNG.bitblt(bodies,out,feet.left,feet.top+seam,192,240-seam,dx,dy+seam)
  }
  for(let i=0;i<5;i++){
    const part=drawing(group,head,i)
    const tile=registeredHead(part,group,head,i,neck,front)
    featherThroat(tile,group,head,i,neck,(x,y)=>{
      // Every gesture must cover the joint, even after a mirrored turn.
      for(let j=0;j<6;j++)for(const col of [x,63-x]){
        const px=j%3*192+joint[0]+col-socket.headX
        const py=Math.floor(j/3)*240+joint[1]+y-socket.headY
        if(out.data[pixels(out,px,py)+3]!==255)return false
      }
      return true
    })
    PNG.bitblt(tile,out,0,0,64,64,i*64,480)
    contactAt(out,i*64+socket.headX,480+socket.headY,neck)
  }
  return out
}
// One row per identity. Measure the nape across views, independent of
// outlying ears, tied bandannas, beaks and beard tips. Each row stores
// height, then six horizontal pivots followed by six vertical pivots.
const turns={
 gnome:[
  [45,48,48,50,47,46,43, 84,82,87,78,82,74],
  [45,52,52,50,49,49,45, 83,83,85,77,81,71],
  [46,50,50,50,46,47,43, 84,84,85,76,82,72],
  [46,46,46,50,42,42,39, 83,83,85,76,82,72],
  [46,52,52,50,48,49,43, 85,85,85,78,84,71],
  [46,49,49,50,45,46,42, 84,84,86,77,82,72]],
 dwarf:[
  [55,43,43,50,39,40,38, 72,72,73,68,72,65],
  [51,55,55,50,52,51,48, 76,76,78,71,74,70],
  [56,46,46,50,46,43,41, 65,65,67,62,60,60],
  [54,44,44,50,42,42,38, 72,72,73,68,72,64],
  [51,54,54,50,49,49,45, 76,76,77,71,76,69],
  [51,52,52,50,49,48,44, 77,77,76,72,76,69]],
 visitors:[
  [46,45,45,50,44,42,40, 82,82,84,79,81,76],
  [45,45,45,50,44,42,40, 82,82,84,79,81,76],
  [45,48,49,50,44,48,40, 82,78,86,73,82,72],
  [45,51,51,50,47,49,43, 73,71,78,71,73,73],
  [45,39,39,50,38,38,36, 80,80,82,77,80,73],
  [45,39,39,50,38,38,36, 80,80,82,77,80,73]],
 folk:[
  [50,44,44,50,42,40,39, 82,82,81,75,80,72],
  [50,44,44,50,42,40,39, 82,82,81,75,80,72],
  [49,39,39,50,39,38,35, 79,79,81,75,72,72],
  [49,39,39,50,39,38,35, 79,79,81,75,79,72],
  [44,30,30,50,30,32,32, 69,69,77,67,69,65],
  [44,30,30,50,30,32,32, 69,69,77,67,69,65],
  [44,46,46,50,44,45,42, 84,80,85,78,82,73],
  [44,46,46,50,44,45,42, 84,84,85,78,82,73]],
 travelers:[
  [43,43,43,50,40,41,38, 80,80,80,73,79,69],
  [43,43,43,50,40,41,38, 80,80,80,73,79,69],
  [51,47,47,50,46,46,42, 77,77,80,74,77,69],
  [45,45,45,50,44,43,40, 80,80,82,74,79,69],
  [44,46,46,50,44,45,42, 84,80,85,78,82,73],
  [44,46,46,50,44,45,42, 84,84,85,78,82,73]]
}
function drawing(group,head,view){
  const n=view==='D'?5:view
  if(group==='visitors'&&(head===2||head===3)){
    const part=cells('v2/cast-goblins',6,2)[(head-2)*6+n]
    return part.clean??={...part,...largestComponent(part,true)}
  }
  if(turns[group]){
    const part=group==='folk'&&head>=6?cells('v2/cast-automata',6,2)[(head-6)*6+n]:
      cells(group==='folk'?'v2/folk-turns':'v2/cast-'+group,6,6)[head*6+n]
    return part.clean??={...part,...largestComponent(part)}
  }
  const key=n?'v2/'+group+'-'+['','speak','front','glance','profile','bend'][n]:group+'-heads'
  return cells(key,group==='crew'?6:5,group==='crew'?3:4)[head]
}
function sampleCoat(tile,head){
  // Fur, green skin and plumage have different value ranges. Sample the
  // same individual for hands and nape even when the beak turns away.
  const colors=[]
  for(let y=21;y<=39;y++)for(let x=21;x<=40;x++){
    const k=pixels(tile,x,y)
    if(tile.data[k+3]===255)colors.push([...tile.data.subarray(k,k+3)])
  }
  colors.sort((a,b)=>a[1]-b[1])
  return colors[Math.floor(colors.length*(head>=4?.75:.65))]
}
function registeredHead(part,group,head,i,neck,front){
  if(turns[group]){
    const view=i==='D'?5:i
    const row=turns[group][head]
    const tile=blank(64,64)
    const sx=row[1+view]/100,sy=row[7+view]/100
    const scale=Math.min(row[0]/part.h,30/(part.w*Math.max(sx,1-sx)),43/(part.h*sy),17/(part.h*(1-sy)))
    const x=socket.headX-sx*part.w*scale,y=socket.headY-sy*part.h*scale
    draw(tile,part,x,y,scale,null,rect(0,0,64,64),3)
    return tile
  }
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
  for(const {type,index,head,shift,slot,dye,group='crew'} of collectCast()){
    if(!type.startsWith('sea'))continue
    const kit=group==='dwarf'?dwarfPoses('guard',head):cells('v2/guard-'+type+'-'+Math.floor(index/3),4,3).slice(index%3*4,index%3*4+4)
    const sheet=blank(1088,272)
    const face=drawing(group,head,0)
    const rig={group,head,view:0}
    for(let i=0;i<4;i++){
      const body=kit[i]
      drawBody(sheet,i,{...body,...largestComponent(body)},face,headFit.crew[head],skinFor(group,head),dye,{rig})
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
// Keep the same painterly shading on coats in the cast book and Unreal.
// Rows are fur colors. Columns are the original 8-bit value after
// adjusting for the source coat. Zero selects the original painted face.
function coatTable(){
  const {coats}=globalThis.CastSpecies
  const table=blank(256,Object.keys(coats).length)
  for(const [i,color] of Object.values(coats).entries()){
    if(!color)continue
    for(let v=0;v<256;v++){
      const k=pixels(table,v,i)
      for(let c=0;c<3;c++){
        const base=parseInt(color.slice(c*2,c*2+2),16)
        const light=i===14?.83:i===1?.27:.56
        table.data[k+c]=byte(v<144?12+(base-12)*v/144:base+(255-base)*light*(v-144)/111)
      }
      table.data[k+3]=255
    }
  }
  return table
}
// Repaint the fur layer in value space. Retain the original black
// contours, white bibs, calico patches, pink ear leather and eye glints.
function catCoat(source,coat,table,house=false,body=false,rear=false){
  const out=blank(source.width,source.height),p=out.data
  source.data.copy(p)
  for(let y=0;y<out.height;y++)for(let x=0;x<out.width;x++){
    const k=pixels(out,x,y)
    if(!p[k+3])continue
    const r=p[k],g=p[k+1],b=p[k+2],value=(r+2*g+b)/4
    const f=3*Math.floor(y/256)+Math.floor(x/256)%3
    let v=value
    if(body){
      const u=x%272,h=y%272,male=y<816
      // Arms, paws, hocks and the long hanging tail surround the jacket.
      if(h<178&&u>=118&&u<155&&h>94)continue
      if(h<177&&(male?(r-g<9||g-b<16||g<r*.63):Math.max(r,g,b)-Math.min(r,g,b)>34))continue
      if(h<194&&u>=122&&u<152&&value<89)continue
      v=male?value:value*1.24
    }else{
      if(!rear&&(b>r+18||g>r+12||r>g+15&&b>g||value<12))continue
      if(!rear&&y%256>91&&y%256<115&&g>b+28&&g>r*.76)continue
      if(house&&f>=6&&f<=11&&value>145&&r-b<47)continue
      if(house&&[9,10,11].includes(f)&&r-b>42&&r>g*1.24)continue
      const ref=house?[49,88,202,104,150,141,74,151,106,148,78,142,79,105,139][f]:[145,100,153,139,184][Math.floor(f/3)]
      v=value<ref?(value-12)*144/(ref-12):144+(value-ref)*111/(255-ref)
    }
    const index=pixels(table,byte(v),coat)
    p[k]=table.data[index];p[k+1]=table.data[index+1];p[k+2]=table.data[index+2]
  }
  return out
}
function compileSpecies(){
  const study=new URL('../../Harbour/Saved/Agent/CastStudy/',import.meta.url)
  mkdirSync(study,{recursive:true})
  function exportStudy(name,image){
    const png=PNG.sync.write(image)
    writeFileSync(new URL('review-anchored-'+name+'.png',output),png)
    writeFileSync(new URL(name+'.png',study),png)
  }
  const table=coatTable()
  const {coats,domesticColors,wildColors}=globalThis.CastSpecies
  for(const [k,id] of [...species,'house'].entries()){
    const base=blank(1536,1280),back=blank(1536,1280)
    const heads=cells('v2/creator-'+(id==='goblin'?'goblin-fierce':id),6,5)
    const cat=id==='catfolk'||id==='house'
    const rearName=cat?'rear-catfolk':id==='goblin'?'rear-goblin':k<3?'rear':'otherrear'
    const rear=cells('v2/creator-'+rearName,6,5)
    for(let i=0;i<30;i++){
      const t=square(i,6,256)
      // Goblins have one cut per portrait. Both Catfolk bodies use the
      // same 15 patterns per collection, house cats in the left columns.
      const rowStart=6*Math.floor(i/6)
      const reverse=rear[id==='goblin'?i:cat?rowStart+i%3+(id==='house'?0:3):
        rowStart+2*(k%3)+Number(i%6>=3)]
      for(const [pic,source] of [[base,heads[i]],[back,reverse]]){
        if(cat&&pic===back&&i%6>=3){
          // Reuse the exact pixels. Rounding the sampler at a different
          // atlas offset can move fine fur highlights by one texel.
          PNG.bitblt(back,back,t.x-3*256,t.y,256,256,t.x,t.y)
          continue
        }
        const part=source.clean??={...source,...largestComponent(source,pic===base&&id==='goblin')}
        const s=108/Math.max(part.h,part.w)
        // The rear attachment point is the nape. Register the tie on
        // each low ponytail and the root of the plait, leaving the ends
        // below the collar. Measurements are in the scaled 256px tile.
        const drop=pic===back&&id==='goblin'?({1:23,7:23,13:23,16:22,25:15}[i]??0):0
        draw(pic,part,t.x+128-part.w*s/2,t.y+158+drop-part.h*s,s,null,t,3)
      }
    }
    exportStudy('base-'+id,base)
    exportStudy('rear-'+id,back)
    if(cat){
      for(let i=1;i<Object.keys(coats).length;i++){
        exportStudy('base-'+id+'-'+i,catCoat(base,i,table,id==='house'))
        exportStudy('rear-'+id+'-'+i,catCoat(back,i,table,id==='house',false,true))
      }
    }
    const row=anatomy.indexOf(id)
    if(row>=0){
      // Front, travel and rear bodies share the same foot contact. The
      // shell opening is forward of and lower than the other napes.
      const bodies=blank(1088,1632)
      for(let sex=0;sex<2;sex++)for(const [pose,key] of ['talk','walk','rear'].entries()){
        const head=row*2+sex,parts=folkPoses(key,head)
        for(let i=0;i<4;i++)
          drawBody(bodies,sex*12+pose*4+i,parts[pose?i:0],null,null,null,0,{rig:{group:'folk',head}})
      }
      exportStudy('body-'+id,bodies)
      if(id==='robot'||id==='turtlefolk'){
        // Each additional art sheet has two designs. Each design has
        // a front stride and a rear stride. Use the planted first pose
        // for portraits and keep the original row numbering for saves.
        const key='v2/'+id+'-designs',sheet=read(key)
        if(id==='turtlefolk'){
          // The paper matte is partly opaque. Reject it during atlas
          // import, including the pale spaces between claws and legs.
          const d=sheet.data
          for(let i=0;i<d.length;i+=4)
            if(d[i+2]>184&&d[i]-d[i+2]<22)d[i+3]=0
        }
        const poses=cells(key,4,4),variants=blank(1088,1632)
        for(let row=0;row<2;row++)for(let pose=0;pose<3;pose++)for(let i=0;i<4;i++){
          const part=poses[row*8+(pose===2?4:0)+(pose?i:0)]
          const body={...part,...largestComponent(part)}
          if(id==='turtlefolk'){
            // Locate the center of the projecting neck on each drawing.
            const line=box(sheet,rect(body.x,body.y+Math.round(body.h*.10),body.w,3))
            body.pin=[(line.x+line.w-body.x-body.h*.044)/body.w,25,30,16]
          }
          drawBody(variants,row*12+pose*4+i,body,null,null,null,0,{rig:{group:'folk'}})
        }
        exportStudy('body-'+id+'-designs',variants)
      }
      if(id==='catfolk')for(let i=1;i<Object.keys(coats).length;i++)
        exportStudy('body-catfolk-'+i,catCoat(bodies,i,table,false,true))
    }
  }
  const catalog={
    species:species.map(id=>({id,scale:worldScale[id],shape:[1,1],portraits:faces(id),
      ...(id==='catfolk'?{domestic:globalThis.CastSpecies.house,coats:Object.keys(coats),
        defaultCoats:[...wildColors.flatMap(c=>[c,c,c]),...domesticColors]}:{}),
      ownBody:anatomy.includes(id),
      skin:['ffe0c8','fbd0ac','f3bd92'],lineages:[],
      traits:[id==='robot'?'Powered by crystal energy':'Cartyx', 'Appearance preview']})),
    castScale:Object.fromEntries(collectCast().filter(a=>!a.sample&&a.group).map(a=>[actorId(a),worldScale[a.kind]]))
  }
  writeFileSync(new URL('Species.json',study),JSON.stringify(catalog,null,2)+'\n')
}
function compileTrims(){
  const study=new URL('../../Harbour/Saved/Agent/CastStudy/',import.meta.url)
  mkdirSync(study,{recursive:true})
  const beards=read('v2/preview/review-beards')
  for(const kind of Object.keys(landmarks)){
    const atlas=shortBeards(kind,read('v2/preview/review-base-'+kind),beards,blank)
    const png=PNG.sync.write(atlas),name='trims-'+kind+'.png'
    writeFileSync(new URL('review-anchored-'+name,output),png)
    writeFileSync(new URL(name,study),png)
  }
}
const actions=anchors?{people:compilePeople,social:compileSocial,guard:compileGuard,species:compileSpecies,trims:compileTrims}:review?{
  dialogue:compileDialogue,
  guard:compileGuard,
  social:compileSocial,
  party:compileParty,people:compilePeople,
  heads:()=>buildPortraits({dir:output,output,blank,cells,draw,box,rect,square,save,kinds,styles,ink,peach})
}:{heads:compileHeads,back:compileBack,party:compileParty,people:compilePeople,clothes:compileClothes}
const tasks=process.argv.slice(2).filter(t=>t!=='--review'&&t!=='--anchors')
for(const [task,action] of Object.entries(actions)){
  if(tasks.length&&!tasks.includes(task))continue
  cache.clear()
  action()
  console.log('Built',task)
}
