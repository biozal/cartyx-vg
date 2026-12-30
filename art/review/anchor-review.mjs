// In-memory portrait study. Only writes review sheets in Saved/Agent.
// The existing HeadFit species sheets are independent Unreal comparisons.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs'
import {pathToFileURL} from 'node:url'
import {PNG} from 'pngjs'
import {portraitAnchor,monkMale,monkFemale,openings} from './portrait-anchors.mjs'
import './gnome-hair.js'
const file=path=>new URL('../../Harbour/'+path,import.meta.url)
const root='Plugins/CartyxPartner/Resources/'
const load=name=>PNG.sync.read(readFileSync(file(root+'Quay/Boston/'+name+'.png')))
const catalog=JSON.parse(readFileSync(file(root+'Catalog.json'))).species
export const species=catalog.map(s=>s.id)
const people=Object.fromEntries(['male','female'].map(sex=>[sex,JSON.parse(readFileSync(file(root+'People/'+sex+'/heads.json')))]))
const shirt=load('class-monk'),cell=160
const shortEdge=[[81,140],[86,136],[89,138],[96,133],[98,135],[110,127]]
const clamp=n=>Math.min(1,Math.max(0,n))
const mix=(a,b,t)=>a+(b-a)*clamp(t)
function smooth(a,b,x){
 const t=clamp((x-a)/(b-a))
 return t*t*(3-2*t)
}
function sample(src,x,y){
 const k=4*(Math.floor(y)*src.width+Math.floor(x))
 return src.data[k+3]>=160?[src.data[k],src.data[k+1],src.data[k+2]]:null
}
// Keep the same material channels and colors as FPalette.
function dye(r,g,b,base,mid){
 const value=(r+2*g+b)*.25
 return base.map((c,i)=>mix(mix([24,14,29][i],c,(value-16)/(mid-16)),249,(value-mid)/(218-mid)))
}
function pigment([r,g,b],skin){
 if(b>r+4&&b>g+4)return dye(r,g,b,[168,104,58],88)
 if(g>r+2&&g>b+6)return dye(r,g,b,[63,174,104],127)
 if(r>g+19&&g>b+3&&r>68)return [r*(skin[0]+8)/250,g*(skin[1]+8)/198,b*(skin[2]+8)/159]
 return [r,g,b]
}
function edge(points,x){
 for(let i=1;i<points.length;i++){
  const [a,b]=points[i-1],[c,d]=points[i]
  if(x<=c)return mix(b,d,(x-a)/(c-a))
 }
 return points.at(-1)[1]
}
// The Ranger fixture mirrors the default creator portrait used in
// CheckHeadFits. Its own garment and ponytail expose the rear neckline.
export function renderSheet(race,sex,{ranger=false}={}){
 const garmentSheet=ranger?load('class-ranger'):shirt
 const female=sex==='female',dragon=race==='dragonborn'
 const {faces,hair}=people[sex]
 const ids=[...faces[race],'profile-i','profile-ii','profile-iii','profile-iv','profile-v','profile-vi']
 const atlas=new PNG({width:cell*ids.length,height:cell*8})
 const marks=new PNG({width:atlas.width,height:atlas.height})
 const skinColor=(ranger?'e3a577':catalog.find(s=>s.id===race).skin[2]).match(/../g).map(n=>parseInt(n,16))
 const ink=color=>pigment(color,skinColor)
 const heads=load('base-'+race),horns=race==='tiefling'?load('horns'):null
 const locks=dragon?null:load('hair-'+sex),lining=dragon?null:load('lining-'+sex)
 const style=hair.indexOf(ranger?'ponytail':female?'bun':'short')
 for(const [face,id] of ids.entries())for(let b=0;b<4;b++)for(let s=0;s<2;s++)render(id,face,b,s)
 return {ids,atlas,marks}
 function render(id,face,build,styled){
  const index=Math.floor(face/3)*6+face%3+(female?3:0)
  const anchor=portraitAnchor(race,sex,id,face)
  const {pivot,nape,throat,jaw,opening}=anchor
  const ease=openings[opening]
  // The fit sheet is centered at the collar, independent of leg length.
  const dwarf=race==='dwarf',cutIndex=dwarf?3:build
  const robe=(female?monkFemale:monkMale)[cutIndex]
  const {socket,scale:baseScale}=robe
  const grade=1+.04*build
  const {back,front,v}=ranger?{back:[-11*grade,4],front:[14*grade,8],v:[9*grade,14]}:robe
  const scale=baseScale*(anchor.scale??1)
  const origin=[80,female?114:cutIndex%2?112:119],unit=(female?264:cutIndex%2?266:259)/260
  const garment=([x,y])=>[origin[0]+x*unit,origin[1]+y*unit]
  const pin=garment(socket)
  const head=([x,y])=>[pin[0]+(x-pivot[0])*scale,pin[1]+(y-pivot[1])*scale]
  const collar=([x,y])=>garment([x*ease,y])
  const neck=head(nape),larynx=head(throat),left=collar(back),right=collar(front),low=collar(v)
  const hem=[left,low,right],contour=jaw.map(head)
  const offset=(x,y)=>4*((cell*(build+styled*4)+y)*atlas.width+cell*face+x)
  const raw=(u,w)=>sample(heads,(index%6)*256+u,Math.floor(index/6)*256+w)
  const horn=(u,w)=>horns&&styled&&sample(horns,(index%6)*256+u,Math.floor(index/6)*256+w)
  const fit=styled&&race==='gnome'?globalThis.GnomeHair.fit(sex,face,style):null
  function cut(sheet,u,w){
   if(!styled||dragon)return null
   const x=fit?(Math.floor(u)+.5-fit.left)*256/fit.width:u+12,y=w+(fit?.up??20)
   if(x<0||x>=256||y<0||y>=256)return null
   if(fit&&fit.omit.some(([a,b,w,h])=>x>=a&&x<a+w&&y>=b&&y<b+h))return null
   return sample(sheet,(style%6)*256+x,Math.floor(style/6)*256+y)
  }
  const skin=[]
  for(let y=111;y<137;y++)for(let x=111;x<137;x++){
   const color=raw(x,y)
   if(color&&color[0]>color[1]+19&&color[1]>color[2]+3&&color[0]>68)skin.push(ink(color).map(x=>Math.min(255,Math.round(x))))
  }
  skin.sort((a,b)=>a[0]-b[0])
  const tone=skin[Math.floor(skin.length*.6)]
  for(let y=0;y<cell;y++)for(let x=0;x<cell;x++){
   const X=x+.5,Y=y+.5,u=pivot[0]+(X-pin[0])/scale,w=pivot[1]+(Y-pin[1])/scale
   const k=offset(x,y)
   // Match the in-game lapel adjustment. It ends before the shoulders.
   let dx=(X-origin[0])/unit,dy=(Y-origin[1])/unit
   if(dwarf&&dy>20){
    // Only the shoulder panel is visible in this 160px crop.
    dy=20+(dy-20)*53/39
    const extra=smooth(20,47,dy)*((female?7:3)+mix([-2,1,7,8][build],[-2,3,1,9][build],smooth(48,90,dy)))
    dx-=extra*Math.sign(dx)*clamp((Math.abs(dx)-9)/(38+extra))
   }
   const flare=(1-1/ease)*(1-smooth(18,40,dy))*(1-smooth(19,42,Math.abs(dx)))
   let color=sample(garmentSheet,384*cutIndex+192+dx*(1-flare),(female?60:444)+dy)
   if(color&&color[1]>color[0]+4&&color[2]>color[0]+2)color=dye(...color,[78,138,76],98)
   const inside=u>=0&&u<230&&w>=0&&w<220
   // The bun extends above the head tile. Bound hair in its own tile.
   const rear=(inside||fit)&&cut(lining,u,w)
   // The last short lock ends at (93,160) on the hair tile. Tuck the
   // lining in behind it before drawing the skin over the back hair.
   if(rear&&(female||w<edge(shortEdge,u)))color=ink(rear)
   // A single skin layer runs from the skull to the inside of the collar.
   // Keep its two sides independent. The jaw occludes the top, the lapels
   // occlude the bottom. The face and hair have one rigid transform.
   const rearT=clamp((Y-neck[1])/(left[1]-neck[1]))
   const frontT=clamp((Y-larynx[1])/(right[1]-larynx[1]))
   const a=mix(neck[0],left[0],rearT)
   const b=mix(larynx[0],right[0],frontT)
   const lip=edge(hem,X),under=edge(contour,X)
   if(Y>=neck[1]-4&&Y<lip&&X>=a&&X<b){
    const side=(X-a)/(b-a)
    const shade=clamp(1-(Y-under)/(5+7*side))
    const muscle=Math.max(0,1-Math.abs(side-.23-.009*(Y-pin[1]))*6)
    // Carry the texture of the same cheek into the light on the neck.
    const texel=raw(108+Math.floor(u)%20,109+Math.floor(w)%20)
    const grain=texel?(dragon?mix(-.17,.17,(texel[0]-90)/125):Math.max(-.065,Math.min(.065,(texel[0]-tone[0])*.002))):0
    const luma=1.01-.35*side+.13*muscle-.40*shade-.14*(2*side-1)**2+grain
    color=(X<a+1||X>b-1||Y>lip-1)?[59,31,30]:tone.map((c,i)=>c*luma+(i===2?4*shade:0))
   }
   if(inside||fit){
    const preserve=anchor.clean||(anchor.preserveRear&&u<jaw[0][0])||u>=jaw.at(-1)[0]
    const facePixel=inside&&(preserve||Y<under)&&raw(u,w)
    const inFront=fit&&w>=fit.edge[Math.floor(u)]&&w<fit.end[Math.floor(u)]
    const pixel=horn(u,w)||(inFront&&facePixel)||cut(locks,u,w)||facePixel
    if(pixel)color=ink(pixel)
   }
   if(color)atlas.data.set([...color.map(c=>Math.round(Math.max(0,Math.min(255,c)))),255],k)
  }
  // Draw the overlay separately so the review can switch it off.
  function dot([x,y],rgb){
   const k=offset(Math.floor(x),Math.floor(y))
   marks.data.set([...rgb,255],k)
  }
  function line([x,y],[u,w],rgb){
   const n=Math.ceil(Math.hypot(x-u,y-w))
   for(let i=0;i<=n;i++)dot([mix(x,u,i/n),mix(y,w,i/n)],rgb)
  }
  const cyan=[83,246,244],gold=[255,198,87],white=[255,255,255]
  for(const [path,rgb] of [[contour,cyan],[hem,gold]])
   for(let i=1;i<path.length;i++)line(path[i-1],path[i],rgb)
  for(const [p,rgb] of [[pin,white],[neck,cyan],[larynx,cyan],[left,gold],[right,gold],[low,gold]]){
   for(let i=-2;i<=2;i++)for(let j=-2;j<=2;j++)if(Math.hypot(i,j)<=2)dot([p[0]+i,p[1]+j],Math.hypot(i,j)<1.5?rgb:[12,25,29])
  }
 }
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 mkdirSync(file('Saved/Agent'),{recursive:true})
 for(const race of process.argv.length>2?process.argv.slice(2):species){
  for(const sex of ['male','female']){
   const {atlas,marks}=renderSheet(race,sex)
   for(const [name,sheet] of [['anchors',atlas],['points',marks]])
    writeFileSync(file('Saved/Agent/HeadFit-'+name+race+'-'+sex+'.png'),PNG.sync.write(sheet))
  }
  console.log('Rendered',race)
 }
}
