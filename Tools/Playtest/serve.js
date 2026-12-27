// Serve only the validation app and its shared source assets.
import {createServer} from 'node:http';
import {createReadStream,stat} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {resolve,extname} from 'node:path';
const cwd=fileURLToPath(new URL('.',import.meta.url));
const types={'.html':'text/html; charset=utf-8','.js':'text/javascript','.css':'text/css',
 '.json':'application/json','.wasm':'application/wasm','.woff2':'font/woff2','.wav':'audio/wav','.png':'image/png'};
createServer((req,res)=>{
  let path=new URL(req.url,'http://localhost').pathname;
  if(path==='/') path='/index.html';
  const assets=/^\/(Field\/((Meshes|Textures|Campus|Armory)\/[\w]+\.(hfm|png)|Campus\/areas\.json|Armory\/arms\.json|scene\.json)|Content\/AudioPCM\/\w+\.wav)$/.test(path);
  const local=/^\/(index\.html|[a-z]+\.(css|js|wasm)|node_modules\/(three\/build\/three\.(module|core)\.js|@fontsource\/[a-z-]+\/files\/[a-z0-9-]+\.woff2))$/.test(path);
  if(!assets && !local){res.writeHead(404);res.end();return}
  const file=resolve(cwd,assets?'../..':'.',path.slice(1));
  stat(file,(err,s)=>{
    if(err||!s.isFile()){res.writeHead(404);res.end();return}
    res.writeHead(200,{'Content-Type':types[extname(file)]||'application/octet-stream',
      'Content-Length':s.size,'Cache-Control': assets?'private, max-age=30':'no-cache'});
    createReadStream(file).pipe(res);
  });
}).listen(3000,'0.0.0.0',()=>console.log('Serra do Sino • http://localhost:3000'));
