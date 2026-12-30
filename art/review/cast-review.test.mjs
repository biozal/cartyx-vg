import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {PNG} from 'pngjs'
import './conversation.js'
import './sailor-gear.js'
import './cast-species.js'
import {skinColor} from './skin-palette.mjs'
import {workPose} from './work-poses.mjs'
import {styles} from './harbor-cast.mjs'
import {landmarks} from './beard-fit.mjs'
import {trimFit} from './short-beards.mjs'
const {pose,group,scripts}=globalThis.HarborTalk
const original=new URL('../../Harbour/Plugins/CartyxPartner/Resources/Quay/',import.meta.url)
const preview=new URL('harbor-v2/preview/',import.meta.url)
const getJSON=(dir,name)=>JSON.parse(readFileSync(new URL(name+'.json',dir)))
const cast=getJSON(original,'cast')
const anchored=process.env.ANCHOR_CAST==='1'
const roster=globalThis.CastSpecies
const residents=anchored?cast.map(roster.identity):cast
const library=anchored?roster.samples:[]
if(anchored)test('Short facial hair follows 120 jaws, clears the nose and stays between the tusks',()=>{
 assert.deepEqual([0,9,12].map(i=>styles[i]),['Designer stubble','Toothbrush','Pyramid'])
 let count=0
 for(const kind of Object.keys(landmarks)){
  const heads=image('base-'+kind),src=image('anchored-trims-'+kind)
  assert.deepEqual([src.width,src.height],[336,1080])
  for(let f=0;f<15;f++){
   const {lip,y,gap,near,far}=trimFit(kind,f)
   const widths=[]
   for(let col=0;col<3;col++){
    const label=kind+' '+f+' column '+col
    const rows=new Map()
    let min=256,max=0
    for(let v=88;v<160;v++)for(let u=70;u<182;u++){
     const i=((f*72+v-88)*src.width+col*112+u-70)*4
     if(!src.data[i+3])continue
     const j=((Math.floor(f/3)*256+v)*heads.width+f%3*256+u)*4
     assert.ok(heads.data[j+3]&&heads.data[j-1]&&heads.data[j+7],label+' detached')
     assert.ok(src.data[i+2]>src.data[i+1]+4&&src.data[i+2]>src.data[i]+4,label+' hair dye')
     if(col===0)assert.ok(src.data[i+3]<200,label+' opaque skin')
     else{
      assert.ok(v>=y-gap&&v<=y+5&&u>lip-near&&u<lip+far,label+' outside lip')
      rows.set(v,1+(rows.get(v)??0))
     }
     min=Math.min(min,u);max=Math.max(max,u)
    }
    assert.ok(min<lip&&max>lip,label+' off center')
    widths.push(max-min+1)
    if(col===2)assert.ok(rows.get(y)>rows.get(y-gap),label+' missing taper')
   }
   assert.ok(widths[0]>widths[2]&&widths[2]>widths[1],kind+' '+f)
   count++
  }
 }
 assert.equal(count,120)
})
function image(key,prior=false){
 const variant=anchored&&/^(social|guard|center|cast)-/.test(key)?'anchored-':''
 return PNG.sync.read(readFileSync(new URL((prior?'':'review-'+variant)+key+'.png',prior?original:preview)))
}
if(anchored)test('Mixed Boston shifts keep the six other species in a separate regional library',()=>{
 for(const shift of [0,1]){
  const people=residents.filter(p=>p.shift===shift)
  for(const [kind,count] of [['human',24],['gnome',3],['dwarf',3]]){
   const members=people.filter(p=>p.kind===kind)
   assert.equal(members.length,count,kind)
   assert.ok(members.some(p=>p.type.startsWith('sea')))
   assert.ok(members.some(p=>!p.type.startsWith('sea')))
  }
 }
 assert.equal(library.length,12)
 assert.equal(new Set(library.map(p=>p.sample)).size,12)
 for(const id of roster.species)assert.equal(library.filter(p=>p.kind===id).length,2)
})
if(anchored)test('All NPC work, walk and guard frames have a solid join beneath the displayed pivot',()=>{
 let frames=0
 for(const {type,shift,slot,sample} of [...residents,...library]){
  for(const kind of type.startsWith('sea')?['cast','guard']:['cast']){
   const key=kind+'-'+(sample??shift+'-'+slot)
   const src=image(key),points=image('pinned-'+key)
   for(let top=0;top<src.height;top+=272)for(let left=0;left<src.width;left+=272){
    let center
    for(let y=top+76;y<top+145&&!center;y++)for(let x=left+117;x<left+177;x++){
     const k=4*(y*src.width+x)
     if(points.data.readUInt32BE(k)===0xffffffff&&points.data.readUInt32BE(k-8)===0x53f6f4ff&&
       points.data.readUInt32BE(k+8)===0x53f6f4ff){center=[x,y];break}
    }
    assert.ok(center,[key,top,left].join(' '))
    const [cx,cy]=center
    for(let v=-2;v<4;v++)for(let u=-2;u<=2;u++)
     assert.ok(src.data[4*((cy+v)*src.width+cx+u)+3],[key,top,left,u,v].join(' '))
    frames++
   }
  }
 }
 assert.equal(frames,(60+library.length)*20+2*4+18*4)
})
const size=a=>new Set(a).size
if(anchored)test('Both body selections have distinct complete portraits with independent cat coat dyes',()=>{
 const sheets=[...roster.species,'house']
 for(const name of sheets){
  const src=image('anchored-base-'+name)
  const tiles=Array.from({length:30},(_,i)=>region(src,i%6*256,Math.floor(i/6)*256,256,256))
  assert.ok(tiles.every(t=>t.count>2400&&!t.edge),name)
  assert.equal(size(tiles.map(t=>t.hash)),30,name)
 }
 const colors=Object.keys(roster.coats)
 assert.equal(roster.house.length,15)
 assert.ok(colors.length>=17)
 for(const layer of ['base-house','base-catfolk','body-catfolk','rear-catfolk','rear-house']){
  const hashes=colors.slice(1).map((_,i)=>{
   const pic=image('anchored-'+layer+'-'+(i+1))
   return region(pic,0,0,256,256).hash
  })
  assert.equal(size(hashes),colors.length-1,layer)
 }
})
if(anchored)test('Hair comparison covers both bodies and all rear portraits including low Goblin ties',()=>{
 for(const id of [...roster.species,'house']){
  const rear=image('anchored-rear-'+id)
  const hashes=[]
  for(let i=0;i<30;i++){
   const x=i%6*256,y=Math.floor(i/6)*256
   const tile=region(rear,x,y,256,256)
   assert.ok(tile.count>2400&&!tile.edge,id+' '+i)
   hashes.push(tile.hash)
   if(id==='goblin'){
    // All heads must cover the throat above the shared nape anchor.
    assert.equal(region(rear,x+108,y+130,40,6).count,240,id+' nape '+i)
    if([1,7,13,16,25].includes(i))assert.ok(region(rear,x+100,y+158,56,24).count>100,'tie '+i)
   }
  }
  assert.equal(size(hashes),id==='goblin'?30:['catfolk','house'].includes(id)?15:10,id)
 }
})
function region(p,x,y,w,h){
 let count=0,hash=0,edge=false
 for(let j=0;j<h;j++){
  let k=((y+j)*p.width+x)*4
  for(let i=0;i<w;i++,k+=4){
   if(!p.data[k+3])continue
   count++;hash=Math.imul(hash^p.data.readUInt32BE(k)^i^j,16777619)
   if(!i||!j||i===w-1||j===h-1)edge=true
  }
 }
 return {count,hash,edge}
}
test('Each exchange has one speaker, two listeners, and a gaze handoff before each reply',()=>{
 for(const [s,lines] of scripts.entries()){
  const count=lines.reduce((sum,line)=>sum+line[2],0)
  const gestures=new Set(),speakers=new Set()
  for(let t=0;t<count;t++){
   const {people,who,next,remaining}=group(t,s)
   assert.equal(people.filter(p=>p.talk).length,1)
   assert.ok(people[who].talk)
   speakers.add(who)
   for(const [i,p] of people.entries()){
    gestures.add(p.name)
    assert.notEqual(p.target,i)
    assert.ok(p.hands>=0&&p.hands<6&&p.head>=0&&p.head<5)
    if(!p.talk)assert.notEqual(p.head,1,'listening mouth should be closed')
   }
   if(remaining===1){
    assert.equal(group(t+1,s).who,next)
    assert.equal(people[who].target,next)
    assert.equal(people[who].hands,0)
    assert.equal(people[3-who-next].target,next)
   }
  }
  assert.equal(gestures.size,8)
  assert.equal(speakers.size,3)
 }
 for(const talking of [false,true]){
  const cycles=Array.from({length:4},(_,i)=>Array.from({length:24},(_,t)=>{
   const {hands,head}=pose(talking,i,t,24)
   return [hands,head].join(',')
  }))
  assert.equal(size(cycles.map(a=>a.join('|'))),4)
  for(const cycle of cycles)assert.ok(size(cycle)>=(talking?3:2))
 }
})
test('Every sailor and resident has six separate empty-hand poses, planted feet and five head views',()=>{
 for(const {shift,slot,sample,group,head,joint=[96,88]} of [...residents,...library]){
  const id='social-'+(sample??shift+'-'+slot),p=image(id)
  assert.deepEqual([p.width,p.height],[576,544])
  const heads=[],hands=[],feet=[]
  for(let i=0;i<6;i++){
   const x=i%3*192,y=Math.floor(i/3)*240
   const seam=group==='dwarf'?201:group==='folk'&&head>=4?205:168
   hands.push(region(p,x,y,192,seam).hash)
   feet.push(region(p,x,y+seam,192,240-seam).hash)
   assert.ok(!region(p,x,y,192,240).edge,id+' clipped body '+i)
   assert.ok(region(p,x+joint[0]-4,y+joint[1],8,7).count>0,id+' collar '+i)
   if(i>=5)continue
   const part=region(p,i*64,480,64,64)
   assert.ok(part.count>530&&!part.edge,id+' head '+i+' pixels '+part.count)
   heads.push(part.hash)
  }
  assert.equal(size(heads),5,id)
  assert.equal(size(hands),6,id)
  assert.equal(size(feet),1,id)
 }
})
test('Multiple work head drawings, with level horizon scans and low work cues only where called for',()=>{
 for(const {type,index,slot,shift} of cast){
  const id='cast-'+shift+'-'+slot,p=image(id)
  const cues=Array.from({length:8},(_,i)=>workPose(type,index,i))
  assert.ok(size(cues.map(c=>c.key))>=2,id)
  if(slot===32||type==='men'&&index===17){
   assert.deepEqual(new Set(cues.map(c=>c.key)),new Set('LCRP'))
  }
  if(slot===31)assert.ok(cues.filter(c=>c.key==='D').length>=5)
  assert.deepEqual([p.width,p.height],[1088,272*(slot===15?6:5)])
  const frames=slot===15?[16,17,18,19]:[8,9,10,11,12,13,14,15]
  const heads=frames.map(f=>{
   const x=f%4*272,y=Math.floor(f/4)*272
   assert.ok(!region(p,x,y,272,272).edge,id+' edge '+f)
   assert.ok(region(p,x,y+223,272,7).count>0,id+' boots '+f)
   return region(p,x+90,y+32,108,72).hash
  })
  assert.ok(size(heads)>=3,id)
 }
})
test('Both new companion sets have 28 distinct drawings',()=>{
 for(const who of ['sandra','joey']){
  const p=image(who)
  const frames=Array.from({length:28},(_,i)=>region(p,i%4*272,Math.floor(i/4)*272,272,272))
  assert.equal(size(frames.map(f=>f.hash)),28)
  assert.ok(frames.every(f=>f.count>1000&&!f.edge))
 }
})
test('All earlier faces remain, plus 108 new portraits and a foreground horn layer for every tiefling',()=>{
 for(const {id} of getJSON(new URL('../',original),'Catalog').species){
  const old=image('base-'+id,true),p=image('base-'+id)
  assert.ok(old.data.equals(p.data.subarray(0,old.data.length)))
  const tiles=Array.from({length:30},(_,i)=>region(p,i%6*256,Math.floor(i/6)*256,256,256))
  assert.equal(size(tiles.map(t=>t.hash)),30,id)
  assert.ok(tiles.every(t=>!t.edge&&t.count>3500),id)
 }
 for(const horns of [image('horns'),image('reverse-horns')]){
  for(let i=0;i<30;i++)assert.ok(region(horns,i%6*256,Math.floor(i/6)*256,256,256).count>200,'horns '+i)
 }
})
test('Only two dwarf beard designs change, and all 1,968 extra face fits have clear borders',()=>{
 const old=image('jaw-dwarf',true),revised=image('jaw-dwarf')
 const options=getJSON(preview,'review-styles').beards
 assert.equal(size(options),48)
 const check=(p,f,b)=>region(p,(f%3*6+b%6)*160,(Math.floor(f/3)*8+Math.floor(b/6))*168,160,168)
 for(let b=0;b<48;b++){
  const change=b===45||b===47
  assert.equal(options[b]!==styles[b],change)
  for(let f=0;f<9;f++)assert.equal(check(old,f,b).hash!==check(revised,f,b).hash,change)
 }
 let count=0
 for(const {id} of getJSON(new URL('../',original),'Catalog').species){
  if(id==='dragonborn')continue
  const p=image('extra-'+id)
  for(let f=0;f<6;f++)for(let b=0;b<(id==='dwarf'?48:40);b++){
   const part=check(p,f,b)
   assert.ok(part.count>=10&&!part.edge,[id,f,b,part.count].join(' '))
   count++
  }
 }
 assert.equal(count,1968)
})

test('All six gestures overlap the jaw across the measured neck in both directions',async()=>{
 const {socket,measureNeck}=await import('./neck-rig.mjs')
 const centers=['0-33','1-22','0-28','1-7','0-9','1-4']
 let combinations=0
 const keys=[...residents.map(c=>'social-'+c.shift+'-'+c.slot),...centers.map(k=>'center-'+k),...library.map(c=>'social-'+c.sample)]
 for(const key of keys){
  const p=image(key)
  const actor=library.find(c=>key==='social-'+c.sample)??residents.find(c=>key.endsWith('-'+c.shift+'-'+c.slot))
  const {group,joint=[socket.x,socket.y]}=actor
  for(let pose=0;pose<6;pose++){
   const x=pose%3*192+joint[0],y=Math.floor(pose/3)*240+joint[1]
   const peg=actor.joint?{center:x,width:16}:measureNeck(p,x,y,group)
   assert.ok(p.data[4*(y*p.width+x)+3],key+' missing body peg '+pose)
   assert.ok(Math.abs(peg.center-x)<=1,key+' collar '+pose)
   const range=Math.floor(peg.width/2)
   for(let head=0;head<5;head++)for(const sign of [-1,1]){
    combinations++
    for(let j=0;j<3;j++){
     for(let i=0;i<range;i++)for(let side of [-1,1]){
      const u=head*64+socket.headX+(sign*side===1?i:-1-i)
      const v=480+socket.headY+j
      assert.ok(p.data[(v*p.width+u)*4+3],key+' angle '+head+' at '+[i,j,peg.width])
     }
    }
   }
  }
 }
 assert.equal(combinations,3960+library.length*60)
})
if(anchored)test('Dwarf gestures replace the resting hands all the way down to the breeches',()=>{
 for(const id of ['center-0-33','center-0-28',...residents.filter(a=>a.kind==='dwarf').map(a=>'social-'+a.shift+'-'+a.slot)]){
  const sheet=image(id)
  // The old splice at row 168 retained both low hands when arms lifted.
  const lower=i=>region(sheet,i%3*192+16,Math.floor(i/3)*240+168,160,27).hash
  assert.notEqual(lower(0),lower(2),id)
 }
})
if(anchored)test('Robots keep solid metal chest panels in work, travel and conversation frames',()=>{
 const checkPanel=(p,x,y,label)=>{
  let cyan=0,metal=0
  for(let v=y;v<y+42;v++)for(let u=x;u<x+64;u++){
   const i=(p.width*v+u)*4,[r,g,b,a]=p.data.subarray(i,i+4)
   if(a&&g>r+40&&b>r+28&&g>120)cyan++
   if(a&&r>b+42&&r>g&&g>b)metal++
  }
  assert.ok(metal>1000,label+' missing metalwork')
  assert.equal(cyan,0,label+' exposed crystal')
 }
 const bodies=image('anchored-body-robot')
 for(const [sex,actor] of library.filter(a=>a.kind==='robot').entries()){
  const cast=image('cast-'+actor.sample),talk=image('social-'+actor.sample)
  for(let i=0;i<20;i++)checkPanel(cast,i%4*272+116,Math.floor(i/4)*272+103,actor.sample+' work '+i)
  for(let i=0;i<6;i++)checkPanel(talk,i%3*192+76,Math.floor(i/3)*240+103,actor.sample+' gesture '+i)
  for(let i=0;i<12;i++)checkPanel(bodies,i%4*272+116,(sex*3+Math.floor(i/4))*272+103,actor.sample+' body '+i)
 }
})

test('A companion and player alternate all four gestures and reactions and return to rest',()=>{
 const {companions,exchanges,pair}=globalThis.HarborTalk
 assert.deepEqual(companions.map(c=>c.name),['Adam Paquette','Sandra','Joey'])
 for(const companion of companions)for(const [s,lines] of exchanges.entries()){
  let tick=0
  const seen=[new Set(),new Set()]
  for(const [i,[,,duration]] of lines.entries()){
   const {who,next,people}=pair(tick,s,companion)
   assert.equal(people[0].id,companion.id==='guide'?'ranger':'ranger-low')
   assert.equal(people[1].id,companion.id)
   const mouth=new Set(),reaction=new Set()
   for(let f=0;f<duration;f++){
    const cur=pair(tick+f,s,companion)
    assert.equal(cur.turn,i)
    assert.equal(cur.remaining,duration-f)
    assert.ok(cur.people[who].talk&&!cur.people[next].talk&&!cur.people[next].open)
    if(!f||f===duration-1)assert.deepEqual(cur.people.map(p=>p.tile),[0,0])
    mouth.add(cur.people[who].open)
    reaction.add(cur.people[next].tile)
    cur.people.forEach((p,n)=>seen[n].add(p.name))
   }
   assert.equal(mouth.size,2)
   assert.ok(reaction.size>=3)
   tick+=duration
   assert.equal(pair(tick,s,companion).who,next)
  }
  assert.deepEqual(seen.map(g=>g.size),[8,8])
  assert.deepEqual(pair(tick,s,companion),pair(0,s,companion))
 }
})

test('Conversation drawings keep feet planted, collars intact and syllables confined to the lips',()=>{
 for(const id of ['guide','sandra','joey','ranger','ranger-low']){
  const sheet=image('dialogue-'+id)
  assert.deepEqual([sheet.width,sheet.height],[1088,1632])
  const feet=[],drawings=[]
  for(let i=0;i<23;i++){
   const x=i%4*272,y=Math.floor(i/4)*272
   const area=region(sheet,x,y,272,272)
   assert.ok(area.count>6500&&!area.edge,id+' drawing '+i)
   drawings.push(area.hash)
   feet.push(region(sheet,x,y+184,272,88).hash)
   assert.equal(region(sheet,x+134,y+88,4,14).count,56,id+' collar '+i)
   assert.ok(region(sheet,x+98,y+227,76,1).count,id+' baseline '+i)
  }
  assert.equal(size(feet),1,id)
  assert.equal(size(drawings),23,id)
  for(const [index,i] of [1,2,4,5,6,7,14].entries()){
   const j=index+16
   const pixel=(f,x,y)=>sheet.data.readUInt32BE(4*((Math.floor(f/4)*272+y)*sheet.width+f%4*272+x))
   let changed=0
   for(let y=46;y<184;y++)for(let x=52;x<220;x++){
    if(pixel(i,x,y)===pixel(j,x,y))continue
    assert.ok(x>=132&&x<153&&y>=72&&y<=86,id+' moving beyond lips')
    changed++
   }
   assert.ok(changed>=10&&changed<=40,id+' lip motion '+i)
  }
 }
})

test('Both shifts of sailors keep the same grip with separate cutlass and dagger art',()=>{
 const {grips}=globalThis.SailorGear
 const steel=image('sidearms')
 for(const x of [0,128]){
  const item=region(steel,x,0,128,128)
  assert.ok(!item.edge&&item.count>100)
  assert.ok(region(steel,x+61,93,6,6).count)
 }
 const crew=residents.filter(p=>p.type.startsWith('sea'))
 assert.equal(crew.length,18)
 for(const actor of crew){
  const {type,index,shift,slot}=actor
  const sheet=image('guard-'+shift+'-'+slot)
  assert.equal(grips(actor).length,4)
  for(const [i,[x,y]] of grips(actor).entries()){
   assert.ok(!region(sheet,272*i,0,272,272).edge)
   assert.equal(sheet.data[(sheet.width*y+i*272+x)*4+3],255,[type,index,i].join('/'))
  }
 }
})

test('Skin shading spares cloth and only blends a throat over an opaque torso',async()=>{
 const {socket}=await import('./neck-rig.mjs')
 const tone=[160,93,64]
 assert.equal(skinColor(tone,225,213,186,3,10,.07,0,false),null)
 assert.equal(skinColor(tone,191,137,88,11,27,.19,0,false),null)
 const dark=skinColor(tone,190,133,90,0,4,.03,0,false)
 const light=skinColor(tone,232,169,115,0,4,.03,0,false)
 assert.ok(dark[0]<light[0]&&light[0]-dark[0]<8)
 const sheet=image('center-0-33')
 let blended=0
 for(let y=0;y<64;y++)for(let x=0;x<320;x++){
  const a=sheet.data[4*((480+y)*sheet.width+x)+3]
  if(a===0||a===255)continue
  blended++
  for(let i=0;i<6;i++)for(const u of [x%64,63-x%64]){
   const bx=i%3*192+socket.x+u-socket.headX
   const by=Math.floor(i/3)*240+socket.y+y-socket.headY
   assert.equal(sheet.data[4*(by*sheet.width+bx)+3],255)
  }
 }
 assert.ok(blended>8)
})
