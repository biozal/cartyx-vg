// Rebuild the review poses without changing the gameplay sprite sheets.
import {mkdirSync,writeFileSync} from 'node:fs';
import {jobs,render,renderResident} from './render.mjs';
import {workDyes} from './residents.mjs';
import {builds} from './tailoring.mjs';

const output=new URL('../../Harbour/Saved/DockFit/',import.meta.url);
mkdirSync(output,{recursive:true});
for(const [body,head,id] of [['female',0,'druid'],['male',2,'ranger']]){
  const job=jobs.find(j=>j.id===id);
  writeFileSync(new URL('npc-'+body+'-0.png',output),render(job,head,body,'npc'));
  for(const [row,[upper,apron]] of workDyes[body].entries()){
    for(let face=0;face<4;face++){
      const file='trade-'+body+'-'+(4*row+face)+'.png';
      writeFileSync(new URL(file,output),renderResident(body,{face,upper,apron}));
      writeFileSync(new URL('previous-'+file,output),renderResident(body,{face,upper,apron,previousSize:true}));
    }
  }
  for(const [index,build] of builds.entries()){
    const pose=render(job,head,body,'proposal',build);
    writeFileSync(new URL(body+'-'+index+'.png',output),pose);
    writeFileSync(new URL('previous-'+body+'-'+index+'.png',output),
      render(job,head,body,'originalsize',build));
  }
}
