// Body art is authored per garment, independently of the head or equipment slots.
export const builds = ['slim','average','muscular','heavy'];
const garment = id => ['cleric','paladin'].includes(id) ? 'fighter' : id;
const measurements = new Map();
export const validDye = s => typeof s === 'string' && /^(natural|[0-9a-f]{6})$/.test(s);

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

// Cool teal marks the trim on the original Boston garments. The other sheets
// have their own base hues. Preserve value, weave and the original skin colors.
const clamp = n=>Math.max(0,Math.min(1,n));
const byte = n=>Math.round(Math.max(0,Math.min(255,n)));
function mask(id,r,g,b){
  const teal=clamp((g-r-1)/7)*clamp((b-r)/6);
  switch(id){
    case 'barbarian':
      // Red weave has much less green than even the deepest skin shadows.
      return clamp((r-1.84*g-3)/13)*clamp((r-g-4*Math.max(g-b,0)-8)/15);
    case 'warlock':
      return clamp((r-g-9)/25)*clamp((r-g-2.2*Math.abs(g-b)-3)/14);
    case 'druid':
      return clamp((g-b-3)/12)*clamp((g-r+12)/14);
    case 'ranger':
      return Math.max(.38*leather(r,g,b),clamp((g-b-2)/12)*clamp((g-r*.82)/10));
    case 'rogue':
      return clamp((b-g+14)/12)*clamp((190-r)/55);
    case 'bard':
      return Math.max(.48*leather(r,g,b),teal);
    case 'paladin':
    case 'cleric':
    case 'fighter':
      // The steel takes a quieter tint than the scarf and tabard.
      return Math.max(teal,.46*clamp((36-Math.abs(r-b))/20)*clamp((r-22)/24));
    default:
      return teal;
  }
}
function leather(r,g,b){
  return clamp((r-g-5)/16)*clamp((g-b-3)/9)*clamp((195-r)/50);
}
const midtones={rogue:65,ranger:114,druid:89,barbarian:82,warlock:73};
export function pigment(id,custom,original){
  const color=custom==='natural'?null:custom.match(/../g).map(n=>parseInt(n,16));
  const mid=midtones[id]||98;
  return (r,g,b)=>{
    if(!color)return original(r,g,b);
    const a=mask(id,r,g,b);
    if(!a)return [r,g,b];
    const value=.3*r+.58*g+.12*b;
    const shade=clamp((value-9)/(mid-9)), shine=clamp((value-mid)/(232-mid));
    return [r,g,b].map((c,i)=>{
      const dyed=((1-shade)*[13,10,18][i]+shade*color[i])*(1-shine)+shine*249;
      return byte(c+(dyed-c)*a);
    });
  };
}

// Broader heads need extra room under the jaw. Ease into the collar of the
// selected body so switching to a male face on a slim woman still fits.
export function neckWidth(head,body,build){
  const i=builds.indexOf(build);
  const upper=(head>=2?[12.5,14,15.5,15]:[9.5,10,11,11.5])[i];
  const base=(body==='male'?[12,13.5,15.5,15]:[9.5,10,11,11.5])[i];
  return {upper,base:(upper+2*base)/3};
}
