import {test} from 'node:test';
import assert from 'node:assert/strict';
import {PNG} from 'pngjs';
import {renderResident,render,jobs} from './render.mjs';
import {workDyes} from './residents.mjs';

test('resident options reject missing identities and invalid swatches',()=>{
  for(const face of [-1,4,1.1,'1'])assert.throws(()=>renderResident('male',{face}),RangeError);
  for(const apron of ['zzz','12345678',null])assert.throws(()=>renderResident('female',{apron}),RangeError);
  assert.throws(()=>renderResident('child',{}),RangeError);
});

for(const body of ['female','male']){
  const seller=body==='female';
  const pixel=(x,y)=>(584*y+x)*4;
  const samples=seller?
    [[283,443],[381,436],[363,404],[224,410],[258,757]]:
    [[205,414],[393,452],[407,373],[286,323],[230,745]];
  const raw=(face,upper='natural',apron='natural')=>PNG.sync.read(renderResident(body,{face,upper,apron})).data;
  test(body+' head comparison keeps the outfit fixed',()=>{
    for(let face=0;face<4;face++){
      const before=PNG.sync.read(renderResident(body,{face,previousSize:true})).data;
      const after=raw(face);
      const top=data=>Math.floor(data.findIndex((v,i)=>i%4===3&&v>160)/(584*4));
      const chin=seller?284:267;
      assert(Math.abs((chin-top(after))/(chin-top(before))-(!seller&&face===3?.93:.96))<.012);
      const shirt=pixel(0,chin+24);
      assert(before.subarray(shirt).equals(after.subarray(shirt)));
      if(!seller&&face===3){
        // A horizontal shelf at the nape used to jump ten pixels at the jaw.
        const left=y=>after.subarray(pixel(0,y),pixel(0,y+1)).findIndex((v,i)=>i%4===3&&v>160)>>2;
        for(let y=254;y<=271;y++)assert(Math.abs(left(y)-left(y-1))<=2,'neck ledge at '+y);
      }
    }
  });
  test(body+' faces have distinct silhouettes, fitted collars and stable footwear',()=>{
    const faces=[];
    const original=render(jobs[0],seller?0:2,body,'trade');
    assert(original.equals(renderResident(body,{face:0})));
    for(let i=0;i<4;i++){
      const img=raw(i);
      const chin=seller?284:266;
      for(let y=chin-10;y<chin+24;y++)for(let x=282;x<298;x++)
        assert(img[pixel(x,y)+3]>0,'gap at collar '+[i,x,y]);
      const alpha=img.subarray(0,pixel(0,chin-24)).filter((_,k)=>k%4===3);
      for(const prior of faces)assert(!prior.equals(alpha),'duplicate head silhouette');
      faces.push(alpha);
      assert(img.subarray(pixel(0,715)).equals(PNG.sync.read(original).data.subarray(pixel(0,715))));
    }
  });

  test(body+' presets are distinct and the two dyes do not recolor people or props',()=>{
    for(let face=0;face<4;face++){
      const base=raw(face),upper=raw(face,'0ba8a2'),apron=raw(face,'natural','ee801a');
      const combined=raw(face,'0ba8a2','ee801a');
      let shirts=0,aprons=0;
      for(let i=0;i<base.length;i+=4){
        if(base[i+3]!==combined[i+3])assert.fail('silhouette changed');
        let a=false,b=false;
        for(let k=i;k<i+3;k++){
          a||=base[k]!==upper[k];b||=base[k]!==apron[k];
          if(combined[k]!==upper[k]+apron[k]-base[k])assert.fail('tint crossed seams');
        }
        if(a&&b)assert.fail('overlapping dyes');
        shirts+=a;aprons+=b;
      }
      assert(shirts>3000&&aprons>3000);
      assert(base.subarray(0,pixel(0,seller?280:256)).equals(combined.subarray(0,pixel(0,seller?280:256))));
      for(const [x,y] of samples){
        const k=pixel(x,y);
        assert(base[k+3]>0&&base.subarray(k,k+4).equals(combined.subarray(k,k+4)),'protected detail '+[x,y]);
      }
      const variants=workDyes[body].map(([u,a])=>raw(face,u,a));
      for(let i=1;i<variants.length;i++)assert(variants.slice(0,i).every(v=>!variants[i].equals(v)));
    }
  });
}
