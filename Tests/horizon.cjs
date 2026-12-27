// Compare the same dusk views in two builds by changing HF_URL and HF_SCREENSHOTS.
// HF_WIDTH=1120 HF_SCREENSHOTS=./sky-before node Tests/horizon.cjs Serra Sol Topo
const {chromium}=require('playwright');
const {mkdirSync}=require('node:fs');
const {resolve}=require('node:path');

// Village coordinates in metres, yaw and pitch in radians. No weapon or targets.
const views=[
  ['Serra',0,0,.08,.53],
  ['Crista',1.95,2.8,.18,.45],
  ['Vale',1.2,6.4,.17,.46],
  ['Palmas',-.3,9.4,.09,.38],
  ['Sol',0,0,-.204,.393],
  ['Torre',.1,17.8,.14,.51],
  ['Rua',0,0,-.048,.059],
  ['Topo',0,0,0,Math.PI/2],
  ['Esquerda',0,0,-Math.PI/2,.73],
  ['Direita',0,0,Math.PI/2,.73],
  ['Tras',0,0,Math.PI,.48],
  ['Retorno',1.79,30.2,Math.PI+.04,.36]
];

async function main(){
  const names=process.argv.slice(2);
  const route=names.length?names.map(name=>{
    const found=views.find(v=>v[0]===name);
    if(!found)throw Error('Unknown view '+name+'. Choose from '+views.map(v=>v[0]).join(', '));
    return found;
  }):views;
  const width=Number(process.env.HF_WIDTH||1120);
  const url=new URL('/horizon.html',process.env.HF_URL||'http://localhost:3000');
  const out=resolve(process.env.HF_SCREENSHOTS||'captures');
  mkdirSync(out,{recursive:true});
  const browser=await chromium.launch({
    executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']
  });
  try{
    const page=await browser.newPage({viewport:{width,height:Number(process.env.HF_HEIGHT||Math.round(width*9/16))}});
    page.setDefaultTimeout(120000);
    const errors=[];
    page.on('pageerror',e=>errors.push(e.message));
    page.on('console',msg=>{if(msg.type()==='error')errors.push(msg.text())});
    // Supply only the DOM shell. All scene data, shaders and drawing code come from HF_URL.
    await page.route(url.href,r=>r.fulfill({contentType:'text/html',body:
      '<style>*{margin:0;overflow:hidden}canvas{width:100vw;height:100vh;display:block}</style><canvas id="field"></canvas><div id="intro"></div>'}));
    await page.goto(url.href);
    await page.evaluate(async()=>{
      const {view}=await import('/view.js');
      const world=await view(document.querySelector('#field'),()=>{});
      world.training(false);
      world.showWeapon(false);
      world.sky(1);
      window.drawView=([,x,y,yaw,pitch])=>world.frame({
        x,y,z:0,eye:1.64,yaw,pitch,aim:0,recoil:0,reload:0,bob:0,step:0
      },0);
    });
    for(const view of route){
      await page.evaluate(v=>window.drawView(v),view);
      const path=resolve(out,view[0]+'.png');
      await page.screenshot({path});
      if(errors.length)throw Error(errors.join('\n'));
      console.log(path);
    }
  }finally{await browser.close()}
}

main().catch(err=>{console.error(err);process.exitCode=1});
