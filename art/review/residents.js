const $=id=>document.getElementById(id);
const labels={female:['Dark curls','Linen cap','Silver bun','Copper braid'],
  male:['Short beard','Tied hair','White beard','Mustache']};
const dyes=[['natural','Natural'],['933d37','Madder'],['af7035','Ochre'],['4c7758','Moss'],
  ['255f66','Teal'],['384b74','Indigo'],['744463','Plum']];
const key='cartyx.residents.v1';
const valid=c=>typeof c==='string'&&/^(natural|[0-9a-f]{6})$/.test(c);
let group=location.hash==='#coopers'?'male':'female',presets,colors;
function save(){
  try{localStorage.setItem(key,JSON.stringify(colors))}catch{}
}
function card(face){
  const tile=$('sample').content.firstElementChild.cloneNode(true);
  const img=tile.querySelector('img'),panel=tile.querySelector('.tailoring');
  const outfit=colors[group][face];
  const name=labels[group][face];
  tile.querySelector('strong').textContent=name;
  img.alt=(group==='female'?'Print seller':'Cooper')+' · '+name;
  img.onerror=()=>{$('warning').hidden=false};
  function update(){
    img.src='/resident/'+group+'/'+face+'.png?v=2&'+new URLSearchParams({upper:outfit[0],apron:outfit[1]});
    for(const [part,row] of [...panel.querySelectorAll('.picker')].entries()){
      let matched=false;
      for(const btn of row.querySelectorAll('button')){
        const active=btn.dataset.color===outfit[part];
        btn.setAttribute('aria-pressed',active);
        matched||=active;
      }
      const custom=row.querySelector('input');
      custom.classList.toggle('active',!matched);
      custom.value=outfit[part]==='natural'?'#bf8438':'#'+outfit[part];
    }
  }
  for(const [part,label] of [group==='female'?'Dress':'Shirt','Apron'].entries()){
    const row=document.createElement('div');
    row.className='picker';row.setAttribute('role','group');row.setAttribute('aria-label',name+' · '+label);
    const span=document.createElement('span');span.textContent=label;row.append(span);
    function select(color){outfit[part]=color;save();update()}
    for(const [color,title] of dyes){
      const btn=document.createElement('button');
      btn.dataset.color=color;btn.title=title;btn.setAttribute('aria-label',title);
      if(color==='natural')btn.textContent='↺';
      else btn.style.setProperty('--pigment','#'+color);
      btn.onclick=()=>select(color);
      row.append(btn);
    }
    const custom=document.createElement('input');
    custom.type='color';custom.title='Custom color';custom.setAttribute('aria-label',label+' custom color');
    custom.onchange=()=>select(custom.value.slice(1));
    row.append(custom);panel.append(row);
  }
  tile.querySelector('.restore').onclick=()=>{outfit.fill('natural');save();update()};
  update();
  return tile;
}
function show(){
  document.querySelector('h2').textContent=group==='female'?'Print sellers':'Coopers';
  document.querySelector('.eyebrow').textContent=group==='female'?'Long Wharf   /   01':'Long Wharf   /   02';
  for(const btn of document.querySelectorAll('[data-role]'))btn.setAttribute('aria-pressed',btn.dataset.role===group);
  $('lineup').replaceChildren(...labels[group].map((_,face)=>card(face)));
}
async function init(){
  presets=await (await fetch('/api/residents')).json();
  colors=structuredClone(presets);
  try{
    const saved=JSON.parse(localStorage.getItem(key));
    for(const role of Object.keys(labels))for(let i=0;i<4;i++){
      const pair=saved?.[role]?.[i];
      if(Array.isArray(pair)&&pair.length===2&&pair.every(valid))colors[role][i]=pair;
    }
  }catch{}
  for(const btn of document.querySelectorAll('[data-role]'))btn.onclick=()=>{
    group=btn.dataset.role;history.replaceState(null,'',group==='female'?'#sellers':'#coopers');show();
  };
  $('zoom').onclick=()=>{
    const close=$('lineup').classList.toggle('close');
    $('zoom').setAttribute('aria-pressed',close);$('zoom').textContent=close?'Full body':'Close-up';
  };
  $('natural').onclick=()=>{colors[group]=labels[group].map(()=>['natural','natural']);save();show()};
  $('vary').onclick=()=>{colors[group]=structuredClone(presets[group]);save();show()};
  $('download').onclick=()=>{
    const looks=Object.entries(colors).flatMap(([body,pairs])=>pairs.map(([upper,apron],face)=>({body,face,upper,apron})));
    const link=document.createElement('a');
    link.href=URL.createObjectURL(new Blob([JSON.stringify(looks,null,2)],{type:'application/json'}));
    link.download='boston-residents.json';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),1000);
  };
  show();
}
init().catch(()=>{$('warning').hidden=false});
