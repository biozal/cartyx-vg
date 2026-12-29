const $=id=>document.getElementById(id);
const title=s=>s[0].toUpperCase()+s.slice(1);
const designs={
 barbarian:['Battle wraps','A single shoulder pelt, cloth bindings and a bronze belt leave the arms free. Dye the wraps and kilt together.','Wool wrap coat'],
 ranger:['Travel cloak','The sword and scabbard are gone. Try a new cloak color over the weathered coat.','Sword belt'],
 rogue:['Soft leather','A lace-up leather jerkin creases at the waist and elbows. The belt carries a pouch and leaves room for any weapon.','Plated jerkin'],
 warlock:['Cinder robes','A horned charm hangs over frayed robes. The burnt hem still glows from the pact.','Violet robes']
};
const references={monk:'Training wraps',wizard:'Bound spellbook',druid:'Forest tunic',sorcerer:'Ember silk'};
const palette={'302f3b':'Ink','a73332':'Madder','b5752b':'Ochre','497748':'Moss','277f82':'Teal','405cac':'Indigo','78498d':'Plum'};
const names=['Corin · bun','Wavy bob','Swept hair','Full beard'];
const statusLabel={pending:'Undecided',approved:'Approved',revise:'Revise'};
const outfit=id=>['cleric','fighter','paladin'].includes(id)?'Steel armor':['monk','barbarian','sorcerer','wizard'].includes(id)?'Travel coat':'Leather';
let state,current,mode='proposal',head=2,body='male',build='average',dye='natural',close=false,scene='paper',all,queue=Promise.resolve();
const dirty=new Map(),timers=new Map();
const url=(id,variant,h=head,b=body,size=build,color=dye)=>'/art/'+id+'/'+variant+'/'+h+'/'+b+'.png?v=3'+
  (['proposal','unfitted'].includes(variant)?'&build='+size+'&dye='+color:'');
const blank=()=>({status:'pending',notes:'',head,body,build,dye});
const dyeLabel=c=>c==='natural'?'Original':palette[c]||'#'+c;
const fitLabel=(b,size)=>title(b)+' · '+title(size);
function dress(){if(mode==='classic'){mode='proposal';close=false}drawArt()}
function selectBody(b){
  if(b!==body)head=head%2+(b==='male'?2:0);
  body=b;dress();
}
function error(msg){$('error').hidden=!msg;$('error').textContent=msg}
function buildList(){
  all=[...state.revisions,...state.reference];
  for(const [label,items] of [['For review',state.revisions],['Retained designs',state.reference]]){
    const h=document.createElement('h4');h.textContent=label;
    const n=document.createElement('span');n.textContent=items.length;h.append(n);$('classes').append(h);
    const group=document.createElement('optgroup');group.label=label;$('mobile').append(group);
    for(const id of items){
      const button=document.createElement('button');
      button.id='go-'+id;button.className='classOption';
      button.innerHTML='<span class="thumb"><img alt="" src="'+url(id,'proposal')+'"></span>'+title(id)+'<i class="mark"></i>';
      button.onclick=()=>choose(id);$('classes').append(button);group.append(new Option(title(id),id));
    }
  }
  $('mobile').onchange=e=>choose(e.target.value);
  for(const size of state.builds){
    const b=document.createElement('button');b.dataset.build=size;b.textContent=title(size);
    b.onclick=()=>{build=size;dress()};$('builds').append(b);
  }
  for(const [color,name] of Object.entries(palette)){
    const b=document.createElement('button');b.title=name;b.setAttribute('aria-label',name);
    b.dataset.dye=color;b.style.backgroundColor='#'+color;
    $('customDye').before(b);
  }
  for(const b of document.querySelectorAll('[data-dye]')){
    b.onclick=()=>{dye=b.dataset.dye;dress()};
  }
  $('customDye').onchange=e=>{dye=e.target.value.slice(1);dress()};
  for(let i=0;i<4;i++){
    const b=document.createElement('button');b.title=names[i];b.setAttribute('aria-label',names[i]);b.dataset.face=i;
    b.innerHTML='<img alt="" src="'+url('monk','proposal',i,i<2?'female':'male')+'">';
    b.onclick=()=>{head=i;drawArt()};$('heads').append(b);
  }
}
function updateStatus(){
  const d=state.decisions[current]||blank();
  const reviewed=state.revisions.filter(id=>state.decisions[id]&&state.decisions[id].status!=='pending').length;
  $('count').textContent=reviewed+' of '+state.revisions.length+' reviewed';
  $('meter').replaceChildren();
  for(const id of all){
    const status=designs[id]?state.decisions[id]?.status||'pending':'reference';
    const button=$('go-'+id);
    button.setAttribute('aria-label',title(id)+' · '+(statusLabel[status]||'Keep as is'));
    button.querySelector('.mark').className='mark '+status;
    if(designs[id]){const bar=document.createElement('i');bar.className=status;$('meter').append(bar)}
  }
  $('approve').setAttribute('aria-pressed',d.status==='approved');
  $('revise').setAttribute('aria-pressed',d.status==='revise');
  $('clear').hidden=d.status==='pending';
  $('status').className=d.status;$('status').textContent=designs[current]?statusLabel[d.status]:'Reference';
  $('saving').textContent=dirty.has(current)?'Saving…':d.updated?'Saved locally':'Local review';
}
function drawArt(){
  const keep=!designs[current];
  const [,description,prior]=designs[current]||[];
  const variant=mode;
  const pairs={
    proposal:['previous','proposal'],
    boston:['current','proposal'],
    fit:['unfitted','proposal'],
    classic:['classic','current']
  };
  const pair=pairs[variant];
  const titles={classic:'Classic',current:'Boston',previous:keep?'Original':'Previous',unfitted:'Previous fit',proposal:variant==='fit'?'New fit':keep?'Tailored':'Proposed'};
  const caption=fitLabel(body,build);
  const captions={classic:title(current),current:outfit(current),previous:prior||references[current]||outfit(current),unfitted:caption,proposal:caption};
  for(const [i,id] of ['before','after'].entries()){
    const img=$(id),version=pair[i];
    $(i?'rightTitle':'leftTitle').textContent=titles[version];
    $(i?'rightCap':'leftCap').textContent=captions[version];
    img.src=url(current,version);img.alt=title(current)+' · '+titles[version]+' · '+names[head];
    img.classList.toggle('classic',version==='classic');
  }
  $('stage').className='stage '+scene+(close?' close':'');
  $('zoomButton').setAttribute('aria-pressed',close);$('zoomButton').querySelector('span').textContent=close?'Full body':'Close-up';
  $('headName').textContent=names[head];$('dyeName').textContent=dyeLabel(dye);
  $('customDye').classList.toggle('active',dye!=='natural'&&!palette[dye]);
  for(const [key,value] of Object.entries({mode:variant,body,build,dye,face:head,scene})){
    for(const button of document.querySelectorAll('[data-'+key+']'))button.setAttribute('aria-pressed',button.dataset[key]===String(value));
  }
  $('context').textContent=variant==='classic'?'Classic and Boston show the older sprites. Choose a build or dye to return to the fitting room.':
    variant==='fit'?'Both sides use the same new outfit. Change the head to check the join at the collar.':
    variant==='boston'?'Compare the current Boston outfit with the fitted version on the right.':
    'The left shows the last design. Build and dye change the right side. Open All builds to compare the eight fits.';
  $('description').textContent=keep?'The original design is preserved. Check how the new cut fits each body with All builds.':description;
  $('decisions').hidden=keep;
  $('approve').title='Approve the proposed '+title(current)+' outfit and neck fit';
  $('revise').title='Request changes to the proposed '+title(current)+' design';
  if(!keep){
    const review=variant==='proposal'||variant==='boston';
    $('description').textContent+=review?'':' Switch to Outfit to review the proposal.';
    $('approve').disabled=!review;$('revise').disabled=variant==='classic';
  }
}
function choose(id){
  if(!all.includes(id))return;
  if(current&&current!==id)flush(current);
  current=id;
  $('mobile').value=id;
  for(const key of all)$('go-'+key).setAttribute('aria-current',String(key===id));
  const i=state.revisions.indexOf(id);
  $('className').textContent=title(id);
  $('step').textContent=i<0?'Retained design':'Design  '+String(i+1).padStart(2,'0')+'  /  '+String(state.revisions.length).padStart(2,'0');
  $('notes').value=state.decisions[id]?.notes||'';
  $('prev').disabled=all.indexOf(id)===0;
  $('nextClass').disabled=all.indexOf(id)===all.length-1;
  history.replaceState(null,'','#'+id);
  updateStatus();drawArt();
}
function edit(status){
  if(!designs[current])return;
  const d=state.decisions[current]||blank();
  const entry={id:current,notes:$('notes').value,status:status||d.status,body,head,build,dye};
  state.decisions[current]=entry;dirty.set(current,entry);updateStatus();
  clearTimeout(timers.get(current));
  const id=current;
  if(status)flush(id);else timers.set(id,setTimeout(()=>flush(id),350));
}
function flush(id){
  clearTimeout(timers.get(id));
  const entry=dirty.get(id);if(!entry||entry.queued)return;
  entry.queued=true;
  queue=queue.then(async()=>{
    try{
      const res=await fetch('/api/review',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(entry),keepalive:true});
      if(!res.ok)throw Error('Cannot save');
      const saved=await res.json();
      if(dirty.get(id)===entry){dirty.delete(id);state.decisions[id]=saved}
      if(!dirty.size)error('');
      updateStatus();
    }catch{
      entry.queued=false;error('Could not save '+title(id)+'. Export the review to keep your notes.');
      $('saving').textContent='Not saved';
    }
  });
}
function next(dir){choose(all[all.indexOf(current)+dir])}
async function start(){
  const res=await fetch('/api/review');state=await res.json();buildList();
  $('zoomButton').onclick=()=>{close=!close;drawArt()};
  for(const b of document.querySelectorAll('[data-mode]'))b.onclick=()=>{mode=b.dataset.mode;close=mode==='fit';drawArt()};
  for(const b of document.querySelectorAll('[data-body]'))b.onclick=()=>selectBody(b.dataset.body);
  for(const b of document.querySelectorAll('[data-scene]'))b.onclick=()=>{scene=b.dataset.scene;drawArt()};
  $('notes').oninput=()=>edit();$('notes').onblur=()=>flush(current);
  $('approve').onclick=()=>edit('approved');
  $('revise').onclick=()=>{edit('revise');$('notes').focus()};
  $('clear').onclick=()=>edit('pending');
  $('prev').onclick=()=>next(-1);$('nextClass').onclick=()=>next(1);
  document.addEventListener('keydown',e=>{
    if($('gallery').open||['TEXTAREA','SELECT','INPUT'].includes(e.target.tagName)||e.altKey||e.ctrlKey||e.metaKey)return;
    if(e.key==='ArrowRight'||e.key==='ArrowLeft'){e.preventDefault();next(e.key==='ArrowRight'?1:-1)}
  });
  window.addEventListener('pagehide',()=>{for(const id of dirty.keys())flush(id)});
  $('buildGallery').onclick=()=>{
    const collection=$('collection');collection.replaceChildren();
    $('galleryTitle').textContent=title(current)+' · All builds';
    collection.className='buildGallery';
    for(const b of ['female','male'])for(const size of state.builds){
      const h=(b==='female'?0:2)+head%2;
      const card=document.createElement('button');
      card.innerHTML='<img alt="" src="'+url(current,'proposal',h,b,size)+'"><strong>'+title(size)+'</strong><small>'+title(b)+'</small>';
      card.onclick=()=>{body=b;build=size;head=h;mode='proposal';close=false;drawArt();$('gallery').close()};
      collection.append(card);
    }
    $('gallery').showModal();
  };
  $('galleryButton').onclick=()=>{
    const collection=$('collection');collection.replaceChildren();
    $('galleryTitle').textContent='All designs · '+fitLabel(body,build);
    collection.className='';
    for(const id of all){
      const card=document.createElement('button');
      const row=state.decisions[id];
      const subtitle=designs[id]?statusLabel[row?.status||'pending']:'Keep as is';
      card.innerHTML='<img alt="" src="'+url(id,'proposal')+'"><strong>'+title(id)+'</strong><small>'+subtitle+'</small>';
      card.onclick=()=>{mode='proposal';close=false;choose(id);$('gallery').close()};
      collection.append(card);
    }
    $('gallery').showModal();
  };
  $('dismiss').onclick=()=>$('gallery').close();
  $('downloadButton').onclick=()=>{
    const rows=all.map(id=>{
      if(!designs[id])return '## '+title(id)+' — Keep current artwork';
      const d=state.decisions[id]||blank();
      const details=[names[d.head],fitLabel(d.body,d.build||'average'),dyeLabel(d.dye||'natural')];
      return '## '+title(id)+' — '+statusLabel[d.status]+'\n\n'+designs[id][0]+(d.notes||d.status!=='pending'?' · '+details.join(' · '):'')+'\n\n'+(d.notes||'');
    });
    const a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['# Cartyx — Class art review\n\n'+rows.join('\n\n')],{type:'text/markdown'}));
    a.download='Cartyx-class-review.md';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
  };
  const first=all.includes(location.hash.slice(1))?location.hash.slice(1):all[0];
  const saved=state.decisions[first];
  if(saved){
    body=saved.body;head=saved.head;build=saved.build||'average';dye=saved.dye||'natural';
    if(dye!=='natural'&&!palette[dye])$('customDye').value='#'+dye;
  }
  choose(first);
  if(new URLSearchParams(location.search).get('view')==='builds'){
    history.replaceState(null,'',location.pathname+'#'+current);
    $('buildGallery').click();
  }
}
document.addEventListener('error',e=>{if(e.target.tagName==='IMG')error('A preview could not load. Reload the page to retry.')},true);
start().catch(err=>{console.error(err);error('Could not load the review. Check the local server and reload.')});
