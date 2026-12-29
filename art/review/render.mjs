// A read-only sprite previewer for the review site. Nothing here writes to Unreal.
import { PNG } from 'pngjs';
import { readFileSync } from 'node:fs';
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
const previous = {
  monk:['@monk',313,627,23,303,469,23,303,11,0],
  barbarian:['@wardrobe',0,418,31,412,252,31,407,11,0],
  druid:['@wardrobe',0,418,443,829,252,443,824,10,1],
  ranger:['@ranger',0,1086,0,1448,576,220,1392,10,2],
  rogue:['@wardrobe',836,1254,443,829,1005,443,824,8,0],
  sorcerer:['@wardrobe',0,418,860,1254,252,860,1241,9,1],
  warlock:['@wardrobe',418,836,860,1254,629,860,1241,9,0],
  wizard:['@wardrobe',836,1254,860,1254,1005,860,1241,10,0]
};
// Only Wizard still uses teal to mark dyeable cloth. Crops start below
// the registration dots, so the Warlock's violet highlights stay intact.
const revised = {
  barbarian:['@wardrobe-v2',0,512,28,512,320,28,503,11,0],
  druid:['@wardrobe-v2',512,1024,28,512,768,28,503,10,0],
  ranger:['@wardrobe-v2',1024,1536,28,512,1220,28,503,11,0],
  rogue:['@wardrobe-v2',0,512,539,1024,320,539,1014,10,0],
  warlock:['@wardrobe-v2',512,1024,538,1024,768,538,1014,10,0],
  wizard:['@wardrobe-v2',1024,1536,539,1024,1220,539,1015,11,0]
};
export const revisions = [...Object.keys(revised),'monk','sorcerer'];
const garments=[
  ['Kit0',313,627,29,313,473,29,299,9,0],
  ['Kit1',313,627,23,313,471,23,298,12,0],
  ['Kit2',313,627,28,313,470,28,300,11,0]
];
export function equipment(job) {
  return job.gear[0].includes('Chain ')?1:job.gear[0].includes('Leather Armor')?2:0;
}
const heads = [
  // Top, bottom, height, pivot, shipping offset, original proposal Y and X
  [15,287,113,473,2,14,-1], [332,573,97,474,-3,5,0],
  [620,869,99,476,-3,3,-2], [930,1189,103,474,4,10,-2]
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
// One collar width for every head on a given frame. The back of the neck
// slopes from the ear into the collar, while the throat tucks under the jaw.
function fittedNeck(point,scale,ox,oy,depth,body,join){
  const radius=body==='female'?10:10.5;
  const ear=join.y+join.ear;
  for(let y=Math.floor((ear-3)*scale);y<=depth*scale;y++){
    const v=y/scale, t=clamp(v/ear);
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
function boston(job,head,body,variant) {
  const fit=variant==='fit'||variant==='proposal';
  const earlier=variant==='previous'||variant==='unfitted';
  const useNew=(variant==='proposal'||variant==='unfitted')&&revised[job.id];
  const naturalColor=useNew&&job.id!=='wizard';
  const candidate=useNew||(['previous','proposal','unfitted'].includes(variant)&&previous[job.id]);
  const [sheet,x0,x1,y0,y1,nx,ny,foot,depth,dx]=candidate||garments[equipment(job)];
  const [top,bottom,h,px,oldY,newY,shift]=heads[head];
  const scale=2, width=292*scale,height=408*scale;
  const out=new PNG({width,height}),d=out.data;
  const cloth=dyeColor(job),ox=146,oy=128;
  const join=joins[head];
  function point(x,y,rgb){
    const i=(y*width+x)*4;
    d[i]=rgb[0]; d[i+1]=rgb[1]; d[i+2]=rgb[2]; d[i+3]=255;
  }
  function layer(img,l,r,t,b,cx,cy,s,atX,atY,isHead){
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
        if(fit&&isHead&&belowJaw(join.jaw,(x+.5)/scale-atX,(y+.5)/scale-atY))continue;
        if(!isHead&&naturalColor)point(x,y,[red,green,blue]);
        else if(isHead||!(red>148&&green<100&&blue>115))
          point(x,y,tint(red,green,blue,isHead,cloth));
      }
    }
  }
  layer(image(sheet),x0,x1,y0,y1,nx,ny,264/(foot-ny),ox,oy,false);
  const radius=earlier?(body==='female'?12.5:15):(head<2?13:15);
  if(fit)fittedNeck(point,scale,ox+dx,oy,depth,body,join);
  else for(let y=-30*scale;y<=depth*scale;y++)for(let x=-24*scale;x<=24*scale;x++){
    const yy=y/scale;
    const side=(x/scale-dx-(2-yy)*.1)/(radius+Math.max(0,yy-2)*.25);
    const edge=depth-5*side*side+side*3;
    if(Math.abs(side)>1||yy>edge)continue;
    const dark=yy<(earlier?3:-7)+side*4;
    const v=dark?.52:side>.53?.62:side<-.42?.93:.79;
    const color=Math.abs(side)>.89||yy>edge-1.5?[58,30,32]:
      [byte(skin[0]*v+7),byte(skin[1]*v*.87+3),byte(skin[2]*v*.89+6)];
    point(ox*scale+x,oy*scale+y,color);
  }
  layer(image('Faces'),316,633,top,bottom,px,bottom,h/(bottom-top),
    ox+(fit?dx+join.x:earlier?dx+shift:0),oy+(fit?join.y:earlier?newY:oldY),true);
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
export function render(job,head,body,variant){
  const img=variant==='classic'?classic(job,head,body):boston(job,head,body,variant);
  return PNG.sync.write(img,{deflateLevel:3});
}
