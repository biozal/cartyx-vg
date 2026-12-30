// Both the compiler and the cast book use the same stable shift/slot keys.
// Each row in a turn sheet is one identity, never a random encounter roll.
;(()=>{
 const residents={
  '0-30':['gnome',0],'1-22':['gnome',1], // line hauler, line handler
  '0-27':['gnome',2],'1-25':['gnome',3], // student, trader
  '1-7':['gnome',4],'0-9':['gnome',5],   // innkeeper, print seller
  '1-31':['dwarf',0],'0-33':['dwarf',1], // swabber, canvas worker
  '0-28':['dwarf',2],'1-6':['dwarf',3],  // baker, fish seller
  '0-17':['dwarf',4],'1-18':['dwarf',5]  // provisioner, smith
 }
 // Separate casting examples for other locations, outside both Boston shifts.
 const species=['catfolk','goblin','crowfolk','turtlefolk','lionfolk','robot']
 const anatomy=['catfolk','crowfolk','turtlefolk','robot']
 // One raw painted face per marking, plus a separate fur dye. The two
 // bodies use identical option indices but distinct drawings.
 const house=['Black','Blue gray','White','Brown tabby','Ginger tabby','Silver tabby',
  'Tuxedo','Orange & white','Gray & white','Calico','Tortoiseshell','Dilute calico',
  'Seal point','Blue point','Lynx point']
 const coats={'As painted':null,Black:'292633','Blue gray':'777a86',White:'eee6dd',
  Brown:'87583d',Chocolate:'654234',Cinnamon:'af6641',Orange:'e38c42',Cream:'ecd2a7',
  Buff:'dcad7d',Fawn:'c89e86',Lilac:'ac98a3',Silver:'c6c4c4',Gold:'d6a14b',
  'Black smoke':'4c4956',Seal:'483131','Blue cream':'95929b'}
 const domesticColors=[1,2,3,4,7,12,1,7,2,7,1,16,15,2,12]
 const wildColors=[13,2,7,4,12]
 const samples=species.flatMap((kind,i)=>['men','women'].map((type,j)=>({
  type,index:[[8,6],[14,15],[0,12],[7,8],[11,16],[12,17]][i][j],dye:0,kind,
  head:2*(anatomy.includes(kind)?anatomy.indexOf(kind):i%3)+j,
  group:anatomy.includes(kind)?'folk':i<3?'visitors':'travelers',
  task:['Parcel courier','Book trader','Model boat seller','Clockwork mechanic'][anatomy.indexOf(kind)],
  joint:kind==='turtlefolk'?[126,113]:undefined,
  sample:kind+'-'+(j?'female':'male')
 })))
 const scale={human:1,dwarf:.78,gnome:.72,catfolk:1,goblin:.76,crowfolk:.97,turtlefolk:.95,lionfolk:1.06,robot:1}
 const profiles={
  catfolk:['Spotted','Smoke','Striped','Tufted','Snow'],
  goblin:['Hazel','Ash','Copper','Moss','Elder'],
  crowfolk:['Raven','Hooded','Pied','Bronze','Silver'],
  turtlefolk:['Pond','Sea','Sand','Moss','Jade'],
  lionfolk:['Gold','Bronze','Russet','Sand','Silver'],
  robot:['Brass','Steel','Copper','Enamel','Iron']
 }
 const faces=id=>profiles[id].flatMap(name=>['I','II','III'].map(n=>name+' '+n))
 function identity(actor){
  if(actor.sample)return actor
  const key=actor.shift+'-'+actor.slot
  const role=residents[key]
  if(!role)return {...actor,kind:'human'}
  return {...actor,kind:role[0],group:role[0],head:role[1]}
 }
 globalThis.CastSpecies={species,samples,identity,scale,faces,anatomy,house,coats,domesticColors,wildColors}
})()
