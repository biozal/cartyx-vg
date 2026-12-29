import assert from 'node:assert/strict';
import {test} from 'node:test';
import {PNG} from 'pngjs';
import {jobs,render} from './render.mjs';
import {builds,neckWidth,headsByBody} from './tailoring.mjs';
import {neighbors,portrait} from './portraits.mjs';
import {paletteFor,validPalette,slots} from './regions.mjs';

test('male necks widen with the build',()=>{
  for(const build of builds){
    const male=neckWidth(2,'male',build),female=neckWidth(0,'female',build);
    assert(male.base>female.base);
  }
  assert(neckWidth(2,'male','muscular').base>neckWidth(2,'male','average').base);
});

test('incompatible portraits cannot be rendered',()=>{
  for(const [head,body] of [[0,'male'],[1,'male'],[2,'female'],[3,'female']]){
    for(const version of ['proposal','classic','before','unfitted','current','npc','trade','originalsize'])
      assert.throws(()=>render(jobs[0],head,body,version),/Incompatible/);
  }
});

test('palettes validate each channel and accept a single legacy dye',()=>{
  assert.deepEqual(paletteFor('7742af'),{upper:'7742af',pants:'natural',cloak:'natural',belt:'natural'});
  assert(validPalette({upper:'natural',belt:'7742af'}));
  for(const value of [null,[],{belt:'abcd'},{upper:'ccffaa00'},{cloak:{}},{extra:'7742af'}])
    assert(!validPalette(value));
});

const preview=(job,head,body,build,dyes,variant='proposal')=>PNG.sync.read(render(job,head,body,variant,build,dyes));
function bounds({data,width}){
  let start=Infinity,end=0;
  for(let k=3;k<data.length;k+=4)if(data[k]){
    const y=Math.floor(k/(4*width));
    start=Math.min(start,y);end=Math.max(end,y);
  }
  return [start,end+1];
}
// Match FNeighbors::DockLooks. An isolated hair tip can disappear when the
// sprite is sampled on the review grid, even with an identical scale ratio.
function dockCrown({data,width,height}){
  for(let y=0;y<height;y++){
    let opaque=0;
    for(let x=0;x<width;x++)if(data[(y*width+x)*4+3]>=160)opaque++;
    if(opaque>=8)return y;
  }
  assert.fail('empty sprite');
}
test('head sizes follow the resident reference with a silhouette correction for male heads',()=>{
  const ratios=neighbors.map(n=>(n.chin-n.top)/(n.foot-n.top));
  for(const body of ['female','male'])for(const build of builds)for(const head of headsByBody[body]){
    const current=preview(jobs[0],head,body,build);
    const [top,end]=bounds(current);
    const [crown,sole]=bounds(preview(jobs[0],head,body,build,{},'npc'));
    const chin=(body==='female'?284:256)+portrait(head,body,build).drop*2;
    const ratio=(chin-top)/(end-top);
    const factor=[1,1,.92,.97][head];
    const unscaled=portrait(head,body,build,true);
    assert(unscaled.ratio/factor>=Math.min(...ratios)&&unscaled.ratio/factor<=Math.max(...ratios));
    assert(Math.abs(ratio-portrait(head,body,build).ratio)<.004);
    const prior=preview(jobs[0],head,body,build,{},'originalsize');
    assert.equal(portrait(head,body,build).height,unscaled.height*.96);
    assert(Math.abs((chin-dockCrown(current))/(chin-dockCrown(prior))-.96)<.005);
    assert(current.data.subarray((chin+40)*584*4).equals(prior.data.subarray((chin+40)*584*4)));
    assert(Math.abs(crown-top)<=2 && Math.abs(sole-end)<=2);
  }
});

test('the swept ranger head fits the cooper’s silhouette at double detail',()=>{
  const job=jobs.find(j=>j.id==='ranger');
  const [oldTop,sole]=bounds(preview(job,2,'male','average',{},'originalsize'));
  function widthAt178(variant){
    const img=preview(job,2,'male','average',{},variant);
    const [top]=bounds(img);
    let left=img.width,right=0;
    for(let y=top;y<264;y++)for(let x=0;x<img.width;x++)
      if(img.data[4*(y*img.width+x)+3]){left=Math.min(x,left);right=Math.max(x,right)}
    return Math.round((right-left+1)*178/(sole-oldTop));
  }
  assert.equal(widthAt178('originalsize'),44);
  assert.equal(widthAt178('proposal'),42);
});

test('both assembled residents meet the collar and share the player baseline',()=>{
  for(const [head,body] of [[0,'female'],[2,'male']]){
    const img=preview(jobs[0],head,body,'average',{},'trade');
    const [top,end]=bounds(img);
    assert.equal(end,784);
    const chin=Math.round(top+(end-top)*(body==='male'?.232:.235));
    for(let y=chin-16;y<=chin+20;y++)for(let x=286;x<=296;x++)
      assert.equal(img.data[4*(y*img.width+x)+3],255,body+' neck gap');
    const original=preview(jobs[0],head,body,'average',{},'npc');
    assert(!original.data.equals(img.data));
    assert(Math.abs(top-bounds(original)[0])<=2);
  }
});

const dyes={upper:'405cac',pants:'497748',cloak:'a73332',belt:'b5752b'};
for(const job of jobs)test(job.id+' head attachment, body cuts and independent dyes',()=>{
  for(const body of ['female','male']){
    const collar=body==='male'?256:284, fits=[];
    for(const size of builds){
      for(const head of headsByBody[body]){
        const {data,width,height}=preview(job,head,body,size);
        const label=[job.id,body,size,head].join(' ');
        for(let y=collar-54;y<collar+23;y++){
          for(let x=width/2-5;x<=width/2+5;x++)
            assert.equal(data[4*(width*y+x)+3],255,label+' gap at neck');
        }
        for(let y=0;y<height;y++){
          assert.equal(data[4*width*y+3]+data[4*width*(y+1)-1],0,label+' clipped side');
        }
        if(head!==headsByBody[body][0])continue;
        const torso=data.subarray((collar+44)*width*4);
        assert(!fits.some(t=>t.equals(torso)),label+' duplicate clothing');
        fits.push(torso);
        const combined=preview(job,head,body,size,dyes).data;
        const changed=new Uint8Array(width*height);
        for(const slot of slots){
          const part=preview(job,head,body,size,{[slot]:dyes[slot]}).data;
          let count=0;
          for(let i=0;i<changed.length;i++){
            const k=i*4;
            if(part[k+3]!==data[k+3])assert.fail(label+' changed silhouette');
            if(part[k]===data[k]&&part[k+1]===data[k+1]&&part[k+2]===data[k+2])continue;
            if(changed[i])assert.fail(label+' overlapping materials');
            if(part[k]!==combined[k]||part[k+1]!==combined[k+1]||part[k+2]!==combined[k+2])
              assert.fail(label+' palette interactions');
            changed[i]=1;count++;
          }
          assert(part.subarray(0,collar*width*4).equals(data.subarray(0,collar*width*4)),label+' touched portrait');
          if(slot==='cloak'&&job.id==='monk')assert.equal(count,0);
          else assert(count>120,label+' '+slot+' only changed '+count+' pixels');
        }
      }
    }
  }
});
