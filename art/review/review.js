const $=id=>document.getElementById(id);
const title=s=>s[0].toUpperCase()+s.slice(1);
const designs={
 monk:['Training wraps','A cross-wrapped tunic, linen hand bindings, prayer beads and soft shoes leave Corin free to move.'],
 barbarian:['Fur mantle','A sheepskin mantle sits over a woven jerkin. Hide straps and tooth trophies break up the silhouette.'],
 druid:['Leaf mantle','Layered leaves, berries and a bundle of herbs give the druid a woodland silhouette.'],
 ranger:['Frontier scout','A hooded cloak, fringed buckskin and a bow distinguish the ranger from the other leather wearers.'],
 rogue:['Half cape','A short cape leaves the knife belt clear. Narrow boots and a fitted doublet reduce bulk.'],
 sorcerer:['Ember silk','Flame embroidery and a glowing clasp echo the source of the sorcerer’s magic.'],
 warlock:['Raven mantle','Dark feathers frame a gold eye pendant. A chained book hangs at the warlock’s side.'],
 wizard:['Star robe','A long embroidered robe, scrolls and a brass astrolabe mark a traveling scholar.']
};
const names=['Corin · bun','Wavy bob','Swept hair','Full beard'];
const statusLabel={pending:'Undecided',approved:'Approved',revise:'Revise'};
const outfit=id=>['cleric','fighter','paladin'].includes(id)?'Steel armor':['monk','barbarian','sorcerer','wizard'].includes(id)?'Travel coat':'Leather';
let state,current='monk',mode='proposal',head=0,body='female',close=false,scene='paper',all,queue=Promise.resolve();
const dirty=new Map(),timers=new Map();
const url=(id,variant,h=head,b=body)=>'/art/'+id+'/'+variant+'/'+h+'/'+b+'.png';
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
  const variant=keep?'classic':mode;
  const pair=variant==='classic'?['classic','current']:['current',variant];
  $('leftTitle').textContent=pair[0]==='classic'?'Classic':'Current';
  $('rightTitle').textContent=variant==='classic'?'Boston':variant==='fit'?'Shorter neck':'Proposed';
  $('leftCap').textContent=variant==='classic'?title(current):outfit(current);
  $('rightCap').textContent=variant==='proposal'?designs[current][0]:outfit(current);
  for(const [i,id] of ['before','after'].entries()){
    const img=$(id);
    img.src=url(current,pair[i]);img.alt=title(current)+' · '+$(i?'rightTitle':'leftTitle').textContent+' · '+names[head];
    img.classList.toggle('classic',pair[i]==='classic');
  }
  $('stage').className='stage '+scene+(close?' close':'');
  $('stage').style.setProperty('--shape',body==='male'?1.09:94/90);
  $('zoomButton').setAttribute('aria-pressed',close);$('zoomButton').querySelector('span').textContent=close?'Full body':'Close-up';
  $('headName').textContent=names[head];$('scale').textContent=body==='male'?'110% build':'94% build';
  for(const [key,value] of Object.entries({mode:variant,body,face:head,scene})){
    for(const button of document.querySelectorAll('[data-'+key+']'))button.setAttribute('aria-pressed',button.dataset[key]===String(value));
  }
  $('modes').hidden=keep;
  $('context').textContent=variant==='classic'?'Classic uses separate body art. Boston shares a garment across both builds. These are standing previews without world lighting.':
    variant==='fit'?'Same clothes on both sides. Compare the jaw and collar with different heads on the same frame.':
    'Standing poses with Corin’s colors. Switch to Neck fit to compare the same outfit, or Classic to see the original sprites.';
  $('description').textContent=keep?'You marked this class to keep. Its existing Boston and Classic designs are shown for reference.':
    designs[current][1];
  $('decisions').hidden=keep;
  $('approve').title='Approve the proposed '+title(current)+' outfit and neck fit';
  $('revise').title='Request changes to the proposed '+title(current)+' design';
  if(!keep){
    $('description').textContent+=variant==='proposal'?'':' Switch to Outfit to review the proposal.';
    $('approve').disabled=variant!=='proposal';$('revise').disabled=variant==='classic';
  }
}
function choose(id){
  if(!all.includes(id))return;
  if(current!==id)flush(current);
  current=id;
  $('mobile').value=id;
  for(const key of all)$('go-'+key).setAttribute('aria-current',String(key===id));
  const i=state.revisions.indexOf(id);
  $('className').textContent=title(id);
  $('step').textContent=i<0?'Reference  /  Keep as is':'Design  '+String(i+1).padStart(2,'0')+'  /  08';
  $('notes').value=state.decisions[id]?.notes||'';
  $('prev').disabled=all.indexOf(id)===0;
  $('nextClass').disabled=all.indexOf(id)===all.length-1;
  if(i<0)mode='proposal';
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
      card.innerHTML='<img alt="" src="'+url(id,designs[id]?'proposal':'current')+'"><strong>'+title(id)+'</strong><small>'+subtitle+'</small>';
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
  choose(all.includes(location.hash.slice(1))?location.hash.slice(1):'monk');
}
document.addEventListener('error',e=>{if(e.target.tagName==='IMG')error('A preview could not load. Reload the page to retry.')},true);
start().catch(err=>{console.error(err);error('Could not load the review. Check the local server and reload.')});
