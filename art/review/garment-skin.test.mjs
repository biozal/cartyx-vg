import {test} from 'node:test'
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {PNG} from 'pngjs'
import {skinMap,width,height} from './garment-skin.mjs'

const read=name=>PNG.sync.read(readFileSync(new URL('../../Harbour/'+name+'.png',import.meta.url)))
const atlas=name=>read('Plugins/CartyxPartner/Resources/Quay/Boston/'+name)
for(const cut of ['barbarian','monk'])test(cut+' exposes skin without tinting the outfit on all eight tiles',()=>{
 const actual=atlas('skin-'+cut),expected=skinMap(cut,atlas('class-'+cut))
 assert.equal(actual.width,4*width)
 assert.equal(actual.height,2*height)
 // Grayscale PNGs encode coverage and light together in the first channel.
 for(let i=0;i<actual.data.length;i+=4)if(actual.data[i]!==expected.data[i])
  assert.fail('Stale '+cut+' map at pixel '+i/4+'. Run node garment-skin.mjs')
 for(let t=0;t<8;t++){
  const level=(x,y)=>actual.data[4*((height*(t>>2)+y)*actual.width+width*(t%4)+x)]
  for(const [x,y] of [[80,87],[40,108],[121,107],[72,132],[58,204]])
   assert.equal(level(x,y),0,cut+' tile '+t+' garment at '+x+','+y)
  if(cut==='monk')assert.ok(level([49,41,38,39,44,38,35,36][t],78))
  else{
   assert.ok(level([54,45,42,37,46,43,32,30][t],60))
   assert.ok(level(60,185)&&level(100,185))
   assert.equal(level(93,65)>0,t>=4)
  }
 }
})

if(process.env.UNREAL_HEAD_FIT==='1')for(const sex of ['female','male'])
test('Unreal '+sex+' skin changes keep the same wraps, belt and boots',()=>{
 const image=read('Saved/Agent/HeadFit-skin-'+sex)
 const h=sex==='female'?264:266
 // The first two pairs have identical styling except for the human skin swatch.
 for(const col of [0,1]){
  const compare=(x,y,skin)=>{
   const u=204*col+102+Math.floor((x-80+.5)*h/260)
   const v=456-h-62+Math.floor((y+.5)*h/260)
   const k=4*(v*image.width+u),other=k+4*2*204
   assert.equal(image.data[k+3],255,'Missing sample '+[col,x,y])
   if(skin)assert.ok(image.data[k]>image.data[other]+15,'Unchanged skin '+[col,x,y])
   else assert.equal(image.data.readUInt32BE(k),image.data.readUInt32BE(other),'Changed garment '+[col,x,y])
  }
  for(const [x,y] of [[80,87],[40,108],[72,132],[60,210]])compare(x,y,false)
  if(col)compare(sex==='male'?38:41,78,true)
  else for(const [x,y] of [[45,60],[60,185],[100,185]])compare(x,y,true)
 }
})
