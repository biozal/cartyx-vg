import {test} from 'node:test'
import assert from 'node:assert/strict'
import {atlas,marks,ids} from './anchor-review.mjs'
import {humanMale,monkMale} from './portrait-anchors.mjs'

const pixel=(f,row,x,y)=>4*((row*160+y)*atlas.width+160*f+x)
test('every head has an authored jaw and shares its skull socket with both hair states',()=>{
 assert.equal(ids.length,15)
 for(const [f,id] of ids.entries()){
  const {pivot,nape,throat,jaw}=humanMale[id]
  assert.ok(nape[0]<pivot[0]&&pivot[0]<throat[0],id)
  assert.ok(jaw.every(([x],i)=>!i||x>jaw[i-1][0]),id)
  for(const [b,{socket}] of monkMale.entries()){
   const unit=(b%2?266:259)/260
   const x=Math.floor(80+socket[0]*unit),y=Math.floor((b%2?112:119)+socket[1]*unit)
   for(const row of [b,b+4]){
    const k=pixel(f,row,x,y)
    assert.deepEqual([...marks.data.subarray(k,k+4)],[255,255,255,255],id)
    assert.equal(atlas.data[k+3],255,id)
    for(let v=y;v<y+27;v++)for(let u=x-4;u<=x+4;u++){
     const p=pixel(f,row,u,v)
     assert.equal(atlas.data[p+3],255,id)
     assert.equal(atlas.data.readUInt32BE(p),atlas.data.readUInt32BE(pixel(f,b,u,v)),id)
    }
   }
  }
 }
})
test('Monk III–V have a continuous nape without a step below the ear',()=>{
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
