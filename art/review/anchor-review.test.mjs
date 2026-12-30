import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {PNG} from 'pngjs'
import {generate,target} from './export-anchors.mjs'
import {renderSheet,species} from './anchor-review.mjs'
import {portraitAnchor,monkMale,monkFemale} from './portrait-anchors.mjs'

const pixel=(f,row,x,y)=>4*((row*160+y)*2400+160*f+x)
test('Unreal has the current jaw, socket, lapel and hair landmarks',()=>{
 assert.ok(readFileSync(target,'utf8')===generate(),'Run node export-anchors.mjs and rebuild the CartyxPartner plugin')
})

// Independent of UE's internal overlap checks. Compare the rendered
// boundary and shading, including transparent gaps behind the ear.
// Allow a single rounding level between the two rasterizers.
const verifyUnreal=process.env.UNREAL_HEAD_FIT==='1'
const unreal=name=>PNG.sync.read(readFileSync(new URL('../../Harbour/Saved/Agent/HeadFit-'+name+'.png',import.meta.url)))
function compareJoint(web,game,label,f,row,gameRow,base,bottom){
 assert.equal(game.width,web.width)
 for(let y=base-24;y<=base+bottom;y++)for(let x=58;x<101;x++){
  const a=pixel(f,row,x,y),b=pixel(f,gameRow,x,y)
  for(let c=0;c<4;c++)if(!(Math.abs(web.data[a+c]-game.data[b+c])<=1))
   assert.fail(label+' row '+row+' at '+x+','+y+' channel '+c+' expected '+web.data[a+c]+' got '+game.data[b+c])
 }
}
if(verifyUnreal)test('Unreal Ranger ponytail matches the jaw and neck on all 15 faces',()=>{
 const {ids,atlas}=renderSheet('human','female',{ranger:true})
 const game=unreal('ranger-female')
 // Average, styled. Stop at the Ranger's upper lapel.
 for(const [f,id] of ids.entries())compareJoint(atlas,game,id,f,5,0,114,3)
})
const human=renderSheet('human','male')
for(const race of species)for(const sex of ['male','female'])
test(race+' '+sex+' has anchored jaws for every build and hair state',()=>{
 const female=sex==='female'
 const {ids,atlas,marks}=race==='human'&&!female?human:renderSheet(race,sex)
 const game=verifyUnreal&&unreal(race+'-'+sex)
 assert.equal(atlas.width,2400)
 assert.equal(ids.length,15)
 for(const [f,id] of ids.entries()){
  const {pivot,nape,throat,jaw,scale=1}=portraitAnchor(race,sex,id,f)
  assert.ok(nape[0]<pivot[0]&&pivot[0]<throat[0],id)
  assert.ok(jaw.every(([x],i)=>!i||x>jaw[i-1][0]),id)
  for(let b=0;b<4;b++){
   const cut=race==='dwarf'?3:b
   const {socket}=(female?monkFemale:monkMale)[cut]
   const unit=(female?264:cut%2?266:259)/260
   const x=Math.floor(80+socket[0]*unit),y=Math.floor((female?114:cut%2?112:119)+socket[1]*unit)
   if(race==='gnome'){
    // A pointed ear and both lenses must survive compositing. Compare to
    // the actual bare portrait at this build's scale, including Slim.
    const ratio=scale*(female?monkFemale:monkMale)[b].scale
    const keep=(u,v)=>{
     const px=Math.floor(80+socket[0]*unit+(u-pivot[0])*ratio)
     const py=Math.floor((female?114:b%2?112:119)+socket[1]*unit+(v-pivot[1])*ratio)
     const k=pixel(f,b,px,py)
     assert.equal(atlas.data[k+3],255,id)
     assert.equal(atlas.data.readUInt32BE(k),atlas.data.readUInt32BE(pixel(f,b+4,px,py)),[id,b,u,v].join(' '))
    }
    // Profile V's ear points higher, with the lower edge at (60,108).
    const [earX,earY]=f<9?[73,102]:!female&&f===13?[64,91]:[60,102]
    for(let u=earX;u<earX+10;u++)for(let v=earY;v<earY+7;v++)keep(u,v)
    if(f===2){keep(123,59);keep(151,62)}
    if(female&&f===5)keep(130,100)
    if(!female&&f===7)keep(163,82)
    if(female){
     const top=Math.floor(114+socket[1]*unit-pivot[1]*ratio)
     let above=0
     for(let v=0;v<top;v++)for(let u=0;u<160;u++)above+=atlas.data[pixel(f,b+4,u,v)+3]>0
     assert.ok(above>0,'Bun clipped at the top of '+id)
    }
   }
   for(const row of [b,b+4]){
    if(game)compareJoint(atlas,game,id,f,row,row,female?114:cut%2?112:119,14)
    const k=pixel(f,row,x,y)
    assert.deepEqual([...marks.data.subarray(k,k+4)],[255,255,255,255],id)
    assert.equal(atlas.data[k+3],255,id)
    for(let v=y;v<y+27;v++)for(let u=x-4;u<=x+4;u++){
     const p=pixel(f,row,u,v)
     assert.equal(atlas.data[p+3],255,id)
     assert.equal(marks.data.readUInt32BE(p),marks.data.readUInt32BE(pixel(f,b,u,v)),id)
     if(race==='human'&&!female)assert.equal(atlas.data.readUInt32BE(p),atlas.data.readUInt32BE(pixel(f,b,u,v)),id)
    }
   }
  }
 }
})
test('All gnome cuts fit the gallery and leave the near eye clear',()=>{
 const eyes={
  male:[[117,92],[123,88],[116,87],[118,91],[118,87],[117,85]],
  female:[[115,91],[115,90],[117,91],[110,89],[118,87],[115,90]]
 }
 for(const sex of ['male','female']){
  const locks=PNG.sync.read(readFileSync(new URL('harbor-v2/preview/review-hair-'+sex+'.png',import.meta.url)))
  for(let style=0;style<24;style++){
   const alpha=(x,y)=>locks.data[4*((256*Math.floor(style/6)+y)*locks.width+256*(style%6)+x)+3]
   let minX=256,maxX=0,minY=256,maxY=0
   for(let y=0;y<256;y++)for(let x=0;x<256;x++)if(alpha(x,y)>=160){
    minX=Math.min(minX,x);maxX=Math.max(maxX,x)
    minY=Math.min(minY,y);maxY=Math.max(maxY,y)
   }
   for(let face=0;face<15;face++){
    const {left,up,width,edge,end}=globalThis.GnomeHair.fit(sex,face,style)
    const label=[sex,face,style].join(' ')
    assert.ok(minX<=maxX&&minY-up>=-32&&maxY-up<256,label)
    assert.ok(left+minX*width/256>=-25&&left+(maxX+1)*width/256<=231,label)
    const [cx,cy]=eyes[sex][face-9]??[130,sex==='male'?93:95]
    for(let x=cx-5;x<=cx+5;x++)for(let y=cy-3;y<=cy+3;y++){
     if(y>=edge[x]&&y<end[x])continue
     assert.ok(alpha(Math.floor((x+.5-left)*256/width),y+up)<160,label)
    }
   }
  }
 }
})
test('Monk III–V have a continuous nape without a step below the ear',()=>{
 const {ids,atlas}=human
 // Inspect the actual outer silhouette on bare heads. The original Slim
 // portraits pass the overlap check but jump two pixels between rows.
 for(let b=0;b<4;b++){
  const base=b%2?112:119
  const left=[]
  for(const id of ['profile-iii','profile-iv','profile-v']){
   const f=ids.indexOf(id)
   let previous
   for(let y=base-14;y<=base;y++){
    let x=80
    while(x>0&&atlas.data[pixel(f,b,x-1,y)+3])x--
    assert.ok(x>0&&x<80)
    if(previous!==undefined)assert.ok(x>=previous&&x<=previous+1,[id,b,y,previous,x].join(' '))
    previous=x
   }
   left.push(previous)
  }
  assert.ok(left[0]<left[1]&&left[0]<left[2],'Profile III needs more support at the collar')
 }
})

// Measure the actual rendered figures from Unreal. A short, narrow human
// can have a sound neck joint and still fail every dwarf silhouette check.
if(verifyUnreal)for(const sex of ['female','male']){
 test(sex+' Gnomes, Dragonborn and broad Dwarf cuts use Boston heights on the human baseline',()=>{
  const img=unreal('scale-'+sex)
  const h=432,floor=h-10
  assert.equal(img.height,5*h)
  assert.ok(img.width===9*256||(img.width===7*256&&process.env.ANCHOR_CAST!=='1'))
  for(let y=0;y<img.height;y++)for(let x=0;x<img.width;x+=256)
   for(const edge of [x,x+255])if(img.data[4*(y*img.width+edge)+3])
    assert.fail('Full figure clipped at '+[sex,edge,y].join(' '))
  const measure=(col,row)=>{
   const dwarf=col>=3&&col<=6
   const collar=floor-264+(dwarf?76:0)
   let top=h,sole=-1,middle=0,head=0
   for(let y=0;y<h;y++){
    let count=0
    for(let x=0;x<256;x++)if(img.data[4*((h*row+y)*img.width+256*col+x)+3])count++
    if(count){top=Math.min(top,y);sole=y}
    if(y<collar-5)head=Math.max(head,count)
    if(y>collar+42&&y<collar+94)middle+=count
   }
   assert.ok(top>0&&sole<h-1&&sole>top,'clipped or missing figure '+[sex,col,row])
   return {height:sole-top+1,sole,middle,head}
  }
  for(let row=0;row<5;row++){
   const [gnome,human,dragonborn]=[0,1,2].map(col=>measure(col,row))
   assert.ok(gnome.height<human.height*.8&&dragonborn.height>human.height*1.08,'default heights at pose '+row)
   assert.equal(human.sole,floor-1)
   for(const other of [gnome,dragonborn])assert.ok(Math.abs(other.sole-human.sole)<=1,'foot line at pose '+row)
   const dwarves=[3,4,5,6].map(col=>measure(col,row))
   for(const [cut,dwarf] of dwarves.entries()){
    const label=sex+' pose '+row+' cut '+cut
    assert.equal(dwarf.sole,human.sole,label)
    assert.ok(dwarf.height/human.height>.73&&dwarf.height/human.height<.84,label)
    assert.ok(dwarf.middle>human.middle*1.07,label)
    assert.equal(dwarf.head,dwarves[0].head,label)
   }
   assert.ok(dwarves[3].middle>dwarves[0].middle)
  }
 })
 test(sex+' Dragonborn profiles keep comparable head mass despite different horns',()=>{
  const sheet=unreal('dragonborn-'+sex)
  for(let b=0;b<4;b++){
   const areas=[]
   for(let f=0;f<15;f++){
    let area=0
    for(let y=0;y<96;y++)for(let x=0;x<160;x++)area+=sheet.data[pixel(f,b,x,y)+3]>0
    areas.push(area)
   }
   assert.ok(Math.min(...areas)>.66*Math.max(...areas),sex+' cut '+b)
  }
 })
 if(process.env.ANCHOR_CAST==='1')for(const race of ['catfolk','house'])
 test(race+' '+sex+' heads fit the narrow shoulder line on all builds',()=>{
  const sheet=unreal(race+'-'+sex)
  for(let b=0;b<4;b++)for(let f=0;f<15;f++){
   let width=0
   for(let y=0;y<96;y++){
    let span=0
    for(let x=0;x<160;x++)span+=sheet.data[pixel(f,b,x,y)+3]>0
    width=Math.max(width,span)
   }
   assert.ok(width>=48&&width<=74,[race,sex,b,f,width].join(' '))
  }
 })
}
