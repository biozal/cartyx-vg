const $=id=>document.getElementById(id);
const title=s=>s[0].toUpperCase()+s.slice(1);
const materials={
 barbarian:['Wraps','Kilt & shorts','Fur mantle','Belt & ties'],
 ranger:['Longcoat','Trousers','Travel cloak','Waist belt'],
 rogue:['Jerkin','Trousers','Cowl','Belt & pouch'],
 warlock:['Robes','Under-robe','Hood & mantle','Cord'],
 wizard:['Robes','Skirt','Capelet','Belt'],
 monk:['Tunic','Trousers',null,'Sash'],
 sorcerer:['Tunic','Breeches','Coat tails','Sash'],
 druid:['Tunic','Leggings','Drape','Cord'],
 bard:['Quilted vest','Trousers','Cape','Belt & pouch']
};
const steel=['Breastplate','Trousers','Scarf & cape','Belt & pouch'];
const palette={'302f3b':'Ink','a73332':'Madder','b5752b':'Ochre','497748':'Moss','277f82':'Teal','405cac':'Indigo','78498d':'Plum'};
const names=['Corin · bun','Wavy bob','Swept hair','Full beard'];
const statusLabel={pending:'Undecided',approved:'Approved',revise:'Revise'};
const outfit=id=>['cleric','fighter','paladin'].includes(id)?'Steel armor':['monk','barbarian','sorcerer','wizard'].includes(id)?'Travel coat':'Leather';
let state,current,mode='npc',head=2,body='male',build='average',slot='upper',dyes={},close=false,scene='paper',all,queue=Promise.resolve();
const dirty=new Map(),timers=new Map();
const url=(id,variant,h=head,b=body,size=build)=>'/art/'+id+'/'+variant+'/'+h+'/'+b+'.png?v=6&build='+size+
  (['proposal','before','unfitted'].includes(variant)?'&'+new URLSearchParams(dyes):'');
const blank=()=>({status:'pending',notes:'',head,body,build,dyes:{...dyes}});
const dyeLabel=c=>c==='natural'?'Original':palette[c]||'#'+c;
const fitLabel=(b,size)=>title(b)+' · '+title(size);
function dress(){if(mode==='classic'){mode='npc';close=false}drawArt()}
function paint(value){dyes[slot]=value;dress()}
function showDyes(){
  const labels=materials[current]||steel;
  if(!labels[state.slots.indexOf(slot)])slot='upper';
  for(const b of $('slots').children){
    const key=b.dataset.slot, material=labels[state.slots.indexOf(key)], color=dyes[key];
    b.disabled=!material;
    b.title=material?material+' · '+dyeLabel(color):'This outfit has no cloak';
    b.setAttribute('aria-pressed',key===slot);
    b.firstChild.style.background=color==='natural'?'':('#'+color);
  }
  const dye=dyes[slot];
  $('slotName').textContent=labels[state.slots.indexOf(slot)];
  $('dyeName').textContent=dyeLabel(dye);
  $('customDye').classList.toggle('active',dye!=='natural'&&!palette[dye]);
  $('customDye').value=dye==='natural'?'#bf8438':'#'+dye;
  for(const b of document.querySelectorAll('[data-dye]'))b.setAttribute('aria-pressed',b.dataset.dye===dye);
  $('resetDyes').disabled=state.slots.every(s=>dyes[s]==='natural');
}
function selectBody(b){
  head=state.headsByBody[b][head%2];
  body=b;dress();
}
function error(msg){$('error').hidden=!msg;$('error').textContent=msg}
function buildList(){
  all=state.revisions;
  dyes=Object.fromEntries(state.slots.map(s=>[s,'natural']));
  const h=document.createElement('h4');h.textContent='Classes';
  const n=document.createElement('span');n.textContent=all.length;h.append(n);$('classes').append(h);
  for(const id of all){
    const button=document.createElement('button');
    button.id='go-'+id;button.className='classOption';
    button.innerHTML='<span class="thumb"><img alt="" src="'+url(id,'proposal')+'"></span>'+title(id)+'<i class="mark"></i>';
    button.onclick=()=>choose(id);$('classes').append(button);$('mobile').append(new Option(title(id),id));
  }
  $('mobile').onchange=e=>choose(e.target.value);
  for(const key of state.slots){
    const b=document.createElement('button');b.dataset.slot=key;
    b.append(document.createElement('i'),title(key));
    b.onclick=()=>{slot=key;showDyes()};$('slots').append(b);
  }
  $('resetDyes').onclick=()=>{for(const key of state.slots)dyes[key]='natural';dress()};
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
    b.onclick=()=>paint(b.dataset.dye);
  }
  $('customDye').onchange=e=>paint(e.target.value.slice(1));
  for(let i=0;i<4;i++){
    const b=document.createElement('button');b.title=names[i];b.setAttribute('aria-label',names[i]);b.dataset.face=i;
    b.innerHTML='<img alt="" src="'+url('monk','proposal',i,i<2?'female':'male')+'">';
    b.onclick=()=>{if(state.headsByBody[body].includes(i)){head=i;drawArt()}};$('heads').append(b);
  }
}
function updateStatus(){
  const d=state.decisions[current]||blank();
  const reviewed=state.revisions.filter(id=>state.decisions[id]&&state.decisions[id].status!=='pending').length;
  $('count').textContent=reviewed+' of '+state.revisions.length+' fits reviewed';
  $('meter').replaceChildren();
  for(const id of all){
    const status=state.decisions[id]?.status||'pending';
    const button=$('go-'+id);
    button.setAttribute('aria-label',title(id)+' · '+statusLabel[status]);
    button.querySelector('.mark').className='mark '+status;
    const bar=document.createElement('i');bar.className=status;$('meter').append(bar);
  }
  $('approve').setAttribute('aria-pressed',d.status==='approved');
  $('revise').setAttribute('aria-pressed',d.status==='revise');
  $('clear').hidden=d.status==='pending';
  $('status').className=d.status;$('status').textContent=statusLabel[d.status];
  $('saving').textContent=dirty.has(current)?'Saving…':d.updated?'Saved locally':'Local review';
}
function drawArt(){
  const variant=mode;
  const pairs={
    npc:['trade','proposal'],
    original:['npc','proposal'],
    proposal:['before','proposal'],
    boston:['current','proposal'],
    fit:['unfitted','proposal'],
    classic:['classic','current']
  };
  const pair=pairs[variant];
  const titles={classic:'Classic',current:'Boston',before:'Previous face',npc:'Original NPC',trade:'New NPC',unfitted:'Narrow neck',proposal:variant==='fit'?'Fitted neck':variant==='proposal'?'New face':'Player'};
  const caption=fitLabel(body,build);
  const npcIndex=body==='male'?2:0;
  const captions={classic:title(current),current:outfit(current),before:caption,npc:state.neighbors[npcIndex],trade:state.neighbors[npcIndex],unfitted:caption,proposal:caption};
  for(const [i,id] of ['before','after'].entries()){
    const img=$(id),version=pair[i];
    $(i?'rightTitle':'leftTitle').textContent=titles[version];
    $(i?'rightCap':'leftCap').textContent=captions[version];
    img.src=url(current,version);img.alt=['npc','trade'].includes(version)?captions[version]:title(current)+' · '+titles[version]+' · '+names[head];
    img.classList.toggle('classic',version==='classic');
  }
  $('stage').className='stage '+scene+(close?' close':'');
  $('zoomButton').setAttribute('aria-pressed',close);$('zoomButton').querySelector('span').textContent=close?'Full body':'Close-up';
  $('headName').textContent=names[head];showDyes();
  for(const button of $('heads').children){
    button.hidden=button.disabled=!state.headsByBody[body].includes(+button.dataset.face);
  }
  for(const [key,value] of Object.entries({mode:variant,body,build,face:head,scene})){
    for(const button of document.querySelectorAll('[data-'+key+']'))button.setAttribute('aria-pressed',button.dataset[key]===String(value));
  }
  $('context').textContent=variant==='classic'?'Classic and Boston show the older sprites. Choose a build or dye to return to the fitting room.':
    variant==='fit'?'Both sides use the same new outfit. Change the head to check the join at the collar.':
    variant==='boston'?'Compare the current Boston outfit with the fitted version on the right.':
    variant==='npc'||variant==='original'?'Switch between New NPC and Old NPC to compare the same resident beside your character at equal standing height.':
    'Both figures wear the same outfit and dyes. Choose New NPC to compare proportions with Boston residents.';
  $('description').textContent='Review the face, proportions and dyes. The body artwork is approved.';
  $('approve').title='Approve this fit and palette';
  $('revise').title='Request changes to this fit';
  $('approve').disabled=variant==='classic';$('revise').disabled=variant==='classic';
}
function choose(id){
  if(!all.includes(id))return;
  if(current&&current!==id)flush(current);
  const saved=state.decisions[id];
  if(current!==id&&saved){
    body=saved.body;head=state.headsByBody[body][saved.head%2];build=saved.build||'average';
    for(const key of state.slots)dyes[key]=saved.dyes?.[key]||(key==='upper'&&saved.dye)||'natural';
  }
  current=id;
  $('mobile').value=id;
  for(const key of all)$('go-'+key).setAttribute('aria-current',String(key===id));
  $('className').textContent=title(id);
  $('step').textContent='Body art approved';
  $('notes').value=state.decisions[id]?.notes||'';
  $('prev').disabled=all.indexOf(id)===0;
  $('nextClass').disabled=all.indexOf(id)===all.length-1;
  history.replaceState(null,'','#'+id);
  updateStatus();drawArt();
}
function edit(status){
  const d=state.decisions[current]||blank();
  const entry={id:current,notes:$('notes').value,status:status||d.status,body,head,build,dyes:{...dyes}};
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
      const h=state.headsByBody[b][head%2];
      const card=document.createElement('button');
      card.innerHTML='<img alt="" src="'+url(current,'proposal',h,b,size)+'"><strong>'+title(size)+'</strong><small>'+title(b)+'</small>';
      card.onclick=()=>{body=b;build=size;head=h;close=false;dress();$('gallery').close()};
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
      const subtitle=statusLabel[row?.status||'pending'];
      card.innerHTML='<img alt="" src="'+url(id,'proposal')+'"><strong>'+title(id)+'</strong><small>'+subtitle+'</small>';
      card.onclick=()=>{close=false;choose(id);$('gallery').close()};
      collection.append(card);
    }
    $('gallery').showModal();
  };
  $('dismiss').onclick=()=>$('gallery').close();
  $('downloadButton').onclick=()=>{
    const rows=all.map(id=>{
      const d=state.decisions[id]||blank();
      const details=[names[d.head],fitLabel(d.body,d.build||'average')];
      for(const key of state.slots){
        if(id==='monk'&&key==='cloak')continue;
        details.push(title(key)+' '+dyeLabel(d.dyes?.[key]||(key==='upper'&&d.dye)||'natural'));
      }
      return '## '+title(id)+' — '+statusLabel[d.status]+'\n\nBody art approved'+(d.notes||d.status!=='pending'?' · '+details.join(' · '):'')+'\n\n'+(d.notes||'');
    });
    const a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['# Cartyx — Class art review\n\n'+rows.join('\n\n')],{type:'text/markdown'}));
    a.download='Cartyx-class-review.md';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),2000);
  };
  const first=all.includes(location.hash.slice(1))?location.hash.slice(1):all[0];
  const view=new URLSearchParams(location.search).get('view');
  if(view==='faces')mode='proposal';
  choose(first);
  if(view==='builds'){
    history.replaceState(null,'',location.pathname+'#'+current);
    $('buildGallery').click();
  }
}
document.addEventListener('error',e=>{if(e.target.tagName==='IMG')error('A preview could not load. Reload the page to retry.')},true);
start().catch(err=>{console.error(err);error('Could not load the review. Check the local server and reload.')});
