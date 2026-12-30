// Register the approved fitting-room garments in the same collar space as
// the animated equipment sets. Portraits use the player's own head layers.
import {readFileSync,writeFileSync} from 'node:fs'
import {PNG} from 'pngjs'
import {saveSkinMap} from './garment-skin.mjs'
import {builds,measure,visible} from './tailoring.mjs'
import {materialId} from './regions.mjs'

export function packClassPortraits(out,jobs){
  for(const {id} of jobs){
    if(id==='cleric'||id==='paladin')continue // share the fighter cuts
    const sheet=PNG.sync.read(readFileSync(new URL('assets/fit-'+id+'.png',import.meta.url)))
    const dst=new PNG({width:1536,height:768})
    const zones=new PNG({width:1536,height:768})
    for(const sex of ['female','male'])for(const [i,build] of builds.entries()){
      const [,l,r,top,foot,collar]=measure(id,sex,build,()=>sheet)
      const scale=(foot-top)/260
      for(let y=0;y<260;y++)for(let x=0;x<384;x++){
        const u=Math.floor(collar+(x+.5-192)*scale)
        if(u<l||u>=r)continue
        const v=Math.floor(top+(y+.5)*scale),k=(sheet.width*v+u)*4
        const red=sheet.data[k],green=sheet.data[k+1],blue=sheet.data[k+2]
        if(!visible(id,red,green,blue,sheet.data[k+3]))continue
        const at=((y+60+(sex==='male'?384:0))*dst.width+i*384+x)*4
        dst.data.set([red,green,blue,255],at)
        const slot=materialId(id,i+(sex==='male'?4:0),red,green,blue,u,v)
        zones.data[at]=slot*48
        zones.data[at+3]=255
      }
    }
    saveSkinMap(out,id,dst)
    writeFileSync(new URL('dyes-'+id+'.png',out),PNG.sync.write(zones))
    writeFileSync(new URL('class-'+id+'.png',out),PNG.sync.write(dst))
  }
}
