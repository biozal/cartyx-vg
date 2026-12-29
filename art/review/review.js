const $=id=>document.getElementById(id);
const title=s=>s[0].toUpperCase()+s.slice(1);
const designs={
 monk:['Training wraps','A cross-wrapped tunic, linen hand bindings, prayer beads and soft shoes leave Corin free to move.'],
 barbarian:['Wool wrap coat','A cloth sash ties the red wool coat over loose linen trousers. The sheepskin mantle keeps the shoulders broad without armor.','Fur and harness'],
 druid:['Forest tunic','Two shades of green follow the diagonal cut of the tunic. A single stone fastens it at the shoulder.','Leaf mantle'],
 ranger:['Roadworn leather','A weathered longcoat, plain sword belt and muted travel cloak replace the buckskin and compass.','Frontier scout'],
 rogue:['Black leather','Overlapping black leather panels catch a little light along the edges. Twin blades sit low on the belt.','Half cape'],
 sorcerer:['Ember silk','Flame embroidery and a glowing clasp echo the source of the sorcerer’s magic.'],
 warlock:['Pact robes','Violet sigils run down the front of a floor-length robe and around the wide sleeves. A faceted crystal hangs at the throat.','Raven mantle'],
 wizard:['Bound spellbook','A gilt spellbook takes the place of the scrolls. The blue starry robe and brass astrolabe stay.','Scrolls']
};
const names=['Corin · bun','Wavy bob','Swept hair','Full beard'];
const statusLabel={pending:'Undecided',approved:'Approved',revise:'Revise'};
const outfit=id=>['cleric','fighter','paladin'].includes(id)?'Steel armor':['monk','barbarian','sorcerer','wizard'].includes(id)?'Travel coat':'Leather';
let state,current,mode='proposal',head=2,body='female',close=false,scene='paper',all,queue=Promise.resolve();
const dirty=new Map(),timers=new Map();
const url=(id,variant,h=head,b=body)=>'/art/'+id+'/'+variant+'/'+h+'/'+b+'.png?v=2';
const blank=()=>({status:'pending',notes:'',head,body});
function error(msg){$('error').hidden=!msg;$('error').textContent=msg}
function buildList(){
  all=[...state.revisions,...state.reference];
  for(const [label,items] of [['For review',state.revisions],['Keep as is',state.reference]]){
    const h=document.createElement('h4');h.textContent=label;
    const n=document.createElement('span');n.textContent=items.length;h.append(n);$('classes').append(h);
    const group=document.createElement('optgroup');group.label=label;$('mobile').append(group);
    for(const id of items){
      const button=document.createElement('button');
      button.id='go-'+id;button.className='classOption';
      button.innerHTML='<span class="thumb"><img alt="" src="'+url(id,designs[id]?'proposal':'current',0,'female')+'"></span>'+title(id)+'<i class="mark"></i>';
      button.onclick=()=>choose(id);$('classes').append(button);group.append(new Option(title(id),id));
    }
  }
  $('mobile').onchange=e=>choose(e.target.value);
  for(let i=0;i<4;i++){
    const b=document.createElement('button');b.title=names[i];b.setAttribute('aria-label',names[i]);b.dataset.face=i;
    b.innerHTML='<img alt="" src="'+url('monk','proposal',i,'female')+'">';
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
  $('status').className=d.status;$('status').textContent=designs[current]?statusLabel[d.status]:'Keep as is';
  $('saving').textContent=dirty.has(current)?'Saving…':d.updated?'Saved locally':'Local review';
}
function drawArt(){
  const keep=!designs[current];
  const [label,description,prior]=designs[current]||[];
  const variant=keep&&mode!=='classic'?'fit':mode==='boston'&&!prior?'proposal':mode;
  const pairs={
    proposal:[prior?'previous':'current','proposal'],
    boston:['current','proposal'],
    fit:keep?['current','fit']:['unfitted','proposal'],
    classic:['classic','current']
  };
  const pair=pairs[variant];
  const titles={classic:'Classic',current:'Boston',previous:'Previous',unfitted:'Previous fit',fit:'New fit',proposal:variant==='fit'?'New fit':'Proposed'};
  const captions={classic:title(current),current:outfit(current),previous:prior,unfitted:label,fit:outfit(current),proposal:label};
  for(const [i,id] of ['before','after'].entries()){
    const img=$(id),version=pair[i];
    $(i?'rightTitle':'leftTitle').textContent=titles[version];
    $(i?'rightCap':'leftCap').textContent=captions[version];
    img.src=url(current,version);img.alt=title(current)+' · '+titles[version]+' · '+names[head];
    img.classList.toggle('classic',version==='classic');
  }
  $('stage').className='stage '+scene+(close?' close':'');
  document.documentElement.style.setProperty('--shape',body==='male'?1.09:94/90);
  $('zoomButton').setAttribute('aria-pressed',close);$('zoomButton').querySelector('span').textContent=close?'Full body':'Close-up';
  $('headName').textContent=names[head];$('scale').textContent=body==='male'?'Male · 110%':'Female · 94%';
  for(const [key,value] of Object.entries({mode:variant,body,face:head,scene})){
    for(const button of document.querySelectorAll('[data-'+key+']'))button.setAttribute('aria-pressed',button.dataset[key]===String(value));
  }
  document.querySelector('[data-mode="proposal"]').hidden=keep;
  document.querySelector('[data-mode="boston"]').hidden=!prior;
  $('context').textContent=variant==='classic'?'Classic uses separate body art. Boston shares a garment across both builds. These are standing previews without world lighting.':
    variant==='fit'?'Same clothes on both sides. Switch heads to check the jaw and collar on the same frame.':
    variant==='proposal'&&prior?'Compare the last draft with the new one. Use Neck fit to isolate the change at the collar.':
    'The current Boston outfit is on the left. The proposed outfit and neck fit are on the right.';
  $('description').textContent=keep?'This outfit stays as it is. Use Neck fit to check the new join on the existing clothes.':description;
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
  $('step').textContent=i<0?'Reference  /  Keep as is':'Design  '+String(i+1).padStart(2,'0')+'  /  08';
  $('notes').value=state.decisions[id]?.notes||'';
  $('prev').disabled=all.indexOf(id)===0;
  $('nextClass').disabled=all.indexOf(id)===all.length-1;
  if(i<0&&mode!=='fit'&&mode!=='classic'){mode='proposal';close=false}
  history.replaceState(null,'','#'+id);
  updateStatus();drawArt();
}
function edit(status){
  if(!designs[current])return;
  const d=state.decisions[current]||blank();
  const entry={id:current,notes:$('notes').value,status:status||d.status,body,head};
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
  for(const b of document.querySelectorAll('[data-body]'))b.onclick=()=>{body=b.dataset.body;drawArt()};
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
  $('galleryButton').onclick=()=>{
    const collection=$('collection');collection.replaceChildren();
    for(const id of all){
      const card=document.createElement('button');
      const row=state.decisions[id];
      const subtitle=designs[id]?statusLabel[row?.status||'pending']:'Keep as is';
      card.innerHTML='<img alt="" src="'+url(id,designs[id]?'proposal':'fit')+'"><strong>'+title(id)+'</strong><small>'+subtitle+'</small>';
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
      return '## '+title(id)+' — '+statusLabel[d.status]+'\n\n'+designs[id][0]+(d.notes||d.status!=='pending'?' · '+names[d.head]+' · '+(d.body==='male'?'Broad frame':'Corin’s frame'):'')+'\n\n'+(d.notes||'');
    });
    const a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['# Cartyx — Class art review\n\n'+rows.join('\n\n')],{type:'text/markdown'}));
    a.download='Cartyx-class-review.md';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
  };
  choose(all.includes(location.hash.slice(1))?location.hash.slice(1):all[0]);
}
document.addEventListener('error',e=>{if(e.target.tagName==='IMG')error('A preview could not load. Reload the page to retry.')},true);
start().catch(err=>{console.error(err);error('Could not load the review. Check the local server and reload.')});
