// Inspect the shipped atlases independently of any work in progress on /harbor.
import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync,readdirSync} from 'node:fs'
import {crewSlots} from './harbor-cast.mjs'
import {PNG} from 'pngjs'

const root=new URL('../../Harbour/Plugins/CartyxPartner/Resources/Quay/Boston/',import.meta.url)
const load=path=>readFileSync(new URL(path,root))
const sprite=name=>PNG.sync.read(load(name+'.png'))
test('Only the shared player layers and Boston runtime art ship in Quay',()=>{
  const layers=['bare','front-bare','front-beards',...['male','female'].flatMap(sex=>[
    'back-'+sex,'front-hair-'+sex,sex+'-0',sex+'-1',sex+'-2','mid-'+sex+'-0','mid-'+sex+'-1','mid-'+sex+'-2','sit-'+sex+'-0','sit-'+sex+'-1','sit-'+sex+'-2'])]
  for(const {id} of JSON.parse(load('../../Catalog.json')).species){
    if(!['dwarf','dragonborn'].includes(id))layers.push('jaw-'+id)
  }
  const entries=readdirSync(new URL('../',root)).filter(name=>!name.startsWith('.'))
  assert.deepEqual(entries.sort(),['Boston',...layers.map(name=>name+'.png')].sort())
  for(const name of layers)assert.ok(load('../'+name+'.png').length>0,name)
})
const cells=(src,count,name)=>{
  assert.equal(src.width,1088,name)
  assert.equal(src.height,count*68,name)
}
function tile(src,frame,size=272){
  const dst=new PNG({width:size,height:size})
  PNG.bitblt(src,dst,frame%4*size,Math.floor(frame/4)*size,size,size,0,0)
  return dst.data
}
test('Boston creator ships two face banks, hair coverage, both horn views and the revised dwarf styles',()=>{
  const styles=JSON.parse(load('styles.json'))
  assert.equal(styles.parts.length,6)
  assert.equal(styles.beards[45],'Swept point')
  assert.equal(styles.beards[47],'Short twists')
  const size=(key,w,h)=>{
    const png=load(key+'.png')
    assert.deepEqual([png.readUInt32BE(16),png.readUInt32BE(20)],[w,h],key)
  }
  for(const {id} of JSON.parse(load('../../Catalog.json')).species){
    size('base-'+id,1536,1280)
    if(id!=='dragonborn')size('extra-'+id,2880,2688)
  }
  size('jaw-dwarf',2880,4032)
  for(const name of ['horns','reverse-horns'])size(name,1536,1280)
  for(const sex of ['male','female'])for(const layer of ['hair','lining','rear'])size(layer+'-'+sex,1536,1024)
})
test('Every class has four separately drawn builds for both bodies, aligned to the collar and sole',()=>{
  const files=new Set()
  for(const {id} of JSON.parse(load('../../Catalog.json')).jobs){
    const name='class-'+(['cleric','paladin'].includes(id)?'fighter':id)
    files.add(name)
    const image=sprite(name)
    assert.deepEqual([image.width,image.height],[1536,768])
    const cuts=[]
    for(let i=0;i<8;i++){
      const cut=tile(image,i,384)
      const visible=(y,n)=>cut.subarray(y*384*4,(y+n)*384*4).some((c,j)=>j%4===3&&c!==0)
      assert.ok(visible(60,3)&&visible(317,3),name+' cut '+i)
      assert.ok(cuts.every(other=>!cut.equals(other)))
      cuts.push(cut)
    }
  }
  assert.equal(files.size,10)
})
test('The three dialogue portraits sample the corresponding full figure on every speech and reaction frame',()=>{
  for(const id of ['guide','joey','sandra']){
    const body=sprite(id),head=sprite('portrait-'+id)
    cells(body,92,id)
    for(let i=0;i<23;i++){
      const dst=new PNG({width:112,height:112})
      PNG.bitblt(body,dst,i%4*272+80,(7+Math.floor(i/4))*272+42,112,112,0,0)
      assert.ok(dst.data.equals(tile(head,i,112)),id+' gesture '+i)
      assert.ok(dst.data.some(value=>value!==0))
    }
    // Verify 8-frame walk/run in-betweens (52..75) and 16 sitting/sit-down frames (76..91) are populated
    for(let i=52;i<92;i++){
      assert.ok(tile(body,i).some(value=>value!==0),id+' extra motion/sit frame '+i)
    }
  }
})
test('Both compiled shifts have separate gestures, planted boots, 8-frame gaits, and independent sailor equipment',()=>{
  let centers=0,sailors=0
  for(const shift of [0,1])for(let slot=4;slot<34;slot++){
    const key='cast-'+shift+'-'+slot,pic=sprite(key),first=slot===15?24:20
    const crew=crewSlots.includes(slot)
    const regular=first+12+(crew?12:0)+12
    const front=pic.height===68*(regular+4)
    cells(pic,regular+(front?4:0),key)
    if(front)centers++
    const neutral=tile(pic,first)
    for(let i=1;i<12;i++){
      const gesture=tile(pic,first+i)
      assert.ok(!gesture.equals(neutral),key+' gesture '+i)
      assert.ok(gesture.subarray(218*272*4).equals(neutral.subarray(218*272*4)),key+' planted boots '+i)
    }
    if(crew){
      sailors++
      const start=pic.height/68-24
      for(let i=start;i<start+4;i++){
        const hand=tile(pic,i),cutlass=tile(pic,i+4),dagger=tile(pic,i+8)
        assert.ok(!cutlass.equals(dagger)&&!cutlass.equals(hand)&&!dagger.equals(hand),key+' weapon '+i)
      }
    }
    // Verify appended 12 frames (4 odd walk + 8 run frames)
    const gaitStart=pic.height/68-12
    for(let i=gaitStart;i<gaitStart+12;i++){
      assert.ok(tile(pic,i).some(value=>value!==0),key+' gait frame '+i)
    }
  }
  assert.equal(centers,6)
  assert.equal(sailors,18)
})
