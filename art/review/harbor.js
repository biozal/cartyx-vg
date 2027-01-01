const $=q=>document.querySelector(q)
const {styles,cast,species,hair,faces}=window.Boston
const candidate=new URLSearchParams(location.search).get('review')!=='0'
const prefix=candidate?'review-':''
const roster=window.CastSpecies
const painted=()=>roster.species.includes(race)
if(candidate){
 styles[45]='Swept point';styles[47]='Short twists'
 for(const s of species){
  faces.male[s].push('Profile I','Profile II','Profile III','Profile IV','Profile V','Profile VI')
  faces.female[s].push('Profile I','Profile II','Profile III','Profile IV','Profile V','Profile VI')
 }
 for(const id of roster.species){
  species.push(id)
  for(const body of ['male','female'])faces[body][id]=roster.faces(id)
 }
}
const resource=location.pathname==='/harbor'?'/quay/':'harbor-v2/preview/'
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
let originalFit=false,previous=false,viewBack=false
let worldScale=candidate
if(candidate){modes.push('Conversation','Player fit','NPC library');tabs.push('talk','fit','library')}
let build=0,styled=1,fitFace=0
const chat=window.HarborTalk
const params=new URLSearchParams(location.search)
let house=params.get('collection')!=='wild',coat=0
let fullFigure=params.get('figure')==='1'
const houseCat=()=>race==='catfolk'&&house
let hairView=0
const shortStyles=[1,13]
let trimOnly=params.get('styles')==='short'
const compareHair=()=>mode===4&&painted()&&hairView===0
const goblinCuts={
 male:['Waves','Low ponytail','Short curls','Waves','Low ponytail','Bald crown','Waves','Low ponytail','Short curls','Locs','Bald','Tight curls','Waves','Low ponytail','Thinning curls'],
 female:['Curled bun','Chignon','Curly bob','Loose bun','Twisted bun','Curly bob','Crown braid','Plait','Loose curls','Pinned braids','Headband','Round curls','Curled bun','Chignon','Loose curls']
}
if(species.includes(params.get('species')))race=params.get('species')
if(params.get('body')==='female')sex='female'
let fitView=params.get('view')==='anchors'?2:0
let comparisonMode=Math.max(0,['fit','scale','catgear','designs','dyes'].indexOf(params.get('view'))),scalePose=0
let gearView=Number(params.get('gear')==='1'),collarZoom=Number(params.get('closeup')==='1')
const designs={robot:['Brass boiler','Porcelain','Ironworks','Firefly'],turtlefolk:['Amber','Slate','Snapper','Seafarer']}
const wardrobe=['human','goblin','catfolk','crowfolk']
let design=race==='turtlefolk'?'turtlefolk':'robot',dyeRace=wardrobe.includes(race)?race:'human'
const classes=['Barbarian','Bard','Cleric','Druid','Fighter','Monk','Paladin','Ranger','Rogue','Sorcerer','Warlock','Wizard']
const scalePoses=['Ranger portrait','Travel gear','Walk','Run','Rear']
const dwarfCuts=['Stout','Heavy','Burly','Massive']
const rangerViews=['Portrait','Travel gear','Walk','Run']
let ranger=params.get('view')==='ranger',pose=0
if(ranger){sex='female';race='human'}
let showSockets=params.get('points')==='1',actorFit=+(candidate&&params.get('view')!=='current')
let subset=Math.max(0,['all','new','human','gnome','dwarf'].indexOf(params.get('people')))
let libraryFilter=1+roster.species.indexOf(params.get('species'))
let exchange=0,story=0,variant=0,slow=0,closeup=Number(params.get('view')==='neck'||params.get('closeup')==='1')
const circles=[
 ['On deck',0,30,33,32],['On the quay',1,15,22,31],['Market sellers',0,6,28,17],
 ['At the inn',1,8,7,6],['Town square',0,19,9,8],['At the print shop',1,9,4,27]
]
const requested=chat.companions.findIndex(p=>p.id===params.get('with'))
if(requested>=0)exchange=circles.length+requested
const partner=()=>chat.companions[exchange-circles.length]
const exchangeFrame=()=>partner()?chat.pair(tick,story,partner()):chat.group(tick,story)
const inMotion=()=>mode<3||mode===7||mode===9
const chatting=()=>mode===7||(mode<3||mode===9)&&(action===3||action===4)
const ready=()=>candidate&&mode===0&&action===5
let weapon=1
const actor=p=>actorFit&&!previous?roster.identity(p):p
const role=p=>labels[p.type][p.index]+(p.kind?' · '+p.kind:'')
const actorKey=key=>'review-'+(actorFit||mode===9?(showSockets?'pinned-':'anchored-'):'')+key
const actorId=p=>p.sample??p.shift+'-'+p.slot
const social=(p,center=false)=>img(actorKey((center?'center-':'social-')+actorId(p)))
const stature=p=>roster.scale[p.kind]??p.scale??1
function atFeet(c,p,x,y,draw){
 const scale=stature(p)
 c.save();c.imageSmoothingEnabled=false
 c.translate(x,y);c.scale(scale,scale);c.translate(-x,-y)
 draw()
 c.restore()
}
function singlePose(p){
 const n=p.who?chat.companions.findIndex(a=>a.id===p.who):p.sample?p.head:p.slot+p.shift*3
 const speaking=action===3
 const duration=24+n%5
 const local=tick+(variant===0?n*5:0)
 const v=variant?variant-1:(Math.floor(local/duration)+n)%4
 if(p.who)return chat.dialoguePose(p.who,speaking,v,local%duration,duration)
 return chat.pose(speaking,v,local%duration,duration)
}
const dialogueImg=p=>img('review-dialogue-'+p.id)
function shadow(c,x,y,w){
 c.fillStyle='#111f2566';c.beginPath();c.ellipse(x,y-1,w,6,0,0,2*Math.PI);c.fill()
}
function drawPair(c,frame){
 for(const [i,p] of frame.people.entries()){
  if(closeup){
   c.save()
   c.beginPath();c.rect(150*i,0,150,112);c.clip()
   chat.drawDialogue(c,dialogueImg(p),p,75+150*i,192,i===1)
   c.restore()
  }else{
   const x=i?290:150
   shadow(c,x,222,34*p.scale)
   chat.drawDialogue(c,dialogueImg(p),p,x,222,i===1,p.scale)
  }
 }
}
function drawGroup(){
 const scene=$('#exchange canvas')
 if(!scene)return
 const frame=exchangeFrame()
 const c=scene.getContext('2d')
 c.clearRect(0,0,scene.width,scene.height)
 c.imageSmoothingEnabled=false
 const labels=$('#roles').children
 if(partner())drawPair(c,frame)
 else for(const i of [1,0,2]){
  const [,shift,...slots]=circles[exchange]
  const person=actor(cast.find(p=>p.slot===slots[i]&&p.shift===shift))
  const p=frame.people[i],x=[103,220,337][i],y=i===1?211:226
  p.label=role(person)
  if(closeup){
   c.save()
   c.beginPath();c.rect(i*100,0,100,112);c.clip()
   chat.draw(c,social(person,i===1),p,i*100+50,197,i===2)
   c.restore()
  }else{
   shadow(c,x,y,38*stature(person))
   atFeet(c,person,x,y,()=>chat.draw(c,social(person,i===1),p,x,y,i===2))
  }
 }
 for(const [i,p] of frame.people.entries()){
  const label=labels[i]
  if(label.dataset.current!==p.name){
   label.className=p.talk?'active':''
   label.querySelector('strong').textContent=p.label
   label.querySelector('span').textContent=p.role+' · '+p.name
   label.dataset.current=p.name
  }
 }
}
function previewGroup(){
 const count=partner()?2:3
 filter('Group',[...circles.map(a=>a[0]),...chat.companions.map(p=>'With '+p.name)],exchange,v=>{exchange=v;tick=0})
 filter('Exchange',[partner()?'Back and forth':'Round table','Quick questions','Longer replies'],story,v=>{story=v;tick=0})
 filter('View',[partner()?'Full figures':'Full group','Neck close-up'],closeup,v=>closeup=v)
 const skip=document.createElement('button')
 skip.textContent='Next speaker'
 skip.onclick=()=>{tick+=exchangeFrame().remaining;paint()}
 $('#filters').append(skip)
 const scene=document.createElement('div')
 scene.id='exchange'
 scene.innerHTML='<canvas width="440" height="248"></canvas><div id="roles">'+
   '<div><strong></strong><span></span></div>'.repeat(count)+'</div>'
 scene.firstChild.setAttribute('aria-label',partner()?'Player talking with '+partner().name:'Three people taking turns talking')
 scene.lastChild.style.gridTemplateColumns='repeat('+count+',1fr)'
 $('section').append(scene)
 if(closeup){
  scene.firstChild.width=300
  scene.firstChild.height=112
 }
}
function img(key){
 if(!imgs[key]){
  const el=new Image()
  imgs[key]=el
  el.onload=paint
  el.onerror=()=>{$('#summary').textContent=/^review-(anchored|pinned)-/.test(key)?
   'Run npm run study from art/review to generate the NPC study.':/^HeadFit-(anchors|points)/.test(key)?
   'Run node anchor-review.mjs from art/review to generate the socket study.':key.startsWith('HeadFit-')?
   'From Harbour, run Tools/test_chapter.sh -RenderOffscreen -LookResume -HeadFit -CastStudy, then reload.':'Missing atlas '+key}
  const localFit=resource!=='/quay/'&&key.startsWith('HeadFit-')
  el.src=(localFit?'../../Harbour/Saved/Agent/':resource)+key+'.png'+revision
 }
 return imgs[key]
}
function tile(c,key,n,cols,size,dx=0,dy=0,dim=size){
 const image=img(key)
 if(image.naturalWidth)c.drawImage(image,n%cols*size,Math.floor(n/cols)*size,size,size,dx,dy,dim,dim)
}
function gnomeCut(c,index,f,h,tint){
 const {left,up,width,edge,end,omit}=window.GnomeHair.fit(sex,f,h)
 function layer(name){
  c.save()
  c.translate(left,-up)
  c.scale(width/256,1)
  c.beginPath();c.rect(0,0,256,256)
  for(const rect of omit)c.rect(...rect)
  c.clip('evenodd')
  c.filter=tint
  tile(c,'review-'+name+'-'+sex,h,6,256)
  c.restore()
 }
 layer('lining')
 tile(c,'review-base-gnome',index,6,256)
 layer('hair')
 // Redraw just the pointed ears, far cheek and any eyewear above the locks.
 c.save()
 c.beginPath()
 for(let x=0;x<256;x++)if(edge[x]<end[x])c.rect(x,edge[x],1,end[x]-edge[x])
 c.clip()
 tile(c,'review-base-gnome',index,6,256)
 c.restore()
}
function gnomeBack(c,h,tint){
 const {start,stop,bands}=window.GnomeHair.rear(sex,h)
 // Register to the middle of the smaller rear skull at (128,100).
 // The full back sheet includes a second, human pair of ears.
 c.save()
 c.imageSmoothingEnabled=false
 c.translate(128,100);c.scale(.87,.86);c.translate(-128,-100)
 c.beginPath();c.rect(0,start,256,stop-start);c.clip()
 if(bands.length){
  c.save();c.beginPath()
  for(const band of bands)c.rect(...band)
  c.clip();tile(c,'back-'+sex,h,6,256);c.restore()
 }
 c.filter=tint
 tile(c,'review-rear-'+sex,h,6,256)
 c.restore()
}
function paintedHead(c,f,index,back,xOffset=0){
 const cat=race==='catfolk',shell=race==='turtlefolk'
 const base=houseCat()?'house':race
 const layer='review-anchored-'+(back?'rear-':'base-')+base+(cat&&coat?'-'+coat:'')
 c.imageSmoothingEnabled=false
 if(mode===4){
  // Both drawings are registered at (128,158). Keep the same pixel
  // scale and baseline when comparing the hairline and the nape.
  tile(c,layer,index,6,256,xOffset-135,-82,512)
 }else if(fullFigure&&roster.anatomy.includes(race)){
  const value=cat?coat||(house?roster.domesticColors[f]:roster.wildColors[Math.floor(f/3)]):0
  tile(c,'review-anchored-body-'+race+(value?'-'+value:''),(sex==='male'?0:12)+(back?8:0),4,272,-8,-6)
  const scale=cat?.375:shell?.51:race==='crowfolk'?.48:.46
  const x=shell?158:128,y=shell?116:race==='crowfolk'?91:88
  tile(c,layer,index,6,256,x-(back?128:shell?98:117)*scale,y-158*scale,256*scale)
 }else tile(c,layer,index,6,256,-40,-12,336)
}
function head(c,person){
 const f=person.face??face, h=person.hair??haircut, b=person.beard??beard
 const index=Math.floor(f/3)*6+f%3+(sex==='male'?0:3)
 if(painted()){
  paintedHead(c,f,index,mode===4?hairView===2:viewBack)
  if(compareHair())paintedHead(c,f,index,true,242)
  return
 }
 const tint='grayscale(1) sepia(1) brightness(.83)'
 const gnome=race==='gnome'&&candidate&&!previous
 if(viewBack&&mode===4){
  const horns=race==='tiefling'&&candidate&&!previous
  const base=species.indexOf(horns?'human':race)*2+(sex==='male'?0:1)
  if(!previous&&candidate||h===24)tile(c,'bare',base,6,256)
  if(gnome&&h<24)return gnomeBack(c,h,tint)
  if(h<24)tile(c,'back-'+sex,h,6,256)
  if(h<24&&candidate&&!previous){
   c.filter=tint
   tile(c,'review-rear-'+sex,h,6,256)
   c.filter='none'
  }
  if(horns)tile(c,'review-reverse-horns',index,6,256)
  return
 }
 if(gnome){
  // Leave room for crowns above the face and long locks behind the ear.
  c.translate(25,32)
  c.imageSmoothingEnabled=false
 }
 if(gnome&&h<24)gnomeCut(c,index,f,h,tint)
 else{
  if(candidate&&!previous&&h<24&&race!=='dragonborn'){
   c.filter=tint;tile(c,'review-lining-'+sex,h,6,256,-12,-20);c.filter='none'
  }
  tile(c,prefix+'base-'+race,index,6,256)
 }
 if(race!=='dragonborn'){
  c.filter=tint
  if(!gnome&&h<24)tile(c,(previous?'':prefix)+'hair-'+sex,h,6,256,-12,-20)
  if(sex==='male'&&b>0){
   const closeCut=candidate&&shortStyles.includes(b)
   if(originalFit&&!closeCut)tile(c,prefix+'beards',b-1,6,256)
   else if(closeCut&&!originalFit){
    const trims=img('review-anchored-trims-'+race)
    if(trims.naturalWidth)c.drawImage(trims,shortStyles.indexOf(b)*112,f*72,112,72,70,88,112,72)
   }else{
    const jaw=img(f>=9?'review-extra-'+race:(race==='dwarf'?prefix:'')+'jaw-'+race)
    const x=(f%3*6+(b-1)%6)*160,y=(Math.floor(f%9/3)*8+Math.floor((b-1)/6))*168
    if(jaw.naturalWidth)c.drawImage(jaw,x,y,160,168,62,89,160,168)
   }
  }
  c.filter='none'
  // Hair belongs behind the horns. The original and revised galleries
  // share the same first 18 portraits, including their horn silhouettes.
  if(race==='tiefling'&&h<24)tile(c,'review-horns',index,6,256)
 }
}
function frame(person){
 if(candidate&&!previous&&action===0&&(person.slot===32||person.type==='men'&&person.index===17)){
  // Pause at the two ends of the sweep. Turn through center at normal speed.
  return 8+[0,0,0,1,2,3,4,4,4,5,6,7][tick%12]
 }
 const i=tick%4,move=[0,1,2,3,3,2,1,0][tick%8],step8=tick%8
 if(person.who){
  if(action===0)return 1
  if(action===1)return (step8&1)?4+(step8>>1):8+(step8>>1)
  if(action===2)return (step8&1)?16+(step8>>1):20+(step8>>1)
  if(action===5)return [0,0,1,2,3,4,5,4,3,2,1,0][tick%12]
  if(action===6)return 4+[0,0,1,1,2,2,3,3][tick%8]
  return 1
 }
 if(person.slot!==15){
  if(action===0)return 8+(candidate&&!previous?tick%8:move)
  if(action===1)return 4+i
  if(action===5&&mode<2)return step8
  return i
 }
 if(action!==0)return action===1?4+i:20+i
 const t=tick%20
 return t<4?16+t:t<8?i:t<12?12+i:t<16?19-i:4+i
}
function paint(){
 if(mode===7)return drawGroup()
 for(const {canvas,person} of cards){
  const c=canvas.getContext('2d')
  c.clearRect(0,0,canvas.width,canvas.height)
  if(mode===8){
    if(person.gearCell!==undefined){
     const sheet=img('HeadFit-'+(person.sheet??(house?'housegear':'catgear'))+'-'+sex)
     const cell=person.gearCell,w=canvas.width,h=canvas.height
     // The walking crop is panned 16 pixels in Unreal to show the tail.
     const left=(288-w)/2+(w!==288&&cell>=12&&cell%4===1?16:0)
     const top=h===384?0:18
     if(sheet.naturalWidth)c.drawImage(sheet,cell%4*288+left,Math.floor(cell/4)*384+top,w,h,0,0,w,h)
     continue
    }
    if(person.column!==undefined){
     const sheet=img('HeadFit-scale-'+sex)
     if(sheet.naturalWidth){
      canvas.parentElement.hidden=person.column*256>=sheet.naturalWidth
      c.drawImage(sheet,person.column*256,scalePose*canvas.height,256,canvas.height,0,0,256,canvas.height)
     }
     continue
    }
    if(person.ranger){
     tile(c,'HeadFit-ranger-female',person.face+15*person.pose,15,160)
     continue
    }
    const i=person.face+15*(person.build+styled*4)
    const sheet=(houseCat()?'house':race)+'-'+sex
    tile(c,'HeadFit-'+(person.anchors?'anchors':'')+sheet,i,15,160)
    if(person.anchors&&showSockets)tile(c,'HeadFit-points'+sheet,i,15,160)
  }else if(ready()){
    const body=img(actorKey('guard-'+person.shift+'-'+person.slot))
    atFeet(c,person,74,228,()=>window.SailorGear.draw(c,body,img('review-sidearms'),person,weapon,tick))
  }else if(chatting()){
    const pose=singlePose(person)
    if(person.who)chat.drawDialogue(c,dialogueImg(pose),pose,85,228,false,person.scale)
    else atFeet(c,person,85,228,()=>chat.draw(c,social(person),pose,85,228,false,person.joint))
    const info=canvas.nextElementSibling.querySelector('span')
    info.textContent=pose.role+' · '+pose.name+(person.who||person.sample?'':' · Shift '+(person.shift+1))
  }else if(person.who||person.slot||person.sample){
    const sprite=person.who||'cast-'+actorId(person)
    // Scale about the soles, using the same anchor as the conversation poses.
    const scale=stature(person)
    c.imageSmoothingEnabled=false
    const step8=tick%8
    if(person.who&&candidate&&!previous&&(action===5||action===6)){
     tile(c,'review-sit-'+person.who,frame(person),4,272,85-136*scale,228-228*scale,272*scale)
    }else if(person.who&&candidate&&!previous&&(action===1||action===2)&&(step8&1)){
     const oddTile=(action===1?4:16)+(step8>>1)
     tile(c,'review-inbetween-'+person.who,oddTile,4,272,85-136*scale,228-228*scale,272*scale)
    }else if(!person.who&&!person.sample&&candidate&&!previous&&action===1&&(step8&1)){
     tile(c,'review-gait-'+actorId(person),(step8>>1),4,272,85-136*scale,228-228*scale,272*scale)
    }else if(!person.who&&!person.sample&&candidate&&!previous&&action===5&&mode===1){
     tile(c,'review-gait-'+actorId(person),4+step8,4,272,85-136*scale,228-228*scale,272*scale)
    }else{
     const key=candidate&&!previous&&!person.who?actorKey(sprite):(previous?'':prefix)+sprite
     const idx=person.who&&(action===1||action===2)?(action===1?8:20)+(step8>>1):frame(person)
     tile(c,key,idx,4,272,85-136*scale,228-228*scale,272*scale)
    }
  }else{
   c.save();head(c,person);c.restore()
  }
 }
}
function add(person,title,detail){
 const figure=document.createElement('figure'),canvas=document.createElement('canvas')
 canvas.width=mode===8?160:ready()?194:mode<3||mode===9?170:256
 canvas.height=mode===8?160:mode<3||mode===9?246:256
 if(person.column!==undefined){canvas.width=256;canvas.height=432}
 if(person.gearCell!==undefined){
  const zoom=comparisonMode===2&&collarZoom
  canvas.width=zoom?136:288;canvas.height=zoom?154:384
 }
 if(mode===4&&painted()){
  canvas.width=compareHair()?484:242
  if(race==='goblin')canvas.height=294
 }
 if(mode>=3&&mode<=6&&race==='gnome'&&candidate&&!previous&&!viewBack)canvas.height+=32
 if(mode===5&&candidate&&trimOnly)canvas.height-=50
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
 box.setAttribute("aria-label",title);holder.append(title,box)
 options.forEach((s,i)=>box.add(new Option(s,i,false,i===current)))
 box.onchange=()=>{change(box.selectedIndex);render()}
 $('#filters').append(holder)
}
function render(){
 cards=[]
 $('section').replaceChildren();$('#filters').replaceChildren()
 $('section').classList.toggle('turns',compareHair())
 $('section').classList.toggle('wardrobe',mode===8&&comparisonMode>=2)
 $('section').classList.toggle('trims',candidate&&mode===5&&trimOnly)
 $('#pause').hidden=!inMotion()
 document.querySelectorAll('nav button').forEach((b,i)=>b.setAttribute('aria-pressed',b.textContent===modes[mode]))
 if(mode===8){
  filter('Compare',['Face fit','Full figures','Catfolk outfits','Body designs','Armor dyes'],comparisonMode,v=>comparisonMode=v)
  if(comparisonMode>=3){
   $('section').classList.remove('pairs')
   const body=comparisonMode===3,kinds=body?Object.keys(designs):wardrobe,kind=body?design:dyeRace
   filter('Species',kinds.map(k=>k[0].toUpperCase()+k.slice(1)),kinds.indexOf(kind),v=>{if(body)design=kinds[v];else dyeRace=kinds[v]})
   filter('Face set',['Male','Female'],+(sex==='female'),v=>sex=v?'female':'male')
   const rows=body?[...designs[kind],...designs[kind].map(s=>s+' · dyed')]:
    ['Original','Upper · blue','Pants / hem · green','Cloak · violet','Belt · copper','All four dyes']
   for(const [i,name] of rows.entries())for(const [j,pose] of ['Portrait','Walk','Run','Rear'].entries())
    add({gearCell:i*4+j,sheet:'dyes'+kind},name,pose)
   $('#summary').textContent=body?'Four designs with the same head. The last four rows show custom finishes.':
    'One piece changes in each row. The last row combines the four dyes. Select a figure to enlarge it.'
   paint()
   return
  }
  if(comparisonMode===2){
   $('section').classList.remove('pairs')
   filter('Body',['Male','Female'],+(sex==='female'),v=>sex=v?'female':'male')
   filter('Collection',['House cats','Wild cats'],house?0:1,v=>house=v===0)
   filter('Wardrobe',['Class portraits','Equipped gear'],gearView,v=>gearView=v)
   filter('View',['Full figures','Neck close-up'],collarZoom,v=>collarZoom=v)
   if(!gearView)for(const [gearCell,name] of classes.entries())add({gearCell},name,house?'Calico':'Spotted I')
   else for(const [i,name] of ['Travel coat','Steel armor','Leather'].entries())
    for(const [j,pose] of ['Standing','Walk','Run','Rear'].entries())add({gearCell:12+4*i+j},name,pose)
   $('#summary').textContent=gearView?'Fighter equipment in Unreal. Each row of four poses uses one starting kit.':'Unreal portraits with the same face and coat across all 12 classes. Choose Equipped gear to check the travel outfits.'
   paint()
   return
  }
  if(comparisonMode===1){
   $('section').classList.remove('pairs')
   filter('Body',['Male','Female'],+(sex==='female'),v=>sex=v?'female':'male')
   filter('Pose',scalePoses,scalePose,v=>scalePose=v)
   const names=['Gnome','Human','Dragonborn',...dwarfCuts.map(b=>'Dwarf · '+b),'Wild Catfolk','House Catfolk']
   for(const [column,title] of names.entries())add({column},title,scalePoses[scalePose])
   $('#summary').textContent='Each figure uses its default height in Boston. Compare the Gnome, Human and Dragonborn on one floor line, or choose a pose to check travel gear. Dwarves start on Heavy.'
   paint()
   return
  }
  filter('Species',species,species.indexOf(race),v=>{race=species[v];beard=0})
  filter('Body',['Male','Female'],+(sex==='female'),v=>{sex=v?'female':'male';beard=0})
  const names=houseCat()?roster.house:faces[sex][race],order=names.map((_,i)=>painted()?i:(i+9)%names.length)
  if(race==='human'&&sex==='female'){
   filter('Outfit',['Monk','Ranger'],+ranger,v=>ranger=!!v)
   if(ranger){
    $('section').classList.remove('pairs')
    filter('Pose',rangerViews,pose,v=>pose=v)
    filter('Face',['All faces',...order.map(i=>names[i])],fitFace,v=>fitFace=v)
    for(const i of fitFace?[order[fitFace-1]]:order)
     for(const j of fitFace?[0,1,2,3]:[pose])
      add({face:i,pose:j,ranger:true},names[i],rangerViews[j]+' · Average')
    $('#summary').textContent='Human Ranger · Female · Ponytail. These are Unreal renders. Choose one face to compare the portrait, travel gear, walk and run. Select a portrait to enlarge it.'
    paint()
    return
   }
  }
  const comparison=fitView===2&&!painted()
  const builds=race==='dwarf'?dwarfCuts:['Slim','Average','Muscular','Heavy']
  $('section').classList.toggle('pairs',comparison)
  if(race==='catfolk')filter('Collection',['House cats','Wild cats'],house?0:1,v=>house=v===0)
  if(!painted()&&race!=='dragonborn')filter('Hair',['Bare',sex==='male'?'Short':'Bun'],styled,v=>styled=v)
  filter('Face',['All faces',...order.map(i=>names[i])],fitFace,v=>fitFace=v)
  if(!fitFace)filter('Build',builds,build,v=>build=v)
  if(!painted())filter('View',['In game','Anchor study','Side by side'],fitView,v=>fitView=v)
  if(fitView&&!painted())filter('Anchors',['Hidden','Visible'],+showSockets,v=>showSockets=!!v)
  for(const i of fitFace?[order[fitFace-1]]:order)
   for(const b of fitFace?[0,1,2,3]:[build]){
    if(painted()||fitView!==1)add({face:i,build:b},names[i],builds[b]+(comparison?' · In game':' · '+sex))
    if(fitView&&!painted())add({face:i,build:b,anchors:true},names[i],builds[b]+' · Anchor study')
   }
  $('#summary').textContent=painted()?'Unreal creator preview · Original coat colors. Select a face to compare all four builds.':fitView?
   'Monk portraits · Shared anchors. '+(comparison?'Each pair shows the Unreal render on the left and the web reference on the right. ':'')+
   (showSockets?'White marks the skull pivot, turquoise traces the jaw, nape and throat, and gold follows the collar. ':'')+
   'Select any portrait to enlarge it.':
   'Unreal portraits on the Monk outfit. Choose one face to compare all four builds. Select a portrait to enlarge it.'
  paint()
  return
 }
 $('section').classList.remove('pairs')
 const castMode=mode<2
 const motion=castMode||mode===9?['Working','Walking (8f)','Resting']:['Idle','Walk (8f)','Run (8f)']
 if(candidate)motion.push('Talking','Listening')
 if(candidate&&mode===0)motion.push('Ready')
 if(candidate&&mode===1)motion.push('Running (8f)')
 if(candidate&&mode===2)motion.push('Sit down','Seated')
 if(mode<3||mode===9)filter('Motion',motion,action,v=>{action=v;variant=0;tick=0;previous=false})
 if(candidate&&mode===2)filter('Scale',['In game','Equal height'],worldScale?0:1,v=>worldScale=v===0)
 if(ready())filter('Weapon',window.SailorGear.names,weapon,v=>weapon=v)
 if(mode===7)previewGroup()
 else if(chatting())filter('Gesture',['Varied',...(action===3?chat.speaking:mode===2?chat.reactions:chat.listening)],variant,v=>{variant=v;tick=0})
 if(candidate&&(castMode||mode===7&&!partner())){
  const choices=['Current','Mixed cast · Anchors']
  if(castMode&&!chatting()&&!ready())choices.push('Previous artwork')
  filter('Fit',choices,previous?2:actorFit,v=>{actorFit=+(v===1);previous=v===2})
  if(actorFit&&!previous)filter('Anchors',['Hidden','Visible'],+showSockets,v=>showSockets=!!v)
 }
 if(chatting())filter('Speed',['Normal','Half speed'],slow,v=>slow=v)
 if(candidate&&!chatting()&&!ready()&&(mode===2||mode===4&&!painted())){
  filter('Artwork',['Revised','Previous'],+previous,v=>previous=!!v)
 }
 if(inMotion()){
  const step=document.createElement('button')
  step.textContent='Next frame'
  step.onclick=()=>{paused=true;$('#pause').textContent='Resume motion';tick++;paint()}
  $('#filters').append(step)
 }
 if(castMode){
  if(actorFit&&!previous)filter('Show',['Everyone','Gnomes and dwarves','Human','Gnome','Dwarf'],subset,v=>subset=v)
  for(const p of cast.filter(p=>p.type.startsWith('sea')===(mode===0)).map(actor)){
   if(p.kind&&subset&&(subset===1?p.kind==='human':p.kind!==['human','gnome','dwarf'][subset-2]))continue
   const id=p.head+1-(p.type==='seawomen'?12:0)
   const code=(p.type.includes('women')?'F':'M')+String(id).padStart(2,'0')
   add(p,role(p),'Shift '+(p.shift+1)+' · '+code+' · '+dyes[p.dye])
  }
 }else if(mode===9){
  filter('Species',['All species',...roster.species],libraryFilter,v=>libraryFilter=v)
  filter('Anchors',['Hidden','Visible'],+showSockets,v=>showSockets=!!v)
  const kind=roster.species[libraryFilter-1]
  for(const p of roster.samples){
   if(kind&&p.kind!==kind)continue
   const title=p.kind==='robot'?(p.head===6?'Brass Robot':'Enamel Robot'):p.kind
   add(p,title,p.task??labels[p.type][p.index])
  }
  $('#summary').textContent=kind==='robot'?'Crystal-powered clockwork · Select a figure to enlarge it. Change Motion to inspect walking, speaking and listening.':
    'Casting examples for other regions. These NPCs are separate from the Boston shifts.'
  paint()
  return
 }else if(mode===2){
  for(const {id,name,scale} of chat.companions)add({who:id,scale:worldScale?scale:1},name,'Long Wharf')
 }else if(mode<7){
  if(mode>=5)sex='male'
  if(mode===6)race='dwarf'
  const races=mode===3?species:species.filter(k=>k!=='dragonborn'&&(mode===4||!roster.species.includes(k)))
  if(!races.includes(race))race='human'
  if(mode!==6)filter('Species',races,races.indexOf(race),v=>{race=races[v];beard=0;previous=false})
  if(mode<5) filter('Body',['Male','Female'],+(sex==='female'),v=>{sex=v?'female':'male';beard=0})
  if(painted()){
   if(race==='catfolk'){
    filter('Collection',['House cats','Wild cats'],house?0:1,v=>{house=v===0;coat=0})
    filter('Coat color',Object.keys(roster.coats),coat,v=>coat=v)
   }
   const names=houseCat()?roster.house:faces[sex][race]
   if(mode===4){
    filter('View',['Side by side','Three-quarter','Back'],hairView,v=>hairView=v)
    const feature={goblin:'Hair',lionfolk:sex==='male'?'Manes':'Ruffs',catfolk:'Coats and ears',
     crowfolk:'Plumage',turtlefolk:'Scales and ridges',robot:'Head casings'}[race]
    names.forEach((name,i)=>add({face:i},race==='goblin'?goblinCuts[sex][i]:name,
      (race==='goblin'?name:race==='catfolk'&&coat?Object.keys(roster.coats)[coat]:race)+' · '+sex))
    $('#summary').textContent=feature+' · '+(compareHair()?'Three-quarter view on the left, back on the right. ':'')+
     (race==='goblin'?'Each hairstyle is painted with its face. ':race==='catfolk'?'Each coat has matching rear markings. ':
      'Each group of three portraits shares a back view. ')+'Select a pair or portrait to enlarge it.'
    paint()
    return
   }
   if(roster.anatomy.includes(race))filter('Framing',['Portrait','Full figure'],+fullFigure,v=>fullFigure=!!v)
   filter('View',['Three-quarter','Back'],+viewBack,v=>viewBack=!!v)
   names.forEach((name,i)=>add({face:i},name,(race==='catfolk'&&coat?Object.keys(roster.coats)[coat]:race)+' · '+sex))
   $('#summary').textContent=race==='robot'?'Clockwork designs · Compare the lenses and casings, or select Full figure to see the chassis.':
    race==='catfolk'?'Choose the markings first. Coat color changes the fur across the collection. Select As painted to see the original colors.':
    'Creator study · Complete heads with individual markings. Select a portrait to enlarge it.'
   paint()
   return
  }
  const names=faces[sex][race],cuts=[...hair[sex],'bald'],beards=['none',...styles.slice(0,race==='dwarf'?48:40)]
  // Keep the original source coordinates for every remaining style.
  const beardSlots=beards.map((_,i)=>i).filter(i=>beards[i]!=='Toothbrush')
  if(mode===4)filter('View',['Three-quarter','Back'],+viewBack,v=>viewBack=!!v)
  if(mode!==3)filter('Face',names,face,v=>face=v)
  if(candidate&&mode===5)filter('Styles',['All styles','Short styles'],+trimOnly,v=>trimOnly=!!v)
  if(mode!==4&&race!=='dragonborn')filter('Hair',cuts,haircut,v=>haircut=v)
  if(mode<5&&race!=='dragonborn'&&sex==='male')filter('Beard',beardSlots.map(i=>beards[i]),beardSlots.indexOf(beard),v=>beard=beardSlots[v])
  if(sex==='male'&&race!=='dragonborn'&&(mode>=5||beard)){
   const compare=document.createElement('button')
   compare.textContent=originalFit?'Show revised fit':'Show first fit'
   compare.onclick=()=>{originalFit=!originalFit;render()}
   $('#filters').append(compare)
  }
  const choice=mode===3?names:mode===4?cuts:beards
  const order=mode>=5?beardSlots:choice.map((_,i)=>i)
  if(mode===3&&candidate)order.unshift(...order.splice(9))
  order.forEach(i=>{
   if(candidate&&mode===5&&trimOnly&&i&&!shortStyles.includes(i))return
   const title=choice[i]
   if(mode===6&&i<=40)return
   const label=mode>=5?(i>40?'Dwarf · '+(i-40):i===0?'Bare face':i<=36?'Chart · '+i:'Extra · '+(i-36)):(mode===3&&i>=9?'New · ':'')+race+' · '+(i+1)
   add({[mode===3?'face':mode===4?'hair':'beard']:i},title,label)
  })
 }
 const note=actorFit&&!previous&&(castMode||mode===7&&!partner())?
  'Anchor study · '+(showSockets?'White marks the pivot and gold marks the neck edges. ':''):''
 if(ready()){
  $('#summary').textContent='Select Unarmed, Cutlass or Dagger. Pause to swap equipment on the same pose, or select a sailor for a closer look.'
  $('#summary').prepend(note)
  paint()
  return
 }
 if(chatting()){
  $('#summary').textContent=mode===7?(partner()?
   'The Ranger stands in for your character. The gold label follows the speaker. Choose Neck close-up to compare expressions.':
   'The gold label follows the speaker. Choose a companion under Group for a one-on-one conversation.'):
   'Four gestures per role. Choose a gesture to compare it across the cast, or open Conversation to watch the exchange.'
  $('#summary').prepend(note)
  paint()
  return
 }
 $('#summary').textContent=[
 '18 sailors across two shifts.'+(candidate?' Choose Ready under Motion to try a cutlass or dagger.':''),
 '21 town positions on each of two shifts. Some outfits return with a different dye.',
 'Adam Paquette, Sandra and Joey • '+(worldScale?'Shown at their relative heights in Boston.':'Shown at equal height to compare the artwork.'),
 (candidate?'Six new head shapes appear first, followed by the nine earlier faces.':'9 faces per body and species.')+' The game applies your own skin and hair colors.',
 '24 hairstyles and a bald option per body. The catalog uses a neutral tint.',
 candidate&&trimOnly?'Compare bare skin, Designer stubble and Pyramid. Change Face or Species to check the fit.':'35 chart styles and four additional beards. Select Dwarf to see eight more styles.',
 'Eight additional dwarf styles • Change the face and hair to compare the fit. Compare Swept point and Short twists.'
 ][mode]+'   Select a portrait to enlarge it.'+(mode>=5?(originalFit?'   Showing first fit.':'   Showing revised fit.'):'')
 $('#summary').prepend(note)
 paint()
}
modes.forEach((label,i)=>{const b=document.createElement('button');b.textContent=label;b.onclick=()=>{location.hash=tabs[i]};$('nav').append(b)})
if(candidate)$('nav').insertBefore($('nav').children[7],$('nav').children[2])
$('dialog button').onclick=()=>$('dialog').close()
$('#pause').onclick=e=>{paused=!paused;e.target.textContent=paused?'Resume motion':'Pause motion'}
function view(){
 mode=Math.max(0,tabs.indexOf(location.hash.slice(1)))
 action=0;previous=false;viewBack=false;tick=0;variant=0
 if(candidate&&mode===0&&new URLSearchParams(location.search).get('motion')==='ready')action=5
 if(candidate&&(mode<3||mode===9)&&params.get('motion')==='talking')action=3
 if(candidate&&(mode<3||mode===9)&&params.get('motion')==='listening')action=4
 if(candidate&&(mode<2||mode===9)&&params.get('motion')==='walking')action=1
 if(mode===6&&race!=='dwarf')beard=0
 render()
}
window.addEventListener('hashchange',view)
view()
function play(){
 if(!paused&&inMotion()&&!document.hidden){tick++;paint()}
 setTimeout(play,chatting()?125*(1+slow):ready()?260:mode<2&&action===0?265:action===2&&mode===2?70:action===5&&mode===1?78:(action===1&&mode<=2)?105:action===5&&mode===2?190:155)
}
play()
