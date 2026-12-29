// Rebuild the game's clothing, head layers and motion strips from the artist atlases.
// Run with Node from art/review. No engine, API keys or image service required.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs'
import {PNG} from 'pngjs'
import {townSlots,crewSlots,styles,wardrobe} from './harbor-cast.mjs'
import {fitBeards,landmarks} from './beard-fit.mjs'
const resources=new URL('../../Harbour/Plugins/CartyxPartner/Resources/',import.meta.url)
const dir=new URL('Quay/',resources)
mkdirSync(dir,{recursive:true})
const clamp=(n,a=0,b=255)=>Math.min(b,Math.max(a,n))
const byte=n=>clamp(Math.round(n))
const blank=(w,h)=>new PNG({width:w,height:h})
const cache=new Map()
function read(name){
  if(!cache.has(name)){
    const pic=PNG.sync.read(readFileSync(new URL('./harbor/'+name+'.png',import.meta.url)))
    cache.set(name,pic)
  }
  return cache.get(name)
}
function save(name,art){
  writeFileSync(new URL(name+'.png',dir),PNG.sync.write(art,{deflateLevel:6}))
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
function material(tone,dye){
  return (r,g,b,x,y)=>{
    const peak=Math.max(r,g,b),sat=peak-Math.min(r,g,b)
    // A hand can cross the entire torso while hauling a line. Use the
    // warm orange range of exposed skin and taper into adjacent linen.
    const exposed=ramp(r-g,32,52)*ramp(g-b,15,33)*ramp(r,72,144)*ramp(y,.59,.49)
    if(exposed>0){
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
function drawBody(out,frame,body,face,fit,tone,dye,{lift=1,front=false,step=0,offset=0,peg}={}){
  const tile=square(frame,4,272)
  const {x,y,w,h,pic}=body
  const scale=(140*lift+step+(peg?.[1]??0))/h
  // Find the neck on the first occupied scan lines above the collar.
  let neck=box(pic,rect(x,y,w,Math.max(2,Math.round(h*.026))))
  const px=peg?w/2+peg[0]*h/140:neck.x+neck.w*.5-x
  const at=tile.x+136+offset
  const top=tile.y+228-h*scale
  draw(out,body,at-px*scale,top,scale,material(tone,dye),tile)
  const [cx,cy,size]=fit
  const hs=Math.min(size/face.h,53/face.w)
  draw(out,face,at-cx*face.w*hs+(front?0:2),top+(peg?.[1]??0)+5-cy*face.h*hs,hs,null,tile,3)
}
function outfit(type,index){
  const count=type.startsWith('sea')?3:4,key=type+'-'+Math.floor(index/count)
  const row=index%count
  const walk=cells(key,4,count).slice(4*row,4*row+4)
  const job=cells(key+'-job',4,count).slice(4*row,4*row+4)
  return {walk,job}
}
function resident(type,index,head,dye){
  const {walk,job}=outfit(type,index)
  const group=type.startsWith('sea')?'crew':type, porter=type==='seamen'&&index===0
  const face=cells(group+'-heads',group==='crew'?6:5,group==='crew'?3:4)[head]
  const fit=headFit[group][head],tone=complexions[group][head]
  const art=blank(272*4,272*(porter?6:3))
  const pegs=raisedTools[type+'-'+index]
  const paint=(frame,body,props={},angle=-1)=>{
    if(angle<0)return drawBody(art,frame,body,face,fit,tone,dye,props)
    const view=cells('porters',3,2)[(head===0?0:3)+angle]
    drawBody(art,frame,body,view,[angle===1?.53:.5,angle===2?.94:1,head===0?45:42],tone,dye,props)
  }
  for(let i=0;i<4;i++){
    paint(i,job[0],{step:[0,1,1,0][i],peg:pegs?.[0]})
    paint(4+i,walk[i],{step:i%2?1:-3})
    paint(8+i,job[i],{peg:pegs?.[i]})
  }
  if(porter){
    const haul=cells('freight',4,4)
    for(let i=0;i<4;i++){
      paint(i,haul[i],{step:i%2?1:-3})
      paint(8+i,haul[i+8],{front:true,step:i%2?1:-3},0)
      paint(12+i,haul[i+4],{front:true,step:i%2?1:-3},2)
      paint(16+i,haul[i+12],{lift:[.69,.83,.94,1][i],offset:[18,14,9,0][i]},i<3?1:-1)
      paint(20+i,job[i])
    }
  }
  return art
}
function compilePeople(){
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
  const hair={},faces={}
  for(const sex of ['male','female']){
    const catalog=JSON.parse(readFileSync(new URL('People/'+sex+'/heads.json',resources)))
    hair[sex]=catalog.hair
    faces[sex]=Object.fromEntries(kinds.map(s=>[s,catalog.parts.filter(p=>p.startsWith('faces/'+s+'_')).map(p=>p.split('_')[1])]))
  }
  const data={hair,faces,wardrobe,styles,cast,species:kinds}
  writeFileSync(new URL('harbor-data.js',import.meta.url),'// Generated by build-harbor.mjs for offline review.\nwindow.Boston='+JSON.stringify(data,null,2)+'\n')
  for(let {shift,slot,type,index,head,dye} of cast){
    const image=resident(type,index,head,dye)
    save('cast-'+shift+'-'+slot,image)
  }
  writeFileSync(new URL('cast.json',dir),JSON.stringify(cast,null,2)+'\n')
}
function compileParty(){
  for(const who of ['joey','sandra','guide']){
    const poses=[...cells(who,4,4),...cells(who+'-run',4,3)]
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
const actions={heads:compileHeads,back:compileBack,party:compileParty,people:compilePeople,clothes:compileClothes}
for(const [task,action] of Object.entries(actions)){
  if(process.argv.length>2&&!process.argv.includes(task))continue
  cache.clear()
  action()
  console.log('Built',task)
}
