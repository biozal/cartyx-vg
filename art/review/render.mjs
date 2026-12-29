// A read-only sprite previewer for the review site. Nothing here writes to Unreal.
import { PNG } from 'pngjs';
import { readFileSync } from 'node:fs';
import {measure, visible, neckWidth, builds, compatible} from './tailoring.mjs';
import {pigment} from './regions.mjs';
import {headScale,neighbors,portrait} from './portraits.mjs';
import {residentParts} from './residents.mjs';
export const root = new URL('../../Harbour/Plugins/CartyxPartner/Resources/', import.meta.url);
const local = new URL('./assets/',import.meta.url);
function read(name) { return JSON.parse(readFileSync(new URL(name+'.json',root))); }
export const jobs = read('Catalog').jobs;
const images = new Map();
function image(name) {
  if (!images.has(name)) {
    const src = name.startsWith('@') ? new URL(name.slice(1)+'.png', local) : new URL(name+'.png',root);
    if(images.size>21) images.delete(images.keys().next().value);
    images.set(name,PNG.sync.read(readFileSync(src)));
  }
  return images.get(name);
}
const hex = s => s.match(/../g).map(n=>parseInt(n,16));
const hair=hex('d8542c'),skin=hex('f3bd92'),eyes=hex('e0484a');
const dyeColor = job => hex(job.id==='monk'?'4e8a4c':job.dye);
// Sheet, crop x/y bounds, collar centre, top of collar, first row of floor,
// front seam depth, lateral offset in 544-unit sprite space.
const originals = {
  monk:['@monk',313,627,23,303,469,23,303,11,0],
  sorcerer:['@wardrobe',0,418,860,1254,252,860,1241,9,1],
  barbarian:['@wardrobe-v2',0,512,28,512,320,28,503,11,0],
  druid:['@wardrobe-v2',512,1024,28,512,768,28,503,10,0],
  ranger:['@wardrobe-v2',1024,1536,28,512,1220,28,503,11,0],
  rogue:['@wardrobe-v2',0,512,539,1024,320,539,1014,10,0],
  warlock:['@wardrobe-v2',512,1024,538,1024,768,538,1014,10,0],
  wizard:['@wardrobe-v2',1024,1536,539,1024,1220,539,1015,11,0]
};
export const revisions = jobs.map(j=>j.id);
// These garments were drawn in their final colors, without teal dye masks.
const fullColor = new Set(['barbarian','ranger','rogue','warlock','druid']);
const garments=[
  ['Kit0',313,627,29,313,473,29,299,9,0],
  ['Kit1',313,627,23,313,471,23,298,12,0],
  ['Kit2',313,627,28,313,470,28,300,11,0]
];
export function equipment(job) {
  return job.gear[0].includes('Chain ')?1:job.gear[0].includes('Leather Armor')?2:0;
}
const heads = [
  // Top, bottom, height, pivot, shipping offset
  [15,287,113,473,2], [332,573,97,474,-3],
  [620,869,99,476,-3], [930,1189,103,474,4]
];
const byte=v=>Math.max(0,Math.min(255,Math.round(v)));
const clamp=v=>Math.min(1,Math.max(v,0));
// Landmark positions measured on the right-facing sprites in Faces.png.
// The two short-haired heads include a fragment of skin below the ear.
// Trace the underside of each jaw, retaining the hair and beard around it.
const joins=[
  {x:-1,y:14,nape:-13,ear:-23,chin:1},
  {x:0,y:6,nape:-12,ear:-21,chin:-2},
  {x:0,y:6,nape:-18,ear:-19.5,chin:-1,
    jaw:[[-18,-19.5],[-11,-19.5],[-10,-14],[-8,-10],[-5,-8.7],[2,-6.3],[6,-4.8]]},
  {x:2,y:12,nape:-23,ear:-28.5,chin:2,
    jaw:[[-23,-28.5],[-16,-28.5],[-15.5,-19],[-11,-15],[-6,-11],[0,-9]]}
];
function belowJaw(line,x,y){
  if(!line||y<line[0][1]||x<line[0][0])return false;
  for(let i=1;i<line.length;i++){
    const [right,b]=line[i];
    if(x>right)continue;
    const [left,a]=line[i-1];
    return y>a+(b-a)*(x-left)/(right-left);
  }
  return false;
}
function fittedNeck(point,scale,ox,oy,depth,join,{upper,base}){
  const ear=join.y+join.ear;
  for(let y=Math.floor((ear-3)*scale);y<=depth*scale;y++){
    const v=y/scale, t=clamp(v/ear);
    const radius=base+(upper-base)*clamp((6-v)/12);
    const left=-radius+(join.x+join.nape+radius)*t**1.6-.22*Math.max(0,v);
    const right=radius+.22*Math.max(0,v-3)+2*t;
    for(let x=Math.ceil(left*scale);x<=right*scale;x++){
      const u=x/scale, side=(u-left)/(right-left);
      const edge=depth-5*(2*side-1)**2+3*(2*side-1);
      if(v>edge)continue;
      const shadow=clamp((join.chin+u*.36+4-v)/3);
      const grain=((x*13+y*7+x*y*3)&15)/440;
      const lit=clamp(.975-side*.26-shadow*.21+grain-.08*clamp((v-edge+3)/2));
      const ink=u-left<1.25||right-u<1.25||v>edge-1.25;
      point(ox*scale+x,oy*scale+y,ink?[60,30,32]:
        [byte(244*lit+6),byte(179*lit-7*shadow),byte(140*lit-7*shadow)]);
    }
  }
}
function dye(r,g,b,color,mid){
  const v=(r+2*g+b)*.25, shade=clamp((v-16)/(mid-16)), light=clamp((v-mid)/(218-mid));
  return color.map((c,i)=>byte(([24,14,29][i]*(1-shade)+c*shade)*(1-light)+249*light));
}
function tint(r,g,b,head,cloth) {
  if (head){
    if(b>r+4&&b>g+4)return dye(r,g,b,hair,88);
    if(g>r+2&&g>b+6)return dye(r,g,b,eyes,127);
    if(r>g+19&&g>b+3&&r>68)return [byte(r*(skin[0]+8)/250),byte(g*(skin[1]+8)/198),byte(b*(skin[2]+8)/159)];
  } else if (g>r+4&&b>r+2) return dye(r,g,b,cloth,98);
  return [r,g,b];
}
// Render from the same marker, palette and face data as PartnerTailor. A
// proposed join is anchored to the underside of the jaw, independently of hair.
function boston(job,head,body,variant,build,color,resident) {
  const fit=variant!=='current';
  const tailored=['proposal','unfitted','before','originalsize','trade'].includes(variant);
  const face=tailored&&variant!=='before'?portrait(head,body,build,variant==='originalsize'||variant==='trade'):null;
  const scale=2, width=292*scale,height=408*scale;
  const out=new PNG({width,height}),d=out.data;
  const ox=146,oy=tailored&&body==='female'?142:128;
  function point(x,y,rgb){
    const i=(y*width+x)*4;
    d[i]=rgb[0]; d[i+1]=rgb[1]; d[i+2]=rgb[2]; d[i+3]=255;
  }
  function layer(img,l,r,t,b,cx,cy,s,atX,atY,isHead,paint){
    const raw=img.data;
    const startY=Math.max(0,Math.floor((atY+(t-cy)*s)*scale));
    const endY=Math.min(height,Math.ceil((atY+(b-cy)*s)*scale));
    for(let y=startY;y<endY;y++){
      const v=Math.floor(cy+((y+.5)/scale-atY)/s);
      if(v<t||v>=b)continue;
      for(let x=0;x<width;x++){
        const u=Math.floor(cx+((x+.5)/scale-atX)/s);
        if(u<l||u>=r) continue;
        const k=(v*img.width+u)*4;
        if(raw[k+3]<160)continue;
        const red=raw[k],green=raw[k+1],blue=raw[k+2];
        if(paint){
          const rgb=paint(red,green,blue,u,v);
          if(rgb)point(x,y,rgb);
          continue;
        }
        if(isHead&&face){
          if(!belowJaw(face.edge,u,v))point(x,y,[red,green,blue]);
          continue;
        }
        if(fit&&isHead&&belowJaw(join.jaw,(x+.5)/scale-atX,(y+.5)/scale-atY))continue;
        if(isHead)point(x,y,tint(red,green,blue,true,cloth));
        else if(tailored?visible(job.id,red,green,blue,raw[k+3]):!(red>148&&green<100&&blue>115))
          point(x,y,dress(red,green,blue,u,v));
      }
    }
  }
  if(variant==='trade'){
    const {outfit:a,head:h,tint:workwear}=residentParts(body,resident);
    // Register clothing to the previous pose so changing head size leaves
    // the shirt opening, material masks and soles in exactly the same place.
    const tall=392-oy+face.height-face.drop;
    const chinY=392-tall*(1-a.ratio), seam=chinY-3;
    const torso=(392-seam)/(a.sole-a.collar);
    layer(image('@trades-v1'),a.left,a.right,a.collar,a.sole,a.center,a.sole,torso,ox,392,false,workwear);
    const previous=resident?.previousSize===true;
    const scaleHead=tall*a.ratio/(h.chin-h.top)*(previous?1:h.scale??headScale);
    function jaw(r,g,b,u,v){
      // The new portraits have longer neck stems. Narrow the stem just
      // below the jaw to keep it inside the actual shirt opening.
      const ribbon=h.cell===3&&u<167;
      // The newer men's sheets extend the back of the neck in a straight
      // line below the ear. Taper into the left edge of the open shirt
      // before the chin, then let the existing collar take over.
      if(!previous&&h.cell>=3&&!ribbon&&v<=h.chin){
        const above=(h.chin-v)*scaleHead;
        const behind=(h.headX-u)*scaleHead;
        const nape=41*torso+4+above*.55;
        if(behind>nape)return null;
        if(above<11&&behind>nape-2)return [Math.round(r*.64),Math.round(g*.62),Math.round(b*.62)];
      }
      if(h.tone&&v>h.chin&&!ribbon){
        const half=(body==='female'?35:41)*torso;
        const drop=(v-h.chin)*scaleHead;
        const dx=(u-h.headX)*scaleHead;
        const collar=body==='female'?7.4+.08*dx-.025*dx*dx:8.1+.26*dx-.015*dx*dx;
        if(Math.abs(dx)>half+Math.max(0,4-drop)*1.9||drop>collar)return null;
      }
      return [r,g,b];
    }
    layer(image(h.sheet),h.left,h.right,h.top,h.bottom,h.headX,h.chin,scaleHead,
      ox+(a.neckX-a.center)*torso,chinY,true,jaw);
    return out;
  }
  const candidate=tailored?measure(job.id,body,build,image):
    variant==='previous'&&originals[job.id];
  const [sheet,x0,x1,y0,y1,nx,ny,foot,depth,dx]=candidate||garments[equipment(job)];
  const [top,bottom,h,px,oldY]=heads[head];
  const cloth=dyeColor(job);
  const naturalColor=(tailored||variant==='previous')&&fullColor.has(job.id);
  const dress=pigment(job.id,builds.indexOf(build)+(body==='male'?4:0),tailored?color:'natural',
    (r,g,b)=>naturalColor?[r,g,b]:tint(r,g,b,false,cloth));
  const join=face?face.join:joins[head];
  layer(image(sheet),x0,x1,y0,y1,nx,ny,(392-oy)/(foot-ny),ox,oy,false);
  const radius=head<2?13:15;
  const oldWidth=body==='female'?10:10.5;
  if(fit)fittedNeck(point,scale,ox+dx,oy,depth,join,
    tailored&&variant!=='unfitted'?neckWidth(head,body,build):{upper:oldWidth,base:oldWidth});
  else for(let y=-30*scale;y<=depth*scale;y++)for(let x=-24*scale;x<=24*scale;x++){
    const yy=y/scale;
    const side=(x/scale-dx-(2-yy)*.1)/(radius+Math.max(0,yy-2)*.25);
    const edge=depth-5*side*side+side*3;
    if(Math.abs(side)>1||yy>edge)continue;
    const dark=yy<-7+side*4;
    const v=dark?.52:side>.53?.62:side<-.42?.93:.79;
    const color=Math.abs(side)>.89||yy>edge-1.5?[58,30,32]:
      [byte(skin[0]*v+7),byte(skin[1]*v*.87+3),byte(skin[2]*v*.89+6)];
    point(ox*scale+x,oy*scale+y,color);
  }
  if(face)layer(image('@faces-v4'),face.left,face.left+627,face.top,face.row+627,
    face.pivot,face.chin,face.scale,ox,oy+face.drop,true);
  else layer(image('Faces'),316,633,top,bottom,px,bottom,h/(bottom-top),
    ox+(fit?dx+join.x:0),oy+(fit?join.y:oldY),true);
  return out;
}
// Give both figures the same crown and ground lines for proportional comparison.
function neighbor(head,body,build){
  const {height,drop}=portrait(head,body,build);
  const ref=neighbors[body==='male'?2:0];
  const factor=((body==='male'?264:250)+height-drop)/(ref.foot-ref.top);
  const atlas=image('BostonNeighbors'), out=new PNG({width:584,height:816});
  for(let y=0;y<784;y++){
    const v=Math.floor(ref.foot+(y+.5-784)/(2*factor));
    if(v<ref.top)continue;
    for(let x=0;x<584;x++){
      const u=Math.floor(ref.center+(x+.5-292)/(2*factor));
      if(u<ref.left||u>=ref.right)continue;
      const k=(v*atlas.width+u)*4;
      if(atlas.data[k+3]>=160)out.data.set(atlas.data.subarray(k,k+4),4*(y*584+x));
    }
  }
  return out;
}
const linear=n=>n<=10?n/3294.6:((n/255+.055)/1.055)**2.4;
const srgb=n=>byte(255*(n<.0031308?n*12.92:1.055*n**(1/2.4)-.055));
const lum=rgb=>.30*rgb[0]+.59*rgb[1]+.11*rgb[2];
function classicTint(rgb,light,base,shadow){
  const t=clamp(light/base),v=lum(rgb);
  return rgb.map((c,i)=>c*(shadow[i]*(1-t)+t)*t+(.7*c+.3*v)*.9*Math.max(0,Math.min(.5,light/base-1)));
}
// Classic uses indexed color and stores layer masks in the palette alpha.
// Decode losslessly so fully transparent flag bytes still retain their RGB.
function classic(job,head,body){
  const sex=head<2?'female':'male',face='People/'+sex+'/heads';
  const kit='People/'+body+'/'+(body==='female'?'small':'large')+'/'+job.id;
  const meta=read(face),part=read(kit),out=new PNG({width:74,height:102});
  const layers=(p,m)=>{
    const tex=image(p),pal=image(p+'_palette');
    return (index,row,x,y)=>{
      const idx=index*6,box=m.pieces;
      x-=box[idx+4];y-=box[idx+5];
      if(index<0||x<0||x>=box[idx+2]||y<0||y>=box[idx+3])return;
      const code=tex.data[((y+box[idx+1])*tex.width+x+box[idx])*4];
      if(!code)return;
      const k=(row*pal.width+code)*4;
      return Array.from(pal.data.subarray(k,k+4));
    };
  };
  const suit=layers(kit,part),portrait=layers(face,meta);
  const ids=['faces/human_stern','hair/'+['bun','bob','windswept','wavy'][head],head===3?'beards/full':''].map(s=>meta.parts.indexOf(s));
  const dx=part.head_offsets[2],dy=part.head_offsets[3];
  const dyes=[skin,dyeColor(job),skin,hair,eyes,skin].map(c=>c.map(linear));
  for(let y=0;y<102;y++)for(let x=0;x<74;x++){
    const u=x+31,v=y+16;
    let c=suit(30,1,u,v),flag=c?.[3]||0,exposed=false;
    if(c)c[3]&=63;
    const pick=i=>ids[i]<0?null:portrait(ids[i]*8+1,ids[i],u-dx,v-dy);
    let f;
    if(!(flag&128)&&(f=pick(0))){c=f;exposed=c[3]&128;c[3]&=127;}
    if(!(flag&64)&&(f=pick(2)))c=f;
    if(!(flag&64)&&!exposed&&(f=pick(1))){c=f;c[3]=4;}
    if(!c)continue;
    let rgb=c.slice(0,3).map(linear),value=lum(rgb),kind=c[3],col=dyes[kind-1];
    if(kind===1||kind===3)rgb=classicTint(col,value,kind===1?.56:.33,[.92,.72,.74]);
    if(kind===2)rgb=classicTint(col,value,.115,[.80,.76,.90]);
    if(kind===4)rgb=classicTint(col,value,.66,[.80,.78,.95]);
    if(kind===5)rgb=col.map(n=>n*Math.min(.55+value*1.6,1.5));
    if(kind===6)rgb=col.map((n,i)=>n*(i===2?.5:.4)*Math.min(.5+value,1.2));
    out.data.set([...rgb.map(srgb),255],(y*74+x)*4);
  }
  return out;
}
export function render(job,head,body,variant,build='average',color='natural',resident){
  if(!compatible(head,body))throw new RangeError('Incompatible head and body');
  const img=variant==='npc'?neighbor(head,body,build):variant==='classic'?classic(job,head,body):boston(job,head,body,variant,build,color,resident);
  return PNG.sync.write(img,{deflateLevel:3});
}
export function renderResident(body,options){
  return render(null,body==='male'?2:0,body,'trade','average','natural',options);
}
