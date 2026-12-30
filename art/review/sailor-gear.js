// Independent attachment for the hand furthest to screen right in the
// original drawing. Each pair is the grip center in a 272px pose. Costumes
// share the same landmarks across both dye/face assignments. The fingers
// sit in front of the handle, leaving the guard and pommel exposed.
;(() => {
 const sockets={
  seamen:[
   [[162,142],[162,131],[175,121],[162,131]],
   [[161,144],[164,130],[179,118],[163,131]],
   [[163,144],[161,133],[175,119],[162,133]],
   [[164,144],[163,133],[175,122],[160,133]],
   [[165,144],[159,130],[180,119],[160,130]],
   [[165,143],[164,131],[178,116],[161,129]]
  ],
  seawomen:[
   [[167,139],[160,128],[175,121],[160,127]],
   [[165,139],[158,130],[174,117],[160,126]],
   [[166,139],[158,130],[174,117],[160,126]]
  ]
 }
 const dwarfGrips=[
  [[185,175],[181,119],[185,121],[184,133]],
  [[185,173],[181,128],[185,121],[181,130]]
 ]
 const grips=p=>p.kind==='dwarf'?dwarfGrips[p.head]:sockets[p.type][p.index]
 const names=['Unarmed','Cutlass','Dagger']
 const angles=[49,29,14,24]
 const frames=[0,0,0,0,1,3,2,2,2,2,3,1]
 function draw(c,body,gear,person,weapon,tick){
  const frame=frames[tick%frames.length]
  const [x,y]=grips(person)[frame]
  c.save()
  c.imageSmoothingEnabled=false
  c.translate(-62,0)
  if(weapon&&gear.naturalWidth){
   c.save()
   c.translate(x,y)
   c.rotate(angles[frame]*Math.PI/180)
   c.drawImage(gear,(weapon-1)*128,0,128,128,-64,-96,128,128)
   c.restore()
  }
  if(body.naturalWidth)c.drawImage(body,frame*272,0,272,272,0,0,272,272)
  c.restore()
 }
 globalThis.SailorGear={draw,names,sockets,grips,frames,angles}
})()
