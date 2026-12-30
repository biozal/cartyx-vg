// Dye boundaries on the fitted wardrobe sheets. Coordinates are half-size
// source pixels, local to each 192 x 256 cell. Each row lists the four women's
// cuts then the four men's cuts. Waist center, seam height, half-width, boot top.
// Anchoring the seams separately keeps the larger shapes and their sloped belts
// independent of the selected face and the on-screen sprite size.
const cuts={
  barbarian:[
    [113,85,20,159],[107,85,22,161],[102,83,23,159],[102,89,31,167],
    [112,93,22,171],[107,93,24,170],[101,91,27,171],[102,99,36,177]],
  ranger:[
    [114,87,16,181],[109,87,20,181],[100,86,21,181],[103,88,27,184],
    [112,92,18,183],[109,92,22,183],[97,91,25,184],[104,101,33,188]],
  rogue:[
    [112,94,17,190],[106,94,22,191],[103,94,23,189],[100,100,30,195],
    [111,99,21,193],[105,99,24,194],[101,99,26,192],[102,109,34,197]],
  druid:[
    [112,79,14,177],[109,79,17,177],[102,78,19,177],[103,80,25,179],
    [111,87,17,185],[106,87,20,184],[100,87,23,184],[102,93,30,187]],
  warlock:[
    [116,80,15,213],[109,80,18,212],[103,80,21,212],[102,85,27,216],
    [111,87,17,209],[107,88,22,209],[99,89,24,209],[101,101,31,214]],
  bard:[
    [103,94,17,195],[101,94,20,195],[104,94,20,195],[105,96,27,197],
    [101,101,19,196],[102,101,22,196],[102,101,25,197],[105,111,31,201]],
  fighter:[
    [108,94,21,180],[104,94,23,180],[102,94,24,180],[102,94,29,180],
    [107,97,22,185],[105,97,24,185],[103,97,26,185],[105,101,32,189]],
  monk:[
    [112,90,19,195],[108,91,22,196],[105,92,24,196],[110,94,30,197],
    [109,97,19,202],[105,98,22,202],[104,96,25,204],[109,104,32,206]],
  sorcerer:[
    [108,76,16,193],[103,76,18,192],[103,76,21,194],[103,75,28,198],
    [104,83,16,204],[101,85,20,204],[101,85,22,204],[105,85,30,206]],
  wizard:[
    [100,75,15,216],[100,75,18,216],[98,75,19,215],[103,75,27,217],
    [100,86,17,224],[97,86,20,224],[97,86,22,224],[105,87,30,226]]
};
export const slots=['upper','pants','cloak','belt'];
export const validDye=s=>typeof s==='string'&&/^(natural|[0-9a-f]{6})$/.test(s);
export function validPalette(colors){
  return colors && typeof colors==='object' && !Array.isArray(colors) &&
    Object.entries(colors).every(([k,v])=>slots.includes(k)&&validDye(v));
}
export function paletteFor(colors={}){
  if(typeof colors==='string')colors={upper:colors};
  if(!validPalette(colors))throw Error('Invalid dye selection');
  return Object.fromEntries(slots.map(k=>[k,colors[k]??'natural']));
}

const clamp=x=>Math.max(0,Math.min(1,x));
const inside=(x,l,r)=>x>=l&&x<=r;
const red=(r,g,b)=>clamp((r-1.84*g-3)/13)*clamp((r-g-4*Math.max(g-b,0)-8)/15);
// Shoulder fur and skin overlap in color. Trace the underside of the pelt
// separately on each cut, in cell coordinates, to keep dye off the arms.
const pelts=[
  [72,66,80,44,94,34,107,38],[62,68,72,46,86,36,101,38],
  [55,62,66,43,80,33,95,36],[45,64,57,45,75,34,96,39],
  [65,67,78,45,88,36,105,36],[56,66,72,42,86,34,102,36],
  [44,61,57,41,75,32,94,34],[38,69,54,44,72,37,97,40]
];
function pelt(i,x,y){
  const p=pelts[i];
  if(x<p[0])return y<p[1];
  for(let j=2;j<p.length;j+=2){
    if(x>p[j])continue;
    const t=(x-p[j-2])/(p[j]-p[j-2]);
    return y<p[j-1]*(1-t)+p[j+1]*t;
  }
  return false;
}

// Pick exactly one material for every pixel. Treat the long hem of robes
// as the lower layer, the shoulder pelt as the cloak and sashes as belts.
function zone(id,x,y,w,boot,r,g,b,index){
  const ax=Math.abs(x),teal=g>r+2&&b>r, golden=r>g+20&&g>b+18;
  switch(id){
    case 'barbarian': {
      if(y>boot)return;
      const [cx,cy]=cuts.barbarian[index];
      if(pelt(index,x+cx,y+cy))return 'cloak';
      if(inside(y,-9+.055*x,8+.055*x)&&ax<w+2)return 'belt';
      if(y>7&&y<57&&inside(x,4,w+3)&&golden&&g>r*.59)return 'belt';
      if(red(r,g,b)>.05)return y<0?'upper':'pants';
      if(y>48&&ax<w+13&&r-g<43&&g-b<18)return 'pants';
      return;
    }
    case 'ranger': {
      if(g>r*.84&&b<g-2&&r-g<25)return 'cloak';
      if(inside(y,-5+x*.087,5+x*.087)&&ax<w+1)return 'belt';
      if(y>boot||y<0&&x< -w-22||inside(y,-1,45)&&
        (x< -w-3+y*.27||x>w+2+y*.16))return;
      // Trousers show through the opening of the split overcoat.
      const opening=inside(x,4-(w+5)*.44-(y-44)*.16,w*.76+(y-44)*.11);
      if(y>44-.08*x && opening)return 'pants';
      if(y>86&&x<0&&x> -w-12&&r-g<27)return 'pants';
      if(y<10&&ax<w+18||y<90&&ax<w+2+y*.24)return 'upper';
      return;
    }
    case 'rogue': {
      if(y< -49-.16*x+Math.max(-x-14,0)*.47-.32*(w-20))return 'cloak';
      if(inside(y,-5+x*.13,4+x*.12)&&ax<w+2)return 'belt';
      if(inside(y,0,22)&&inside(x,-w-3,-w+17)&&y<23-Math.abs(x+w-6)*.37)return 'belt';
      if(y>=boot||y>28&&ax>w+23)return;
      const seam=30+Math.abs(x-9)*.42;
      if(y>seam&&ax<w+16)return 'pants';
      if(y<seam&&(y<0||ax<w+6))return 'upper';
      return;
    }
    case 'druid': {
      if(golden&&((ax<w+2&&Math.abs(y-x*.12)<5)||(y>0&&y<53&&inside(x,w-9,w+3))))return 'belt';
      if(y>boot)return;
      if(g>b+3&&g>=r-13){
        const lime=r>=g*.963&&b<g*.68;
        if(y<0&&x>=-w-2&&x<=w+6&&inside(y+.8*x,-36,-8)&&lime)return 'cloak';
        if(y>=0&&x>3-y*.50&&x<w&&lime)return 'cloak';
        return 'upper';
      }
      if(y>54&&y<boot&&ax<w+10&&r>g+4&&b<g+4&&!golden)return 'pants';
      return;
    }
    case 'warlock': {
      if(y>=boot)return;
      if(Math.abs(y-.18*x)<6&&ax<=w+1 ||
        inside(y,3,51)&&inside(x,4,w+4)&&g>b+8&&r>g+14)return 'belt';
      if(y< -43+Math.abs(x-6)*.11-(w-16)*.45||x< -w-4&&y<50)return 'cloak';
      if(y>9&&r>1.55*g&&r-g>2*(g-b)+3)return 'pants';
      if(y>97-ax*.7&&ax<w+6)return 'pants';
      if(y<4||x<w+6)return 'upper';
      return;
    }
    case 'fighter':
    case 'bard': {
      if(y>=boot)return;
      if(teal||g>r-5&&b>=r-6&&y>20&&y<65)return id==='bard'||y<0?'cloak':'upper';
      if(inside(y,-5+x*.065,5+x*.065)&&ax<w+3 ||
        inside(y,0,21)&&inside(x,-w-3,-w+15)&&r>g+5)return 'belt';
      if(y>33&&ax<w+9&&!golden&&(id==='bard'||y>46||ax<8))return 'pants';
      if(y<36&&(y< -2||ax<w+2)&&(!golden||id==='bard')&&!(id==='bard'&&r>160&&g>135))return 'upper';
      return;
    }
    case 'monk': {
      if(y>boot)return;
      const sash=r>g+7&&b>=g-5;
      if(sash&&(Math.abs(y)<12&&ax<w+2||y>=0&&y<54&&inside(x,5,w+14)))return 'belt';
      if(y>45&&y<66+Math.max(0,9-ax)*.45&&ax<w+15)return 'upper';
      if(y>62&&ax<w+17)return 'pants';
      if(teal||g>=r-5&&b>=r-7)return 'upper';
      return;
    }
    case 'sorcerer': {
      if(y>boot||golden||inside(y,5,44)&&ax>w+4&&g>r*.53)return;
      if(r>g+10&&r>b+4){
        if(Math.abs(y)<10&&ax<w+1)return 'belt';
        if(y> -4&&ax>w+10&&r>135&&g>70)return;
        return y< -10&&ax<w*.8?'upper':'cloak';
      }
      if(teal||y>34&&ax<w+14&&r-g<12){
        if(y>32&&Math.abs(x-2)>12-(y-32)*.05||y>105)return 'pants';
        return 'upper';
      }
      return;
    }
    case 'wizard': {
      if(inside(y,-5-.07*x,6-.07*x)&&ax<w+1&&r>g+5&&!golden)return 'belt';
      if(y>boot||golden)return;
      if(teal||b>r+6){
        if(y< -33-.2*x&&x< -3||y< -26&&x< -w-4)return 'cloak';
        if(b>g+7&&y>28)return 'pants';
        return 'upper';
      }
      if(y>53&&x>=0&&x<20&&r>160&&b>110)return 'pants';
      return;
    }
  }
}

// Reuse the fitting room's hand-traced seams at the exact source
// texel sampled by Unreal's class atlas. Zero leaves hardware alone.
export function materialId(id,index,r,g,b,u,v){
  const [cx,cy,w,boots]=cuts[id][index];
  const x=(u+.5)/2-192*(index%4)-cx,y=(v+.5)/2-256*Math.floor(index/4)-cy;
  const slot=zone(id,x,y,w,boots-cy,r,g,b,index);
  // The monk's lapel and shoulder trim take the cloak dye.
  if(id==='monk'&&y< -28&&r>g+8&&g>b+6)return 3;
  if(id==='fighter'&&y<boots-cy&&r>g+14&&r>b+12&&b>=g-6)return 3;
  return slots.indexOf(slot)+1;
}
const midtones={rogue:66,ranger:92,warlock:75,druid:88,barbarian:84};
export function pigment(id,index,selection,original){
  const colors=paletteFor(selection);
  if(slots.every(k=>colors[k]==='natural'))return original;
  const gear=['cleric','paladin'].includes(id)?'fighter':id;
  const [cx,cy,width,boots]=cuts[gear][index];
  const left=192*(index%4)+cx,top=256*Math.floor(index/4)+cy;
  const rgb={};
  for(const k of slots)if(colors[k]!=='natural')rgb[k]=colors[k].match(/../g).map(c=>parseInt(c,16));
  return (r,g,b,u,v)=>{
    const slot=zone(gear,(u+.5)/2-left,(v+.5)/2-top,width,boots-cy,r,g,b,index);
    const color=rgb[slot];
    if(!color)return original(r,g,b);
    const value=.3*r+.58*g+.12*b;
    const mid=gear==='barbarian'&&slot==='cloak'?183:slot==='pants'?74:midtones[gear]||95;
    const shade=clamp((value-10)/(mid-10)),shine=clamp((value-mid)/(240-mid));
    const amount=gear==='barbarian'&&slot==='upper'?red(r,g,b):clamp((value-14)/19);
    return [r,g,b].map((c,i)=>{
      const dyed=((1-shade)*[14,10,16][i]+shade*color[i])*(1-shine)+shine*245;
      return Math.round(c+(dyed-c)*amount);
    });
  };
}
