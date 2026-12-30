import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {PNG} from 'pngjs'
import {styles,wardrobe,townSlots,crewSlots} from './harbor-cast.mjs'

const resources=new URL('../../Harbour/Plugins/CartyxPartner/Resources/',import.meta.url)
const preview=new URL('harbor-v2/preview/',import.meta.url)
const load=path=>readFileSync(new URL(path,resources))
const json=path=>JSON.parse(load(path))
const cast=JSON.parse(readFileSync(new URL('cast.json',preview)))
const keys=a=>new Set(a).size
const image=name=>PNG.sync.read(readFileSync(new URL(name+'.png',preview)))

function tiles(key,width,height,size=256){
  const p=image(key), result=[]
  assert.equal(p.width,size*width,key)
  assert.equal(p.height,size*height,key)
  for(let i=0;i<width*height;i++){
    let count=0,top=size,left=size,right=-1,bottom=-1,hash=0
    const widths=new Uint16Array(size)
    for(let y=0;y<size;y++){
      let offset=((Math.floor(i/width)*size+y)*p.width+i%width*size)*4
      for(let x=0;x<size;x++,offset+=4){
        if(p.data[offset+3]<128)continue
        count++;widths[y]++
        hash=Math.imul(hash^p.data.readUInt32BE(offset)^x^y,16777619)
        top=Math.min(y,top);bottom=Math.max(y,bottom)
        left=Math.min(x,left);right=Math.max(x,right)
      }
    }
    assert.ok(count>12&&count<size*size*.85,key+' empty or opaque source at '+i)
    result.push({count,hash,top,left,right,bottom,widths})
  }
  return result
}

test('two shifts cover the entire crew and town wardrobe without clones in one shift',()=>{
  assert.equal(cast.length,60)
  for(const shift of [0,1]){
    const entries=cast.filter(c=>c.shift===shift)
    assert.deepEqual(entries.map(c=>c.slot).sort((a,b)=>a-b),Array.from({length:30},(_,i)=>i+4))
    assert.equal(keys(entries.map(c=>c.type+c.head)),30)
    assert.ok(entries.every(c=>crewSlots.includes(c.slot)===c.type.startsWith('sea')))
    assert.ok(entries.every(c=>wardrobe[c.type][c.index]&&c.dye>=0&&c.dye<=5))
  }
  for(const [type,faces,clothes] of [['men',20,20],['women',20,20],['seamen',12,6],['seawomen',6,3]]){
    const people=cast.filter(c=>c.type===type)
    assert.equal(keys(people.map(c=>c.head)),faces,type)
    assert.equal(keys(people.map(c=>c.index)),clothes,type)
    assert.equal(keys(wardrobe[type]),clothes)
  }
  assert.equal(townSlots.length,21)
})

test('all cast poses have grounded boots, attached heads and distinct work and walk drawings',()=>{
  for(const c of cast){
    const key='cast-'+c.shift+'-'+c.slot,porter=c.slot===15
    const frames=tiles(key,4,porter?6:3,272)
    assert.equal(keys(frames.slice(4,8).map(f=>f.hash)),4,key+' walk')
    assert.equal(keys(frames.slice(8,12).map(f=>f.hash)),4,key+' task')
    for(const [index,f] of frames.entries()){
      const what=key+' frame '+index
      assert.ok(f.top>10&&f.top<=(porter?115:72),what+' crown '+f.top)
      assert.ok(f.bottom>=222&&f.bottom<231,what+' foot line '+f.bottom)
      assert.ok(f.left>0&&f.right<271,what+' clipped')
      for(let y=f.top+10;y<f.bottom-10;y++)assert.ok(f.widths[y]>0,what+' gap at '+y)
    }
  }
})
test('all three companions have separately drawn directional walk and run rows',()=>{
  for(const who of ['guide','sandra','joey']){
    const frames=tiles(who,4,7,272)
    assert.equal(keys(frames.map(f=>f.hash)),28)
    for(const f of frames)assert.ok(f.bottom>=217&&f.bottom<=228)
  }
})
test('creator atlases cover the legacy catalog and distinct beard sockets',()=>{
  const species=json('Catalog.json').species
  const heads=species.map(s=>tiles('base-'+s.id,6,3))
  for(const face of heads)assert.equal(keys(face.map(f=>f.hash)),18)
  for(const sex of ['male','female']){
    const old=json('People/'+sex+'/heads.json')
    for(const sp of species)assert.equal(old.parts.filter(s=>s.startsWith('faces/'+sp.id+'_')).length,9)
    assert.equal(old.hair.length,24)
    for(const side of ['hair','back']){
      const cuts=tiles(side+'-'+sex,6,4)
      assert.equal(keys(cuts.map(f=>f.hash)),24)
      cuts.forEach((f,i)=>assert.ok(f.top>0&&f.left>0&&f.right<255&&f.bottom<255,side+' '+sex+' cut '+i))
    }
    for(let i=0;i<3;i++){
      const art=tiles(sex+'-'+i,4,7,384)
      for(const [index,frame] of art.entries()){
        assert.equal(frame.top,60,sex+' collar height '+i+' pose '+index)
        assert.ok(frame.widths.slice(60,81).every(w=>w>=2),sex+' collar seam '+i+' pose '+index)
      }
      assert.ok(art.every(f=>f.bottom>=315&&f.bottom<=321&&f.left>0&&f.right<383),sex+' garment '+i)
    }
  }
  assert.equal(tiles('bare',6,3).length,18)
  assert.equal(keys(styles),48)
  assert.deepEqual(JSON.parse(readFileSync(new URL('styles.json',preview))).beards,styles)
  assert.equal(keys(tiles('beards',6,8).map(f=>f.hash)),48)
  for(const old of json('People/male/heads.json').beards)assert.ok(styles.slice(0,40).includes(old))
})


test('all 2,952 face and facial-hair pairs fit, dwarf extras stay separate',()=>{
  let total=0
  for(const {id} of json('Catalog.json').species.filter(s=>s.id!=='dragonborn')){
    const p=image('jaw-'+id)
    assert.deepEqual([p.width,p.height],[18*160,24*168])
    const beardHashes=new Set()
    for(let f=0;f<9;f++){
      const hashes=new Set()
      for(let b=0;b<48;b++){
        const x=(f%3*6+b%6)*160,y=(Math.floor(f/3)*8+Math.floor(b/6))*168
        let hash=0,pixels=0,clipped=false
        for(let j=0;j<168;j++){
          let i=((y+j)*p.width+x)*4
          for(let k=0;k<160;k++,i+=4){
            if(!p.data[i+3])continue
            if(k===0||k===159||j===0||j===167)clipped=true
            hash=Math.imul(hash^p.data.readUInt32BE(i)^k^j,16777619)
            pixels++
          }
        }
        if(id!=='dwarf'&&b>=40){assert.equal(pixels,0);continue}
        assert.ok(pixels>=10&&!clipped,[id,f,b,pixels].join(' '))
        hashes.add(hash)
        if(b===33)beardHashes.add(hash)
        total++
      }
      assert.equal(hashes.size,id==='dwarf'?48:40)
    }
    assert.ok(beardHashes.size>1,'fit varies by face on '+id)
  }
  assert.equal(total,2952)
})
