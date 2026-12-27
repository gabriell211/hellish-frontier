// Visual regression route. Visit the same positions and lighting on every bake.
// HF_SCREENSHOTS=./captures CHROME_PATH=/path/to/chromium node Tests/walk.cjs
const {chromium} = require('playwright');
const {resolve} = require('node:path');
const {mkdirSync} = require('node:fs');
const route=[
  ['Campo',0,0,-.048,.059,true],
  ['Vila',0,0,-.048,.059],
  ['Fachada',-2.27,2.6,-.79,.04],
  ['Jardim',3.34,4.83,.88,.40],
  ['Pedras',.04,5.15,-.17,-.91],
  ['Picape',-2.34,6.59,-.441,-.178],
  ['Trincheira',-.32,9.64,-.04,-.402],
  ['Caixas',1.91,14.88,.38,-.34],
  ['Sacada',1.72,18.62,.924,.553],
  ['Beco',-1.71,22.28,-.764,.12],
  ['Igreja',-.94,27.99,.17,.416],
  ['Escada',.53,32.47,-.072,-.132],
  ['Entrada',.21,-1.34,Math.PI,.184],
  ['Retorno',1.79,30.2,Math.PI+.04,.062],
  ['Entardecer',0,0,-.048,.059,true,true]
];
async function main(){
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const width=+(process.env.HF_WIDTH||1280);
  const out=resolve(process.env.HF_SCREENSHOTS||'captures');
  mkdirSync(out,{recursive:true});
  const page=await browser.newPage({viewport:{width,height:Math.round(width*9/16)}});
  page.setDefaultTimeout(120000);
  const errors=[];
  page.on('pageerror',err=>errors.push(err.message));
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
  try{
    // Isolate the production renderer from pointer-lock and DOM overlays.
    await page.route('**/walk.html',r=>r.fulfill({status:200,contentType:'text/html',body:
      '<style>*{margin:0;overflow:hidden}canvas{width:100vw;height:100vh;display:block}</style><canvas id="field"></canvas><div id="intro"></div>'}));
    await page.goto((process.env.HF_URL||'http://localhost:3000')+'/walk.html');
    await page.evaluate(async ()=>{
      const {view}=await import('/view.js');
      window.world=await view(document.querySelector('canvas'),()=>{});
    });
    for(const [name,x,y,yaw,pitch,training=false,sunset=false] of route){
      if(process.argv.length>2&&!process.argv.slice(2).includes(name))continue;
      await page.evaluate(([x,y,yaw,pitch,training,sunset])=>{
        if(sunset!==Boolean(window.warm)){world.lighting();window.warm=sunset}
        if(training!==window.showPlates){
          world.training(training);
          world.showWeapon(training);
          window.showPlates=training;
        }
        world.frame({x,y,z:0,pitch,yaw,aim:0,bob:0,step:0,recoil:0,reload:0});
      },[x,y,yaw,pitch,training,sunset]);
      await page.screenshot({path:resolve(out,name+'.png')});
      console.log(name);
    }
    if(errors.length)throw Error(errors.join('\n'));
  }finally{await browser.close()}
}
main().catch(e=>{console.error(e);process.exitCode=1});
