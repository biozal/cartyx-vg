import {builds} from './tailoring.mjs';

// BostonNeighbors.png, using the standing crops from FNeighbors::Dress.
// Crown and chin are measured on hatless adults. Exclude hands and props.
export const neighbors=[
  {name:'Print seller',left:56,right:346,center:203,top:367,chin:454,foot:715},
  {name:'Innkeeper',left:1100,right:1420,center:1240,top:8,chin:95,foot:354},
  {name:'Cooper',left:755,right:1059,center:895,top:729,chin:813,foot:1079},
  {name:'Shopkeeper',left:67,right:340,center:201,top:8,chin:96,foot:354}
];
const landmarks=[
  // Coordinates in faces-v4.png. The jaw contour omits painted neck remnants.
  {top:15,chin:542,pivot:305,ear:442,nape:222,drop:4,
    edge:[[222,443],[253,441],[248,484],[262,505],[283,504],[283,490],[302,503],[365,528],[420,542]]},
  {top:74,chin:540,pivot:930,ear:443,nape:853,drop:4,
    edge:[[853,447],[867,447],[866,478],[889,492],[906,503],[939,515],[984,528],[1040,540]]},
  {top:647,chin:1139,pivot:316,ear:1027,nape:218,drop:4,
    edge:[[215,1016],[249,1031],[271,1030],[274,1063],[282,1085],[300,1099],[410,1128],[443,1137]]},
  {top:646,chin:1186,pivot:913,ear:1031,nape:815,drop:11,
    edge:[[815,1021],[851,1036],[863,1035],[860,1082],[870,1100],[907,1127]]}
];
export const headScale=.96;
export function portrait(head,body,build,previousSize=false){
  const p=landmarks[head], i=builds.indexOf(build);
  const torso=body==='female'?250:264;
  // Crown to chin / crown to sole. Scale both axes together and register
  // at the jaw. Curls extending below the chin don't count as head height.
  // At 178 px the swept hair spanned 48 px beside the cooper's 45.
  // Reduce the larger silhouette more than the narrower bearded portrait.
  const previousRatio=[.242,.248,.254,.254][i]*[1,1,.92,.97][head];
  const height=(torso-p.drop)*previousRatio/(1-previousRatio)*(previousSize?1:headScale);
  const ratio=height/(torso-p.drop+height);
  const scale=height/(p.chin-p.top);
  const join={x:0,y:p.drop,ear:(p.ear-p.chin)*scale,nape:(p.nape-p.pivot)*scale,chin:0};
  return {...p,scale,join,ratio,height,left:(head%2)*627,row:head<2?0:627};
}

// Heads and work clothes are separate parts. Anchor each at the neck and
// register the soles on the same line as the fitted player sprites.
export const trades={
  female:{name:'Print seller',left:0,right:627,top:18,chin:267,headX:345,
    collar:353,neckX:335,sole:1240,center:332,ratio:.235},
  male:{name:'Cooper',left:627,right:1254,top:16,chin:267,headX:907,
    collar:357,neckX:903,sole:1239,center:915,ratio:.232}
};
