// Run the shared simulation against real rendered meshes, including moving
// targets, opened doors, and ballistic rays. No mocked hit events.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const {resolve}=require('node:path');
const {mkdirSync}=require('node:fs');
async function run(){
  const b=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const width=Number(process.env.HF_WIDTH||640);
  const shot=process.env.HF_SCREENSHOTS;
  if(shot)mkdirSync(shot,{recursive:true});
  const page=await b.newPage({viewport:{width,height:Math.round(width*9/16)}});
  const errors=[];
  page.on('console',msg=>{if(msg.type()==='error')errors.push(msg.text());else console.log(msg.text())});
  page.on('pageerror',e=>errors.push(e.message));
  try{
    await page.route('**/campaign.html',r=>r.fulfill({contentType:'text/html',body:
      '<style>*{margin:0;overflow:hidden}canvas{width:100vw;height:100vh}</style><canvas></canvas><div id="intro"></div>'}));
    await page.goto((process.env.HF_URL||'http://localhost:3000')+'/campaign.html');
    await page.evaluate(async()=>{
      const {view}=await import('/view.js');
      const {training,career}=await import('/training.js');
      const [{core:c,read},w]=await Promise.all([training(),view(document.querySelector('canvas'),()=>{})]);
      const book=career(localStorage);
      const move=(t,x=0,y=0,run=0)=>{while(t>.0001){c.move(Math.min(.5,t),x,y,0,run);t-=.5}};
      function draw(params={}){
        const p={...read(),yaw:0,pitch:0,aim:0,step:0,bob:0,...params};
        w.frame(p,.035);return p;
      }
      function fire(i){
        if(!read().rounds){c.mag();move(1.51)}
        const p=read(),t=p.marks[i],d=Math.hypot(t.x-p.x,t.y-p.y),z=p.stage===5?1.32:t.z;
        const yaw=Math.atan2(t.x-p.x,t.y-p.y)-Math.atan2(c.drift(d),d);
        const pitch=Math.atan2(z-p.eye-p.z+c.drop(d),d);
        draw({yaw,pitch,aim:p.stage===4?1:0});
        if(!c.shoot())throw Error('cooldown '+JSON.stringify(p));
        const found=w.shoot(c);
        if(found!==i)throw Error('stage '+p.stage+' target '+i+' hit '+found+' '+JSON.stringify(p));
        c.contact(found);move(.5);
      }
      window.test={c,draw,w,read,book,move,fire,career};
    });
    for(let stage=0;stage<7;stage++){
      await page.evaluate(i=>{const {c,draw}=test;c.begin(i,0);draw()},stage);
      if(shot)await page.screenshot({path:resolve(shot,'Setor'+(stage+1)+'.png')});
      const result=await page.evaluate(i=>{
        const {read,c,w,fire,draw,book,move,career}=test;
        if(i===2){
          move(3/3.95,-1);move(5/3.95,0,1);
          draw();if(w.shoot(c)!==-1 || read().prompt!==1)throw Error('closed door');
          c.use();move(.6);move(3.3/3.95,0,1);
          if(read().y<8)throw Error('entry A');
          fire(0);fire(1);
          move(4.5/3.95,0,-1);move(6/3.95,1);move(1.2/3.95,0,1);
          c.use();move(.6);move(3.3/3.95,0,1);
          if(read().y<8)throw Error('entry B '+JSON.stringify(read()));
          fire(2);fire(3);
        }else if(i===3){
          move(.86,0,1,1);c.jump();move(1.24,0,1,1);c.use();move(1.68,0,1,1);
          c.slide();move(1.4,0,1,1);draw();
        }else if(i===6){
          for(let gun=0;gun<3;gun++){
            c.equip(gun,gun%2,gun===2);fire(gun);
          }
          return read().hits===3&&career(localStorage).complete===6;
        }else{
          if(i===4)c.equip(2,1,0);
          if(i===5)c.equip(0,0,0);
          for(let k=0;k<20&&!read().status;k++)fire(read().marks.findIndex(x=>x.alive));
        }
        const p=read();
        book.finish(p);
        console.log('Section '+i+' hits '+p.hits+'/'+p.goal+' score '+p.score+' medal '+p.medal);
        return p.status===1&&p.medal>0&&p.hits===p.goal;
      },stage);
      assert.ok(result,'section '+stage);
      assert.deepEqual(errors,[]);
    }
    console.log('OK: all six tests, saved results, workshop and three weapons.');
  }catch(e){console.error(errors.slice(0,2));throw e}finally{await b.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1});
