const $=q=>document.querySelector(q)
const {styles,cast,species,hair,faces}=window.Boston
const resource=location.pathname==='/harbor'?'/quay/':'../../Harbour/Plugins/CartyxPartner/Resources/Quay/'
// Rebuilding the PNGs while the review server is running should show
// fresh art on reload. Each sheet is loaded once during a review.
const revision=resource==='/quay/'?'?review='+Date.now():''
const labels={
 seamen:['Cargo porter','Line hauler','Deck swabber','Lookout','Rope handler','Cargo clerk'],
 seawomen:['Canvas worker','Line handler','Rigging hand'],
 men:['Tally clerk','Chandler','Rope worker','Cooper','Printer','Coachman','Innkeeper','Fish seller','Courier','Minister',
      'Stable hand','Shipwright','Student','Trader','Baker','Butcher','Dry goods merchant','Watchman','Traveler','Apothecary'],
 women:['Sailmaker','Fish seller','Innkeeper','Print seller','Apothecary','Merchant','Courier','Shopper','Provisioner','Reader',
        'Ribbon shopper','Rope worker','Reader','Bread seller','Seamstress','Street vendor','Traveler','Smith','Rider','Trader']
}
const dyes=['Natural','Indigo','Wine','Ochre','Moss','Teal']
const imgs={},modes=['Sailors','Town','Companions','Faces','Hair','Facial hair','Dwarf beards']
const tabs=['ship','town','party','faces','hair','beards','dwarves']
let mode=0,sex='male',race='human',action=0,face=0,haircut=14,beard=0,paused=false,tick=0,cards=[]
let originalFit=false
function img(key){
 if(!imgs[key]){
  const el=new Image()
  imgs[key]=el
  el.onload=paint
  el.onerror=()=>{$('#summary').textContent='Missing atlas '+key}
  el.src=resource+key+'.png'+revision
 }
 return imgs[key]
}
function tile(c,key,n,cols,size,dx=0,dy=0,dim=size){
 const image=img(key)
 if(image.naturalWidth)c.drawImage(image,n%cols*size,Math.floor(n/cols)*size,size,size,dx,dy,dim,dim)
}
function head(c,person){
 const f=person.face??face, h=person.hair??haircut, b=person.beard??beard
 const index=Math.floor(f/3)*6+f%3+(sex==='male'?0:3)
 tile(c,'base-'+race,index,6,256)
 if(race!=='dragonborn'){
  c.filter='grayscale(1) sepia(1) brightness(.83)'
  if(h<24)tile(c,'hair-'+sex,h,6,256,-12,-20)
  if(sex==='male'&&b>0){
   if(originalFit)tile(c,'beards',b-1,6,256)
   else{
    const jaw=img('jaw-'+race)
    const x=(f%3*6+(b-1)%6)*160,y=(Math.floor(f/3)*8+Math.floor((b-1)/6))*168
    if(jaw.naturalWidth)c.drawImage(jaw,x,y,160,168,62,89,160,168)
   }
  }
  c.filter='none'
 }
}
function frame(person){
 const i=tick%4,move=[0,1,2,3,3,2,1,0][tick%8]
 if(person.who)return action===0?1:(action===1?8:20)+i
 if(person.slot!==15)return action===0?8+move:action===1?4+i:i
 if(action!==0)return action===1?4+i:20+i
 const t=tick%20
 return t<4?16+t:t<8?i:t<12?12+i:t<16?19-i:4+i
}
function paint(){
 for(const {canvas,person} of cards){
  const c=canvas.getContext('2d')
  c.clearRect(0,0,canvas.width,canvas.height)
  if(person.who||person.slot){
    tile(c,person.who||'cast-'+person.shift+'-'+person.slot,frame(person),4,272,-51,0,272)
  }else head(c,person)
 }
}
function add(person,title,detail){
 const figure=document.createElement('figure'),canvas=document.createElement('canvas')
 canvas.width=mode<3?170:256
 canvas.height=mode<3?246:256
 const cap=document.createElement('figcaption'),info=document.createElement('span')
 cap.textContent=title;info.textContent=detail;cap.append(info);figure.append(canvas,cap);figure.tabIndex=0;figure.role='button'
 const card={person,canvas}
 cards.push(card)
 figure.onclick=()=>{
   const dialog=$('dialog'), copy=figure.cloneNode(true)
   copy.style.maxWidth=mode<3?'min(55vh,400px)':'min(76vh,560px)'
   copy.style.margin='auto'
   copy.onclick=()=>dialog.close()
   dialog.append(copy)
   const big={canvas:copy.querySelector('canvas'),person}
   cards.push(big);paint();dialog.showModal()
   dialog.onclose=()=>{copy.remove();cards=cards.filter(x=>x!==big)}
 }
 figure.onkeydown=e=>{if(['Enter',' '].includes(e.key)){e.preventDefault();figure.click()}}
 $('section').append(figure)
}
function filter(title,options,current,change){
 const holder=document.createElement('label'),box=document.createElement('select')
 holder.append(title,box)
 options.forEach((s,i)=>box.add(new Option(s,i,false,i===current)))
 box.onchange=()=>{change(box.selectedIndex);render()}
 $('#filters').append(holder)
}
function render(){
 cards=[]
 $('section').replaceChildren();$('#filters').replaceChildren()
 $('#pause').hidden=mode>=3
 document.querySelectorAll('nav button').forEach((b,i)=>b.setAttribute('aria-pressed',i===mode))
 const castMode=mode<2
 if(mode<3) filter('Motion',castMode?['Working','Walking','Resting']:['Idle','Walk','Run'],action,v=>action=v)
 if(castMode){
  for(const p of cast.filter(p=>p.type.startsWith('sea')===(mode===0))){
   const id=p.head+1-(p.type==='seawomen'?12:0)
   const code=(p.type.includes('women')?'F':'M')+String(id).padStart(2,'0')
   add(p,labels[p.type][p.index],'Shift '+(p.shift+1)+' · '+code+' · '+dyes[p.dye])
  }
 }else if(mode===2){
  for(const who of ['guide','sandra','joey'])add({who},who,'Long Wharf')
 }else{
  if(mode>=5)sex='male'
  if(mode===6)race='dwarf'
  if(mode>3&&race==='dragonborn')race='human'
  const races=mode===3?species:species.filter(k=>k!=='dragonborn')
  if(mode!==6)filter('Species',races,races.indexOf(race),v=>{race=races[v];beard=0})
  if(mode<5) filter('Body',['Male','Female'],+(sex==='female'),v=>{sex=v?'female':'male';beard=0})
  const names=faces[sex][race],cuts=[...hair[sex],'bald'],beards=['none',...styles.slice(0,race==='dwarf'?48:40)]
  if(mode!==3)filter('Face',names,face,v=>face=v)
  if(mode!==4&&race!=='dragonborn')filter('Hair',cuts,haircut,v=>haircut=v)
  if(mode<5&&race!=='dragonborn'&&sex==='male')filter('Beard',beards,beard,v=>beard=v)
  if(sex==='male'&&race!=='dragonborn'&&(mode>=5||beard)){
   const compare=document.createElement('button')
   compare.textContent=originalFit?'Show revised fit':'Show first fit'
   compare.onclick=()=>{originalFit=!originalFit;render()}
   $('#filters').append(compare)
  }
  const choice=mode===3?names:mode===4?cuts:beards
  choice.forEach((title,i)=>{
   if(mode===6&&i<=40)return
   const label=mode>=5?(i>40?'Dwarf · '+(i-40):i===0?'Bare face':i<=36?'Chart · '+i:'Extra · '+(i-36)):race+' · '+(i+1)
   add({[mode===3?'face':mode===4?'hair':'beard']:i},title,label)
  })
 }
 $('#summary').textContent=[
 '18 sailors • Two shifts share nine work outfits. Watch the first porter handle the cargo.',
 '40 faces and 40 outfits • 21 positions on each of two shifts. Some outfits return with a different dye.',
 'The guide, Sandra and Joey • Side view at the same preview height. In play, the children are smaller.',
 '9 faces per body and species • The game applies your own skin and hair colors.',
 '24 hairstyles and a bald option per body. The catalog uses a neutral tint.',
 '36 chart styles and four additional beards. Select Dwarf to see eight more styles.',
 'Eight additional dwarf styles • Change the face and hair to compare the fit. Find them on page five of Facial hair in the game.'
 ][mode]+'   Select a portrait to enlarge it.'+(mode>=5?(originalFit?'   Showing first fit.':'   Showing revised fit.'):'')
 paint()
}
modes.forEach((label,i)=>{const b=document.createElement('button');b.textContent=label;b.onclick=()=>{location.hash=tabs[i]};$('nav').append(b)})
$('dialog button').onclick=()=>$('dialog').close()
$('#pause').onclick=e=>{paused=!paused;e.target.textContent=paused?'Resume motion':'Pause motion'}
function view(){
 mode=Math.max(0,tabs.indexOf(location.hash.slice(1)))
 action=0;render()
}
window.addEventListener('hashchange',view)
view()
setInterval(()=>{if(!paused&&mode<3){tick++;paint()}},155)
