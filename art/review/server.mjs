import http from 'node:http';
import {readFileSync,writeFileSync,renameSync,existsSync} from 'node:fs';
import {render,renderResident,jobs,revisions,root} from './render.mjs';
import {workDyes} from './residents.mjs';
import {builds,headsByBody,compatible} from './tailoring.mjs';
import {slots,validDye,validPalette,paletteFor} from './regions.mjs';
import {neighbors} from './portraits.mjs';
const host='127.0.0.1',port=Number(process.env.REVIEW_PORT||4381);
const origin='http://'+host+':'+port;
const local=name=>new URL(name,import.meta.url);
const store=local('decisions.json');
const decisions=existsSync(store)?JSON.parse(readFileSync(store)):{};
const files={
  '/harbor':['text/html',local('harbor.html')],
  '/harbor.js':['text/javascript',local('harbor.js')],
  '/gnome-hair.js':['text/javascript',local('gnome-hair.js')],
  '/cast-species.js':['text/javascript',local('cast-species.js')],
  '/conversation.js':['text/javascript',local('conversation.js')],
  '/sailor-gear.js':['text/javascript',local('sailor-gear.js')],
  '/harbor-data.js':['text/javascript',local('harbor-data.js')],
  '/residents':['text/html',local('residents.html')],
  '/residents.js':['text/javascript',local('residents.js')],
  '/residents.css':['text/css',local('residents.css')],
  '/':['text/html',local('index.html')],'/style.css':['text/css',local('style.css')],
  '/review.js':['text/javascript',local('review.js')],'/cinzel.ttf':['font/ttf',new URL('Cinzel.ttf',root)],
  '/wharf.png':['image/png',new URL('LongWharf.png',root)]
};
const sprites=new Map();
const server=http.createServer(async(req,res)=>{
  const send=(status,data,type='text/plain')=>{
    res.writeHead(status,{'Content-Type':type,'Cache-Control':type==='image/png'?'private, max-age=3600':'no-store',
      'X-Content-Type-Options':'nosniff','Cross-Origin-Resource-Policy':'same-origin',
      'Content-Security-Policy':"default-src 'self'; object-src 'none'; frame-ancestors 'none'; style-src 'self' 'unsafe-inline'; img-src 'self' data:"});
    res.end(data);
  };
  try{
    if(req.headers.host!==host+':'+port||req.headers.origin&&req.headers.origin!==origin)return send(403,'Local use only');
    const {pathname:path,searchParams}=new URL(req.url,origin);
    if(req.method==='GET'){
      if(path==='/harbor'&&!existsSync(local('harbor-data.js')))
        return send(503,'From art/review run npm run study to build the cast book, then reload this page.');
      if(Object.hasOwn(files,path)){const [type,file]=files[path];return send(200,readFileSync(file),type);}
      const fit=path.match(/^\/quay\/(HeadFit-[a-z]+-(?:female|male)\.png)$/);
      if(fit){
        const file=local('../../Harbour/Saved/Agent/'+fit[1]);
        return existsSync(file)?send(200,readFileSync(file),'image/png'):send(404,'Run the Unreal head fit check first');
      }
      const cast=path.match(/^\/quay\/([a-z0-9-]+\.png)$/);
      if(cast){
        const file=local('harbor-v2/preview/'+cast[1]);
        return existsSync(file)?send(200,readFileSync(file),'image/png'):send(404,'Unknown atlas');
      }
      if(path==='/api/residents')return send(200,JSON.stringify(workDyes),'application/json');
      const citizen=path.match(/^\/resident\/(female|male)\/([0-3])\.png$/);
      if(citizen){
        const [,body,face]=citizen;
        const upper=searchParams.get('upper')??'natural',apron=searchParams.get('apron')??'natural';
        if(!validDye(upper)||!validDye(apron))return send(400,'Invalid workwear dye');
        const key=path+'/'+upper+'/'+apron;
        if(!sprites.has(key)){
          if(sprites.size>=180)sprites.delete(sprites.keys().next().value);
          sprites.set(key,renderResident(body,{face:+face,upper,apron}));
        }
        return send(200,sprites.get(key),'image/png');
      }
      if(path==='/api/review')return send(200,JSON.stringify({decisions,revisions,builds,headsByBody,slots,neighbors:neighbors.map(n=>n.name),reference:[]}),'application/json');
      const matches=path.match(/^\/art\/([a-z]+)\/(current|proposal|previous|unfitted|fit|classic|before|npc|trade)\/([0-3])\/(female|male)\.png$/);
      if(matches){
        const [,id,variant,head,body]=matches,job=jobs.find(j=>j.id===id);
        if(!job)return send(404,'Unknown class');
        if(!compatible(+head,body))return send(400,'Incompatible head and body');
        const build=searchParams.get('build')??'average';
        const color=Object.fromEntries(slots.map(s=>[s,searchParams.get(s)??(s==='upper'?searchParams.get('dye'):null)??'natural']));
        if(!builds.includes(build)||!validPalette(color))return send(400,'Invalid tailoring');
        const key=path+'/'+build+'/'+slots.map(s=>color[s]).join('/');
        if(!sprites.has(key)){
          if(sprites.size>=180)sprites.delete(sprites.keys().next().value);
          sprites.set(key,render(job,+head,body,variant,build,color));
        }
        return send(200,sprites.get(key),'image/png');
      }
    }
    if(path==='/api/review'&&req.method==='POST'&&req.headers.origin===origin&&req.headers['content-type']==='application/json'){
      let raw='';req.setEncoding('utf8');
      for await(const chunk of req){raw+=chunk;if(raw.length>12000)return send(413,'Too large');}
      const {id,status,notes,body,head,build='average',dye='natural',dyes={upper:dye}}=JSON.parse(raw);
      if(!revisions.includes(id)||!['pending','approved','revise'].includes(status)||typeof notes!=='string'||notes.length>2000||
          !builds.includes(build)||!validDye(dye)||!validPalette(dyes)||!compatible(head,body))return send(400,'Invalid decision');
      const entry={status,notes,head,body,build,dyes:paletteFor(dyes),updated:new Date().toISOString()};
      const tmp=local('decisions.json.tmp');
      writeFileSync(tmp,JSON.stringify({...decisions,[id]:entry},null,2)+'\n',{mode:0o600});
      renameSync(tmp,store);
      decisions[id]=entry;
      return send(200,JSON.stringify(entry),'application/json');
    }
    send(404,'Not found');
  }catch(error){console.error(error);send(500,'Could not load or save review.');}
});
server.listen(port,host,()=>console.log('Class art review on '+origin));
