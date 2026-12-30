import {test} from 'node:test'
import assert from 'node:assert/strict'
import {renderSheet,species} from './anchor-review.mjs'
import {portraitAnchor,monkMale,monkFemale} from './portrait-anchors.mjs'

const pixel=(f,row,x,y)=>4*((row*160+y)*2400+160*f+x)
const human=renderSheet('human','male')
for(const race of species)for(const sex of ['male','female'])
test(race+' '+sex+' has anchored jaws for every build and hair state',()=>{
 const female=sex==='female'
 const {ids,atlas,marks}=race==='human'&&!female?human:renderSheet(race,sex)
 assert.equal(atlas.width,2400)
 assert.equal(ids.length,15)
 for(const [f,id] of ids.entries()){
  const {pivot,nape,throat,jaw}=portraitAnchor(race,sex,id,f)
  assert.ok(nape[0]<pivot[0]&&pivot[0]<throat[0],id)
  assert.ok(jaw.every(([x],i)=>!i||x>jaw[i-1][0]),id)
  for(const [b,{socket}] of (female?monkFemale:monkMale).entries()){
   const unit=(female?264:b%2?266:259)/260
   const x=Math.floor(80+socket[0]*unit),y=Math.floor((female?114:b%2?112:119)+socket[1]*unit)
   for(const row of [b,b+4]){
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
