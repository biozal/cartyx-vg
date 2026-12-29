import assert from 'node:assert/strict';
import {test} from 'node:test';
import {PNG} from 'pngjs';
import {jobs,render} from './render.mjs';
import {builds,neckWidth,validDye,pigment} from './tailoring.mjs';

test('male necks widen with the build and fit a smaller collar',()=>{
  for(const build of builds){
    const male=neckWidth(2,'male',build),female=neckWidth(0,'female',build);
    const mixed=neckWidth(3,'female',build);
    assert(male.base>female.base);
    assert(mixed.base<mixed.upper && mixed.base>female.base);
  }
  assert(neckWidth(2,'male','muscular').base>neckWidth(2,'male','average').base);
});

test('Barbarian dye changes red cloth and preserves skin tones',()=>{
  const apply=pigment('barbarian','405cac',()=>assert.fail());
  for(const skin of [[223,153,107],[188,123,89],[142,87,62],[245,180,131]]){
    assert.deepEqual(apply(...skin),skin);
  }
  const [r,,b]=apply(180,68,59);
  assert(b>r);
  assert(validDye('natural')&&validDye('7742af'));
  assert(!validDye('abcd')&&!validDye('ccffaa00')&&!validDye({}));
});

const preview=(job,head,body,build,dye)=>PNG.sync.read(render(job,head,body,'proposal',build,dye));
for(const job of jobs)test(job.id+' fits, head registration and dye',()=>{
  for(const body of ['female','male']){
    const collar=body==='male'?256:284;
    const faces=[];
    const fits=[];
    for(const size of builds){
      for(const head of [0,1,2,3]){
        const {data,width,height}=preview(job,head,body,size);
        const label=[job.id,body,size,head].join(' ');
        // Keep the upper face identical between drawings. The neck and its
        // connection to the head may vary underneath the chin.
        const portrait=data.subarray(0,(collar-55)*width*4);
        if(faces[head])assert(portrait.equals(faces[head]),label+' changed face');
        else faces[head]=portrait;
        for(let y=collar-54;y<collar+23;y++){
          for(let x=width/2-5;x<=width/2+5;x++)
            assert.equal(data[4*(width*y+x)+3],255,label+' gap at neck');
        }
        for(let y=0;y<height;y++){
          assert.equal(data[4*width*y+3]+data[4*width*(y+1)-1],0,label+' clipped side');
        }
        if(head!==2)continue;
        const torso=data.subarray((collar+44)*width*4);
        assert(!fits.some(t=>t.equals(torso)),label+' duplicate clothing');
        fits.push(torso);
        const dyed=preview(job,head,body,size,'405cac').data;
        let changed=0;
        for(let k=0;k<data.length;k+=4){
          if(data[k+3]!==dyed[k+3])assert.fail(label+' dye changed silhouette');
          if(data[k+3] && data[k]>208 && data[k+1]<36 && data[k+2]>189)
            assert.fail(label+' leaked registration mark');
          if(Math.abs(data[k]-dyed[k])+Math.abs(data[k+2]-dyed[k+2])>20)changed++;
        }
        assert(changed>500,label+' dye did not visibly change outfit');
        assert(dyed.subarray(0,portrait.length).equals(portrait),label+' dye touched face');
      }
    }
  }
});
