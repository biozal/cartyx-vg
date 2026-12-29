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
export const revisions = ['monk','barbarian','druid','ranger','rogue','sorcerer','warlock','wizard'];
// Sheet, crop x/y bounds, collar centre, top of collar, first row of floor,
// front seam depth, lateral offset in 544-unit sprite space.
const options = {
  monk:['@monk',313,627,23,303,469,23,303,11,0],
  barbarian:['@wardrobe',0,418,31,412,252,31,407,11,0],
  druid:['@wardrobe',0,418,443,829,252,443,824,10,1],
  ranger:['@ranger',0,1086,0,1448,576,220,1392,10,2],
  rogue:['@wardrobe',836,1254,443,829,1005,443,824,8,0],
  sorcerer:['@wardrobe',0,418,860,1254,252,860,1241,9,1],
  warlock:['@wardrobe',418,836,860,1254,629,860,1241,9,0],
  wizard:['@wardrobe',836,1254,860,1254,1005,860,1241,10,0]
};
const garments=[
  ['Kit0',313,627,29,313,473,29,299,9,0],
  ['Kit1',313,627,23,313,471,23,298,12,0],
  ['Kit2',313,627,28,313,470,28,300,11,0]
];
export function equipment(job) {
  return job.gear[0].includes('Chain ')?1:job.gear[0].includes('Leather Armor')?2:0;
}
const heads = [
  // Top, bottom, height, pivot, shipping offset, proposed offset, lateral correction
  [15,287,113,473,2,14,-1], [332,573,97,474,-3,5,0],
  [620,869,99,476,-3,3,-2], [930,1189,103,474,4,10,-2]
];
const byte=v=>Math.max(0,Math.min(255,Math.round(v)));
const clamp=v=>Math.min(1,Math.max(v,0));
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
  const candidate=variant==='proposal'&&options[job.id];
  const fit=variant==='fit'||candidate;
  const [sheet,x0,x1,y0,y1,nx,ny,foot,depth,dx]=candidate||garments[equipment(job)];
  const [top,bottom,h,px,oldY,newY,shift]=heads[head];
  const scale=2, width=292*scale,height=408*scale;
  const out=new PNG({width,height}),d=out.data;
  const cloth=dyeColor(job),ox=146,oy=128;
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
        if(!isHead&&red>148&&green<100&&blue>115) continue;
        point(x,y,tint(red,green,blue,isHead,cloth));
      }
    }
  }
  layer(image(sheet),x0,x1,y0,y1,nx,ny,264/(foot-ny),ox,oy,false);
  const radius=fit?(body==='female'?12.5:15):(head<2?13:15);
  for(let y=-30*scale;y<=depth*scale;y++)for(let x=-24*scale;x<=24*scale;x++){
    const yy=y/scale;
    const side=(x/scale-dx-(2-yy)*.1)/(radius+Math.max(0,yy-2)*.25);
    const edge=depth-5*side*side+side*3;
    if(Math.abs(side)>1||yy>edge)continue;
    const dark=yy<(fit?3:-7)+side*4;
    const v=dark?.52:side>.53?.62:side<-.42?.93:.79;
    const color=Math.abs(side)>.89||yy>edge-1.5?[58,30,32]:
      [byte(skin[0]*v+7),byte(skin[1]*v*.87+3),byte(skin[2]*v*.89+6)];
    point(ox*scale+x,oy*scale+y,color);
  }
  layer(image('Faces'),316,633,top,bottom,px,bottom,h/(bottom-top),ox+(fit?dx+shift:0),oy+(fit?newY:oldY),true);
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
