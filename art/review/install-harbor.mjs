// Promote only the sprites used at runtime. The old comparison sets remain
// in the generated cast book, outside the plugin's packaged resources.
import {readFileSync,writeFileSync,copyFileSync,existsSync,mkdirSync} from 'node:fs'
import assert from 'node:assert/strict'
import {PNG} from 'pngjs'
import {packClassPortraits} from './class-portraits.mjs'
import './conversation.js'
import './sailor-gear.js'
import './cast-species.js'

const {HarborTalk:chat,SailorGear:gear}=globalThis
const plugin=new URL('../../Harbour/Plugins/CartyxPartner/',import.meta.url)
const quay=new URL('Resources/Quay/',plugin)
const study=process.argv.includes('--study')
const out=study?new URL('../../Harbour/Saved/Agent/CastStudy/',import.meta.url):new URL('Boston/',quay)
const preview=new URL('harbor-v2/preview/',import.meta.url)
const source=name=>new URL('review-'+(study&&name!=='sidearms.png'?'anchored-':'')+name,preview)
mkdirSync(out,{recursive:true})
const file=(name,original=false)=>original?new URL(name,preview):source(name)
const blank=(w,h)=>new PNG({width:w,height:h})
function read(name,w,h,original=false){
  const pic=PNG.sync.read(readFileSync(file(name+'.png',original)))
  assert.deepEqual([pic.width,pic.height],[w,h],name)
  return pic
}
function save(name,pic){
  writeFileSync(new URL(name+'.png',out),PNG.sync.write(pic,{deflateLevel:6}))
}
const cast=JSON.parse(readFileSync(new URL('cast.json',preview)))
assert.equal(new Set(cast.map(p=>p.shift+'-'+p.slot)).size,60)
if(!study){
const {species,jobs}=JSON.parse(readFileSync(new URL('../Catalog.json',quay)))
// Shared travel layers and the original beard sockets still used by
// PartnerTailor. Dwarves use the revised sockets under Boston instead.
const shared=['bare','front-bare','front-beards',...['female','male'].flatMap(sex=>[
  'back-'+sex,'front-hair-'+sex,sex+'-0',sex+'-1',sex+'-2','mid-'+sex+'-0','mid-'+sex+'-1','mid-'+sex+'-2','sit-'+sex+'-0','sit-'+sex+'-1','sit-'+sex+'-2']),
  ...species.filter(({id})=>id!=='dwarf'&&id!=='dragonborn').map(({id})=>'jaw-'+id)]
for(const key of shared)copyFileSync(new URL(key+'.png',preview),new URL(key+'.png',quay))
packClassPortraits(out,jobs)
const styles=JSON.parse(readFileSync(source('styles.json')))
assert.deepEqual(styles.male,styles.female)
writeFileSync(new URL('styles.json',out),JSON.stringify({beards:styles.beards,parts:styles.male},null,2)+'\n')
for(const id of ['horns','reverse-horns','jaw-dwarf',
  ...species.flatMap(({id})=>id==='dragonborn'?['base-'+id]:['base-'+id,'extra-'+id]),
  ...['male','female'].flatMap(s=>['hair-'+s,'lining-'+s,'rear-'+s])]){
  copyFileSync(source(id+'.png'),new URL(id+'.png',out))
}
}

// Flatten the feathered throat and the head in straight alpha before Unreal
// uses the alpha channel for normals. All poses share the sole at (136,228).
function over(dst,x,y,src,u,v){
  const i=(y*dst.width+x)*4,j=(v*src.width+u)*4
  const a=src.data[j+3]
  if(!a)return
  const b=dst.data[i+3]*(1-a/255)
  for(let k=0;k<3;k++)dst.data[i+k]=Math.round((src.data[j+k]*a+dst.data[i+k]*b)/(a+b))
  dst.data[i+3]=Math.round(a+b)
}
const ox=f=>f%4*272,oy=f=>Math.floor(f/4)*272
function social(dst,f,src,hands,head){
  PNG.bitblt(src,dst,hands%3*192,Math.floor(hands/3)*240,192,240,ox(f)+40,oy(f))
  for(let y=0;y<64;y++)for(let x=0;x<64;x++)
    over(dst,ox(f)+104+x,oy(f)+43+y,src,head*64+x,480+y)
}
const arms=read('sidearms',256,128)
function guard(dst,first,actor,src){
  for(let w=0;w<3;w++)for(let k=0;k<4;k++){
    const f=first+w*4+k
    const [cx,cy]=gear.grips(study?globalThis.CastSpecies.identity(actor):actor)[k]
    const angle=gear.angles[k]*Math.PI/180,c=Math.cos(angle),s=Math.sin(angle)
    for(let y=0;y<272;y++)for(let x=0;x<272;x++){
      const dx=x+.5-cx,dy=y+.5-cy
      const u=Math.floor(64+dx*c+dy*s),v=Math.floor(96-dx*s+dy*c)
      if(w&&u>=0&&u<128&&v>=0&&v<128)over(dst,ox(f)+x,oy(f)+y,arms,(w-1)*128+u,v)
      over(dst,ox(f)+x,oy(f)+y,src,k*272+x,y)
    }
  }
}
const sequence=(n,fn)=>Array.from({length:n},(_,i)=>fn(i))
const layout=[[],[]]
for(const actor of cast){
  if(study&&!globalThis.CastSpecies.identity(actor).group)continue
  const {shift,slot,type,index}=actor,id=shift+'-'+slot
  const first=slot===15?24:20,sea=type.startsWith('sea')
  const center=existsSync(source('center-'+id+'.png'))
  const hasGait=!study&&existsSync(source('gait-'+id+'.png'))
  const baseRows=(first+12+(center?4:0)+(sea?12:0))/4
  const rows=baseRows+(hasGait?3:0)
  const dst=blank(1088,rows*272)
  const body=read('cast-'+id,1088,first/4*272)
  PNG.bitblt(body,dst,0,0,1088,body.height,0,0)
  const talk=read('social-'+id,576,544)
  for(let i=0;i<10;i++)social(dst,first+i,talk,i>>1,i%2)
  social(dst,first+10,talk,0,3)
  social(dst,first+11,talk,5,0)
  if(center){
    const front=read('center-'+id,576,544)
    for(const [i,head] of [0,2,4,2].entries())social(dst,first+12+i,front,0,head)
  }
  if(sea)guard(dst,baseRows*4-12,actor,read('guard-'+id,1088,272))
  const walkMid=hasGait?baseRows*4:0
  const runStart=hasGait?baseRows*4+4:0
  if(hasGait){
    const gait=read('gait-'+id,1088,816)
    PNG.bitblt(gait,dst,0,0,1088,816,0,baseRows*272)
  }
  save('cast-'+id,dst)
  layout[shift][slot-4]=[rows,first,center?first+12:0,sea?baseRows*4-12:0,
    Number(slot===32||type==='men'&&index===17),walkMid,runStart]
}
if(study){
  console.log('Prepared mixed shifts in Saved/Agent/CastStudy for -CastStudy only.')
  process.exit(0)
}
const party=['guide','joey','sandra']
for(const who of party){
  const walk=read(who,1088,1904,false)
  const talk=read('dialogue-'+who,1088,1632)
  const inbetween=read('inbetween-'+who,1088,1632)
  const sit=read('sit-'+who,1088,1088)
  // 23 rows (92 frames):
  //   0..27  = Idle(4) + Walk even(12) + Run even(12)
  //  28..51  = Dialogue & listening(24)
  //  52..63  = Walk odd in-betweens(12) -> 8-frame walk!
  //  64..75  = Run odd in-betweens(12)  -> 8-frame run with head/hair/cape physics!
  //  76..91  = Sitting & sit-down(16)   -> fluent 3/4, side, front & rear pew/chair sitting!
  const dst=blank(1088,6256),portrait=blank(4*112,6*112)
  PNG.bitblt(walk,dst,0,0,1088,1904,0,0)
  PNG.bitblt(talk,dst,0,0,1088,1632,0,1904)
  PNG.bitblt(inbetween,dst,0,0,1088,1632,0,3536)
  PNG.bitblt(sit,dst,0,0,1088,1088,0,5168)
  for(let i=0;i<24;i++)PNG.bitblt(talk,portrait,ox(i)+80,oy(i)+42,112,112,i%4*112,Math.floor(i/4)*112)
  save(who,dst)
  save('portrait-'+who,portrait)
}

// Generate the same timing curves used by the cast book. Gameplay stretches
// a track to its line's duration without advancing or skipping any dialogue.
const tracks=fn=>sequence(2,t=>sequence(4,v=>sequence(24,i=>fn(!!t,v,i,24))))
const socialTrack=tracks((...args)=>{
  const {head,hands}=chat.pose(...args)
  return head===3?10:hands===5?11:hands*2+head
})
const dialogue=party.map(id=>tracks((...args)=>chat.dialoguePose(id,...args).tile))
const init=a=>Array.isArray(a)?'{'+a.map(init).join(Array.isArray(a[0])?',\n':',')+'}':String(a)
const lines=['// Generated by art/review/install-harbor.mjs. Do not edit by hand.',
  '#pragma once','namespace Crew::Motion','{',
  'inline constexpr int CompanionRows=23, CompanionWalkOdd=52, CompanionRunOdd=64, CompanionSit=76;',
  'struct FLayout {uint8 Rows, Social, Front, Guard, Lookout, WalkMid, RunStart;};',
  'inline constexpr FLayout Cast[2][30]='+init(layout)+';',
  'inline constexpr uint8 Social[2][4][24]='+init(socialTrack)+';',
  'inline constexpr uint8 Dialogue[3][2][4][24]='+init(dialogue)+';',
  'inline constexpr uint8 Guard[12]='+init(gear.frames)+';','}','']
writeFileSync(new URL('Source/CartyxPartner/Private/PartnerMotion.inl',plugin),lines.join('\n'))
console.log('Installed 60 residents, 3 companions, 9 species, 18 sailor equipment sets and animation tracks.')
