// Sample once per identity, in the closed-mouth three-quarter pose. Using
// a turning or speaking head as the reference causes skin to pulse in time
// with the mouth. All measurements are in the registered 64px head tile.
const clamp=x=>Math.max(0,Math.min(1,x))
const ramp=(x,a,b)=>clamp((x-a)/(b-a))
export function facePalette(head){
 const colors=[]
 for(let y=26;y<38;y++)for(let x=35;x<48;x++){
  const k=(y*head.width+x)*4
  const r=head.data[k],g=head.data[k+1],b=head.data[k+2]
  if(head.data[k+3]&&r-g>=18&&g-b>=7&&r>55&&r>b*1.4)colors.push([r,g,b])
 }
 // Ignore dark contours, lips and the brightest specular highlights.
 if(colors.length<12)throw Error('Mark a visible cheek before fitting this complexion')
 colors.sort((a,b)=>a[0]-b[0])
 const cheek=colors.slice(Math.floor(colors.length*.49),Math.ceil(colors.length*.78))
 return [0,1,2].map(c=>cheek.reduce((sum,p)=>sum+p[c],0)/cheek.length)
}

// Skin is a material in the source costume, separate from the cloth dye.
// Test the undyed texel. The neck continues below the socket into an open
// collar, including the shadowed area under a chin or a beard.
function nearHands(x,y,gesture,frontal){
 if(gesture===undefined)return true
 const a=Math.abs(x)
 if(y>=42&&a>14)return true
 if(gesture===0)return false
 if(gesture===1)return y>=30&&(x<20||!frontal)
 if(gesture===2||gesture===3)return y>=23&&(!frontal||a>=14)
 if(gesture===4)return y>=12&&y<48&&(x<14||!frontal)
 return y>=35
}
export function skinColor(palette,r,g,b,x,y,v,gesture,frontal){
 if(v>.59||r<=g||g<=b)return null
 const throat=Math.abs(x)<9&&y>=0&&y<=18
 if(!throat&&!nearHands(x,y,gesture,frontal))return null
 // The cream shirts have warm shadows too. Their saturation is lower
 // than the adjacent skin, even where both have similar brightness.
 const chroma=ramp((r-g)/r,.149,.195)*ramp((g-b)/r,.084,.123)
 const amount=throat?
  chroma*ramp(r,82,138):
  Math.max(ramp(r-g,32,52)*ramp(g-b,15,33),chroma*ramp(r,194,229))*
    ramp(r,72,144)*ramp(v,.59,.49)
 if(!amount)return null
 // Retain the value changes painted on fingers and tendons. Under the
 // jaw the source already contains a shadow. Keep the light continuous
 // across the join instead of applying a second cast shadow there.
 const light=(r*.38+g*.46+b*.16)/174
 // The costume's exposed neck peg sometimes has a bright painted rim.
 // Carry the light from the cheek over that rim before returning to
 // the painted chest shading. Keep some variation in the pixel clusters.
 const joint=throat ? ramp(y,11,6)*ramp(Math.abs(x),8,4) : 0
 const underJaw=.79+.007*y-.009*x+(light-1)*.11
 const value=throat ? joint*underJaw+(1-joint)*(.88+(light-1)*.51) : light
 const mix=(raw,c,gamma)=>raw+(palette[c]*value**gamma-raw)*amount
 return [mix(r,0,1),mix(g,1,1.13),mix(b,2,1.18)]
}
