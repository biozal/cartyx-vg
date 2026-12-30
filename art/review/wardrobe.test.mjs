import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {PNG} from 'pngjs'

const read=name=>PNG.sync.read(readFileSync(new URL('../../Harbour/'+name+'.png',import.meta.url)))
const path='Plugins/CartyxPartner/Resources/Quay/Boston/'
test('All eight cuts of every portrait have four independently addressable materials',()=>{
  const jobs=JSON.parse(readFileSync(new URL('../../Harbour/Plugins/CartyxPartner/Resources/Catalog.json',import.meta.url))).jobs
  for(const {id} of jobs){
    if(['cleric','paladin'].includes(id))continue
    const mask=read(path+'dyes-'+id),art=read(path+'class-'+id)
    assert.deepEqual([mask.width,mask.height],[1536,768])
    const counts=Array.from({length:8},()=>[0,0,0,0,0])
    for(let y=0;y<mask.height;y++)for(let x=0;x<mask.width;x++){
      const p=4*(y*mask.width+x),slot=mask.data[p]/48
      if(!slot)continue
      if(!Number.isInteger(slot)||slot>4||!art.data[p+3])assert.fail(id+' invalid material at '+x+','+y)
      counts[Math.floor(y/384)*4+Math.floor(x/384)][slot]++
    }
    for(const row of counts)assert.ok(row.slice(1).every(n=>n>100),id+' '+row)
  }
})

const w=288,h=384
function gallery(name,sex){
  const image=read('Saved/Agent/HeadFit-'+name+'-'+sex)
  const rows=['dyesrobot','dyesturtlefolk'].includes(name)?8:6
  assert.deepEqual([image.width,image.height],[4*w,rows*h])
  return Array.from({length:rows*4},(_,i)=>{
    const cell=new PNG({width:w,height:h})
    PNG.bitblt(image,cell,i%4*w,Math.floor(i/4)*h,w,h,0,0)
    return new Uint32Array(cell.data.buffer,cell.data.byteOffset,w*h)
  })
}
function differences(a,b,y,end){
  let n=0
  for(let p=y*w;p<end*w;p++)n+=Number(a[p]!==b[p])
  return n
}
if(process.env.UNREAL_HEAD_FIT==='1'&&process.env.ANCHOR_CAST==='1')
for(const sex of ['male','female']){
  for(const kind of ['house','catfolk'])test(kind+' '+sex+' fur reaches inside the Monk collar on each build',()=>{
    const sheet=read('Saved/Agent/HeadFit-'+kind+'-'+sex)
    for(let build=0;build<4;build++){
      // Sample below the garment seat. A painted shirt opening is opaque
      // even when the neck is missing, but cannot track the selected coat.
      const height=sex==='female'?264:build%2?266:259
      const seat=build*160+Math.round(456-height+height*6/140)-78
      const light=Array.from({length:15},(_,face)=>{
        let total=0
        for(let y=seat+3;y<seat+6;y++)for(let x=76;x<=84;x++){
          const p=4*(y*sheet.width+face*160+x)
          assert.equal(sheet.data[p+3],255,'gap at build '+build+' face '+face)
          total+=sheet.data[p]+sheet.data[p+1]+sheet.data[p+2]
        }
        return Math.round(total/81)
      })
      assert.ok(new Set(light).size>=10,'missing coat variation at build '+build)
      if(kind==='house')assert.ok(light[2]>light[0]+70,'white and black throats')
    }
  })
  for(const type of ['house','cat'])test(type+' Catfolk '+sex+' changes outfits while retaining the head and paws',()=>{
    const cells=gallery(type+'gear',sex)
    // The rear steel collar and female leather collar have deep, dark
    // interiors. Calico and Spotted I both have light fur at the nape.
    for(const rear of sex==='female'?[19,23]:[19]){
      for(const y of [129,131]){
        const red=cells[rear][w*y+w/2]&255
        assert.ok(red>70,'empty rear collar '+rear+' at row '+y)
      }
    }
    function compare(a,b){
      assert.equal(differences(cells[a],cells[b],0,92),0,'head '+a+'/'+b)
      assert.equal(differences(cells[a],cells[b],335,h),0,'feet '+a+'/'+b)
      assert.ok(differences(cells[a],cells[b],125,256)>800,'torso '+a+'/'+b)
    }
    for(let i=0;i<12;i++)for(let j=0;j<i;j++)compare(i,j)
    for(let i=12;i<16;i++){compare(i,i+4);compare(i,i+8);compare(i+4,i+8)}
  })
  for(const type of ['robot','turtlefolk'])test(type+' '+sex+' keeps four different silhouettes in motion',()=>{
    const cells=gallery('dyes'+type,sex)
    for(let i=0;i<16;i++){
      for(let j=i%4;j<i;j+=4){
        let changed=0
        for(let p=120*w;p<h*w;p++)changed+=Number(!!cells[i][p]!==!!cells[j][p])
        assert.ok(changed>500,type+' silhouettes '+i+'/'+j)
      }
      for(let y=120;y<310;y++)
        assert.ok(cells[i].subarray(y*w,(y+1)*w).some(Boolean),type+' gap '+i+' y '+y)
      assert.ok(differences(cells[i],cells[i+16],120,300)>600)
    }
  })
  for(const type of ['goblin','human','catfolk','crowfolk'])test(type+' '+sex+' dye layers combine without changing the other pieces',()=>{
    const cells=gallery('dyes'+type,sex)
    for(let i=0;i<4;i++){
      const counts=[0,0,0,0]
      for(let p=0;p<w*h;p++){
        const base=cells[i][p],combined=cells[20+i][p]
        let result=base
        for(let slot=0;slot<4;slot++){
          const value=cells[4+4*slot+i][p]
          if(value===base)continue
          if(result!==base||!value||!base)assert.fail('overlap or silhouette changed at '+p)
          result=value;counts[slot]++
        }
        if(result!==combined)assert.fail('different combined material at '+p)
      }
      assert.ok(counts.every(n=>n>25),'pose '+i+' '+counts)
    }
  })
}
