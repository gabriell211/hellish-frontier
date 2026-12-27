// Bake the selector pictures from actual cameras in the playable scene.
const {chromium}=require('playwright');
const {writeFileSync}=require('node:fs');
const {resolve}=require('node:path');
(async()=>{
  const b=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const page=await b.newPage({viewport:{width:480,height:270}});
  try{
    await page.route('**/cards.html',r=>r.fulfill({contentType:'text/html',body:'<style>*{margin:0;overflow:hidden}canvas{width:100vw;height:100vh}</style><canvas></canvas><div id="intro" hidden></div>'}));
    await page.goto((process.env.HF_URL||'http://localhost:3000')+'/cards.html');
    await page.evaluate(async()=>{
      const {view}=await import('/view.js');
      const {training}=await import('/training.js');
      window.w=await view(document.querySelector('canvas'),()=>{});
      window.game=await training();
    });
    const cameras=[
      [0,0,0,0,.135,0,1],[1,0,4,0,.03,0,0],[2,0,-1,0,.178,0,1],[3,0,.6,0,.012,0,0],
      [4,-4.3,31,0,.045,0,1],[5,.28,8.93,-.835,-.18,0,0],[6,-2.1,-.7,-.54,-.08,0,0]
    ];
    for(const pose of cameras){
      if(process.argv.length>2&&!process.argv.slice(2).includes(String(pose[0])))continue;
      await page.evaluate(([i,x,y,yaw,pitch,aim,light])=>{
        game.core.begin(i,0);
        w.sky(light);
        w.frame({...game.read(),tour:1,x,y,yaw,pitch,aim,bob:0,step:0});
      },pose);
      writeFileSync(resolve(__dirname,'..','Field','Textures','Preview'+pose[0]+'.png'),await page.screenshot());
      console.log('Preview',pose[0]);
    }
  }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
