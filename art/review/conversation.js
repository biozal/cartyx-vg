// A beat is 125 ms. Hand strokes, speech openings and listener feedback
// have independent rhythms. Keep the floor through a held gesture, then
// release the hands and direct the last glance at the next speaker.
;(() => {
const speaking=['Explain','Ask','Reassure','Emphasize']
const listening=['Nod','Hand at belt','Consider','Double nod']
const scripts=[
 // [speaker, gesture, duration, first listener, second listener]
 [[1,0,30,0,2],[2,1,19,1,3],[0,2,23,2,0],[1,3,21,1,0],[0,0,28,3,2],[2,2,20,0,1]],
 [[0,1,17,1,2],[2,3,21,2,0],[0,3,16,3,1],[1,2,24,0,2],[2,1,18,1,0],[1,0,27,2,3]],
 [[2,0,33,2,3],[1,2,19,0,1],[2,3,23,1,2],[0,1,20,3,0],[1,0,31,1,3],[0,2,21,0,2]]
]
// Shoulder to belt, open palm, both palms, hand to heart, clasped hands.
const arms=[
 '001122222211222222211000',
 '000112233333333322110000',
 '000114444444411222110000',
 '001122211114441122211000'
]
const voice=[
 '001101001110011010011000',
 '001001110011000111001000',
 '000110010011001011010000',
 '011001100001110011001000'
]
const beat=(text,n)=>parseInt(text[Math.floor(Math.min(.999,n)*text.length)],16)
const bump=(n,mid,width)=>Math.max(0,1-Math.abs(n-mid)/width)
function pose(talk,variant,frame,duration,delay=0){
 const t=frame/duration
 let hands=0,head=0
 if(talk){
  hands=beat(arms[variant],t)
  head=beat(voice[variant],t)
 }else{
  // A listener's mouth stays shut. Only a nod reaches the lowered eyes.
  const u=t-delay
  if(variant===0||variant===3){
   const nod=variant===0?bump(u,.58,.14):Math.max(bump(u,.36,.105),bump(u,.61,.1))
   head=nod>.59?3:0
  }else if(variant===1){
   const lean=Math.max(0,Math.min(1,(u-.12)*5,(.86-u)*6))
   hands=lean>.5?1:0
  }else{
   hands=beat('000115555555555555511000',t)
  }
 }
 return {talk,variant,hands,head,role:(talk?'Talking':'Listening'),name:(talk?speaking:listening)[variant]}
}
function lineAt(tick,lines){
 const period=lines.reduce((n,v)=>n+v[2],0)
 let f=tick%period,turn=0
 while(f>=lines[turn][2])f-=lines[turn++][2]
 return {lines,f,turn}
}
function group(tick,script=0){
 const {lines,f,turn}=lineAt(tick,scripts[script])
 const [who,v,d,a,b]=lines[turn],next=lines[(turn+1)%lines.length][0]
 const last=lines[(turn+lines.length-1)%lines.length][0]
 const people=[0,1,2].map((i)=>{
  const talk=i===who,first=i===(who+1)%3
  const p=pose(talk,talk?v:first?a:b,f,d,first?-.045:.065)
  // A speaker includes both partners before returning to the addressee.
  // Anticipating a reply, the third person follows their gaze a beat early.
  let target=who,turning=false
  if(talk){
   const other=3-i-next
   const split=Math.round(d*(last===next?.31:.58))
   if(last===next&&f<split)target=last
   else if(f<(last===next?d-6:split))target=other
   else target=next
   turning=(last===next&&f===d-6)||f===split
  }else if(i!==next&&f>=d-2){
   target=next
   turning=f===d-2&&i===1
  }
  // The middle participant turns via the frontal drawing. Participants
  // at either edge use a profile to look across the full group.
  p.faceLeft=target<i
  if(i===1&&turning)p.head=2
  if(i!==1&&target!==1&&((!talk&&p.head===0)||(talk&&f>=d-2)))p.head=4
  return {...p,target}
 })
 return {people,who,next,remaining:d-f,turn}
}
function draw(c,image,p,x,y,left=false,joint=[96,88]){
 if(!image.naturalWidth)return
 c.save()
 c.translate(x,y)
 if(left)c.scale(-1,1)
 c.drawImage(image,p.hands%3*192,Math.floor(p.hands/3)*240,192,240,-96,-228,192,240)
 c.translate(joint[0]-96,joint[1]-88)
 if(left!==!!p.faceLeft)c.scale(-1,1)
 // Mirror about the shared nape. Only the drawing changes during a turn.
 c.drawImage(image,p.head*64,480,64,64,-32,-185,64,64)
 c.restore()
}

// Scale follows the Boston party slots in PartnerStreet.cpp. Keep the
// player's gaze at the correct height through the entire reply.
const companions=[
 {id:'guide',name:'Adam Paquette',scale:1.06},
 {id:'sandra',name:'Sandra',scale:.77},
 {id:'joey',name:'Joey',scale:.65}
]
const reactions=['Nod','Lean in','Consider','Acknowledge']
// Pose numbers in the original 4x4 sheet, written in hexadecimal. Slow
// hands hold through several syllables. Every turn begins and ends at rest.
const gestures={
 guide: ['00114455555555441100','00eeee2222222233ee00','00114477777777441100','00eee666666622223300'],
 sandra:['00144455555555223300','00eee22222222233ee00','00114477777777441100','00145566666665554100'],
 joey:  ['00114466666666552200','00ee2222222555523300','00117777777744111100','00114444555566664100'],
 ranger:['00114455555555441100','00eee666666622223300','00114477777777441100','001122222233eeee3300']
}
const replies=[
 '0000888888aaaabbbb00','00088999999999988800',
 '000ccccdddddddcccc00','000088899988bbbbbb00'
]
const closed={1:16,2:17,4:18,5:19,6:20,7:21,14:22}
function dialoguePose(id,talk,variant,frame,duration){
 const t=frame/duration
 const track=gestures[id==='ranger-low'?'ranger':id]
 const key=beat((talk?track:replies)[variant],t)
 const open=talk&&key in closed&&!!beat(voice[variant],t)
 const tile=open?key:(closed[key]??key)
 return {id,talk,variant,tile,open,role:talk?'Talking':'Listening',name:(talk?speaking:reactions)[variant]}
}
// [speaker gesture, listener reaction, beats]. The companion speaks first.
// Each side gets all four gestures and all four reactions in one loop.
const exchanges=[
 [[0,1,30],[1,0,19],[3,2,23],[2,1,25],[1,0,21],[0,2,29],[2,3,24],[3,3,20]],
 [[1,3,17],[0,0,21],[0,1,20],[3,2,16],[3,0,18],[1,3,17],[2,2,20],[2,1,19]],
 [[2,0,33],[3,2,28],[1,2,24],[0,1,32],[0,3,31],[2,3,27],[3,1,25],[1,0,23]]
]
function pair(tick,script,companion){
 const {lines,f,turn}=lineAt(tick,exchanges[script])
 const [v,reaction,d]=lines[turn],who=(turn+1)%2
 const player=companion.id==='guide'?'ranger':'ranger-low'
 const people=[player,companion.id].map((id,i)=>{
  const talk=i===who
  const pose=dialoguePose(id,talk,talk?v:reaction,f,d)
  return {...pose,label:i?companion.name:'Player · Ranger',scale:i?companion.scale:1}
 })
 return {people,who,next:1-who,remaining:d-f,turn}
}
function drawDialogue(c,image,p,x,y,left,scale=1){
 if(!image.naturalWidth)return
 c.save()
 c.imageSmoothingEnabled=false
 c.translate(x,y)
 c.scale(left?-scale:scale,scale)
 c.drawImage(image,p.tile%4*272,Math.floor(p.tile/4)*272,272,272,-136,-228,272,272)
 c.restore()
}
globalThis.HarborTalk={speaking,listening,scripts,pose,group,draw,companions,reactions,dialoguePose,exchanges,pair,drawDialogue}
})()
