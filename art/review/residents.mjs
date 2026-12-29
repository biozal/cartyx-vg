// All coordinates are in the source atlases. Face IDs are local to each
// outfit. The first entry uses the approved trade sheet without alteration.
import {portrait,trades} from './portraits.mjs';
import {validDye} from './regions.mjs';

const faces={
  female:[
    null,
    {cell:0,top:15,chin:405,headX:285,tone:[.92,.89,.90]},
    {cell:1,top:21,chin:401,headX:776,tone:[1.21,1.30,1.39]},
    {cell:2,top:18,chin:405,headX:1287,tone:[1.23,1.32,1.44]}
  ],
  male:[
    null,
    {cell:3,top:524,chin:920,headX:272,tone:[1.05,1.12,1.13]},
    {cell:4,top:536,chin:940,headX:754,tone:[1.06,1.04,1.09]},
    {cell:5,top:532,chin:933,headX:1271,tone:[.70,.63,.60],scale:.93}
  ]
};
// One row per outfit palette. First column is the dress/shirt, second is the apron.
export const workDyes={
  female:[['natural','natural'],['255f66','c9ab79'],['84531f','384b74'],['484680','9d555c']],
  male:[['natural','natural'],['933d37','503735'],['4c7758','af7035'],['ceb38b','2a4752']]
};

// Keep the apron, trim and exposed skin distinct, even when their source
// colors are near each other. Polygons describe occlusion in trades-v1.png.
function inside(x,y,points){
  let hit=false;
  for(let i=0,j=points.length-2;i<points.length;j=i,i+=2){
    const a=points[i+1],b=points[j+1];
    if((a>y)!==(b>y)&&x<points[i]+(points[j]-points[i])*(y-a)/(b-a))hit=!hit;
  }
  return hit;
}
// Landmarks on the registered 584 × 816 standing poses, before scaling.
const paper=[345,367,410,362,375,467,315,475];
const sellerArm=[229,441,248,421,263,420,296,439,311,428,328,431,340,441,326,461,308,462];
const sellerHand=[368,429,382,418,396,419,399,438,392,453,369,448];
const skirtApron=[314,469,359,465,387,521,407,611,389,624,390,640,376,651,374,662,
  347,680,320,682,286,678,270,655,270,645,250,634,261,556,275,513,301,490];
const trim=[267,294,311,287,340,304,354,334,337,343,296,341,269,312,249,303];
const bib=[277,326,299,327,345,325,352,332,357,363,367,411,363,425,400,603,359,615,
  269,615,246,612,248,598,228,590,232,552,217,555,200,548,214,493,251,414,273,397,281,368];
const cooperArm=[171,394,189,386,217,390,240,436,252,430,287,439,292,452,271,474,249,472,229,467,195,444];
const cooperHand=[364,418,379,411,386,433,404,443,415,451,407,469,377,477,366,457];
const leftStrap=[246,274,261,274,288,315,296,325,301,357,289,356,279,328];
const rightStrap=[309,280,320,276,354,313,363,359,354,360,342,327];
function registration(body){
  const a=trades[body],p=portrait(body==='female'?0:2,body,'average',true);
  const tall=(body==='female'?250:264)+p.height-p.drop;
  return 2*(tall*(1-a.ratio)+3)/(a.sole-a.collar);
}
const reference={female:registration('female'),male:registration('male')};
export function material(body,u,v,r,g,b){
  const seller=body==='female',a=trades[body];
  const scale=reference[body];
  const x=292+(u-a.center)*scale,y=784+(v-a.sole)*scale;
  if(seller){
    if(y<342&&inside(x,y,trim))return r>g+40&&g>b+19?'skin':null;
    if(y>=419&&y<=464&&(inside(x,y,sellerArm)||inside(x,y,sellerHand)))return 'skin';
    if(y>=360&&y<476&&inside(x,y,paper))return null;
    if(y>=466&&y<=683&&inside(x,y,skirtApron))return 'apron';
    if(y>748||y>=734&&x>352||y>=739&&x<259)return null;
    if(y>=395&&y<=459&&x<250&&b<g+1)return null;
    if(r>g+5&&r>b+3&&b>=g-5)return 'upper';
  }else{
    if(y<318&&x>=270&&x<=324&&g>b+8&&r>g+20)return 'skin';
    if(y>=381&&y<=484&&(inside(x,y,cooperArm)||inside(x,y,cooperHand)))return 'skin';
    if(y<365&&(inside(x,y,leftStrap)||inside(x,y,rightStrap)))return null;
    if(y<428&&b>g+1&&r<b+8)return 'upper';
    if(y>618||!inside(x,y,bib)||b>=r-1)return null;
    if(y<350&&g>115&&g>b+24)return null;
    if(r>g+4&&r>b+6)return 'apron';
  }
  return null;
}
const clamp=n=>Math.min(1,Math.max(0,n));
const byte=n=>Math.max(0,Math.min(255,Math.round(n)));
function swatch(code){
  if(!validDye(code))throw new RangeError('Invalid workwear dye');
  return code==='natural'?null:code.match(/../g).map(v=>parseInt(v,16));
}

export function residentParts(body,{face=0,upper='natural',apron='natural'}={}){
  if(!Object.hasOwn(faces,body)||!Number.isInteger(face)||face<0||face>=faces[body].length)
    throw new RangeError('Invalid resident');
  const portrait=faces[body][face],outfit=trades[body];
  const colors={upper:swatch(upper),apron:swatch(apron)};
  const left=portrait?512*(portrait.cell%3):outfit.left;
  const head=portrait?{...portrait,sheet:'@townspeople-v1',left,right:left+512,bottom:portrait.cell<3?512:1024}:
    {...outfit,sheet:'@trades-v1',bottom:315};
  function tint(r,g,b,x,y){
    const original=[r,g,b];
    if(!portrait&&!colors.upper&&!colors.apron)return original;
    const part=material(body,x,y,r,g,b);
    if(part==='skin'&&portrait)return original.map((c,i)=>byte(c*portrait.tone[i]));
    const target=colors[part];
    if(!target)return original;
    // Preserve folds, leather grain and the darkest contour on both materials.
    const v=r*.30+g*.58+b*.12;
    const mid=body==='female'?(part==='upper'?74:126):(part==='upper'?107:90);
    const shade=clamp((v-12)/(mid-12)),light=clamp((v-mid)/(242-mid)),mix=clamp((v-14)/19);
    return target.map((c,i)=>{
      const dyed=([14,10,16][i]*(1-shade)+c*shade)*(1-light)+light*245;
      return byte(original[i]+(dyed-original[i])*mix);
    });
  }
  return {head,outfit,tint};
}
