// Body art is authored per garment, independently of the head or equipment slots.
export const builds = ['slim','average','muscular','heavy'];
export const headsByBody={female:[0,1],male:[2,3]};
export function compatible(head,body){
  return Object.hasOwn(headsByBody,body)&&headsByBody[body].includes(head);
}
const garment = id => ['cleric','paladin'].includes(id) ? 'fighter' : id;
const measurements = new Map();

// A few sheets have a faint near-white matte. Ignore that and the registration
// marks when measuring the collar and the soles, then use the same cutout to draw.
export function visible(id,r,g,b,a){
  return a>=160 && (id!=='warlock'||Math.min(r,g,b)<184) && !(r>148&&g<100&&b>115);
}
export function measure(id,body,build,image){
  const sheet='@fit-'+garment(id);
  const col=builds.indexOf(build), row=Number(body==='male');
  const key=sheet+row+col;
  if(measurements.has(key))return measurements.get(key);
  const {data,width,height}=image(sheet);
  const x0=Math.round(width*col/4), x1=Math.round(width*(col+1)/4);
  const y0=Math.round(height*row/2), y1=Math.round(height*(row+1)/2);
  let total=0,points=0,top=y1,foot=0;
  for(let y=y0;y<y1;y++){
    let pixels=0;
    for(let x=x0;x<x1;x++){
      const k=4*(width*y+x);
      const r=data[k],g=data[k+1],b=data[k+2],a=data[k+3];
      if(y<y0+84 && a>=160 && r>148&&g<100&&b>115){
        total+=x;points++;
      }
      if(visible(id,r,g,b,a))pixels++;
    }
    if(pixels>=7){top=Math.min(top,y);foot=y+1}
  }
  if(!points||foot-top<.68*(y1-y0))throw Error('Invalid collar or foot on '+key);
  const anchor=Math.round(total/points);
  const depth=id==='warlock'?15:10;
  const part=[sheet,x0,x1,top,foot,anchor,top,foot,depth,0];
  measurements.set(key,part);
  return part;
}

// Taper from the jaw to the collar of the matching build.
export function neckWidth(head,body,build){
  if(!compatible(head,body))throw new RangeError('Incompatible head and body');
  const i=builds.indexOf(build);
  const upper=(head>=2?[12.5,14,15.5,15]:[9.5,10,11,11.5])[i];
  const base=(body==='male'?[12,13.5,15.5,15]:[9.5,10,11,11.5])[i];
  return {upper,base:(upper+2*base)/3};
}
