// Walk through the actual thresholds and compare incoming fire in the open
// and behind cover. Use the real browser raycast, gun rig and WASM snapshots.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const {mkdirSync}=require('node:fs');
const {resolve}=require('node:path');

(async()=>{
  const width=Number(process.env.HF_WIDTH||550),out=process.env.HF_SCREENSHOTS;
  if(out)mkdirSync(out,{recursive:true});
  const b=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const page=await b.newPage({viewport:{width,height:Math.round(width*9/16)}});
  const errors=[];
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
  page.on('pageerror',e=>errors.push(e.message));
  page.on('response',r=>{if(r.status()>=400)errors.push(r.url())});
  const photo=async name=>{
    if(out)await page.screenshot({path:resolve(out,name+'.png'),timeout:90000});
    console.log(name);
  };
  try{
    await page.route('**/visit.html',r=>r.fulfill({contentType:'text/html',
      body:'<style>*{margin:0;overflow:hidden}canvas{width:100vw;height:100vh;display:block}</style><canvas></canvas><div id="intro"></div>'}));
    await page.goto((process.env.HF_URL||'http://localhost:3000')+'/visit.html');
    await page.evaluate(async()=>{
      const {training,origins}=await import('/training.js');
      const {view}=await import('/view.js');
      const [{core:c,read},w]=await Promise.all([training(),view(document.querySelector('canvas'),()=>{})]);
      for(const [i,[x,y]] of origins.entries())if(c.originX(i)!==x||c.originY(i)!==y)throw Error('origin '+i);
      const log={incoming:0,blocked:0,hit:0,points:[]};
      function move(t,x=0,y=0){
        while(t>.00001){
          const dt=Math.min(t,.1);
          c.move(dt,x,y,0,1);
          const p=read();
          if(p.incoming.length)w.resolveShots(c,p,(_,contact)=>{
            log.incoming++;
            if(contact)log.hit++;
          },(_,hit)=>{
            const {x,y,z}=hit.point;
            log.points.push([hit.object.name,x,y,-z]);
            // B2 can take the hit on its side or its north face.
            if(hit.object.name==='Arena'&&Math.abs(-z-16)<=.515&&Math.abs(x-5.4)<=1.21&&y<1.91)log.blocked++;
          });
          t-=dt;
        }
        return read();
      }
      function draw(yaw=0,pitch=0,aim=0){
        const p=read();
        w.frame({...p,yaw,pitch,aim,step:0,bob:0},.035);
        return p.stage;
      }
      const walk=(x,y)=>move(Math.hypot(x,y)/6.35,Math.sign(x),Math.sign(y));
      c.begin(7,0);
      c.equip(2,1,0);
      window.campus={c,w,read,walk,move,draw,log};
      draw(0,.11);
    });
    await photo('Praca');
    await page.evaluate(()=>{campus.walk(-10,0);campus.draw(-1.08,.07)});
    await photo('Avenida');
    const entry=await page.evaluate(()=>{
      const {walk,draw,read,c}=campus;
      walk(-10,0);walk(0,18);
      draw(-.63,-.08);
      c.shoot();
      return read();
    });
    assert.equal(entry.stage,6);
    await photo('Bancada');
    const yard=await page.evaluate(()=>{
      const {walk,read,draw}=campus;
      walk(0,8.1);draw(0,.03);return read();
    });
    assert.deepEqual([yard.stage,yard.gun,yard.optic,yard.rounds],[5,2,1,5]);
    await photo('Combate');
    const exposed=await page.evaluate(()=>{
      const {read,move,draw,log}=campus;
      for(let i=0;i<40&&read().health===100;i++)move(.1);
      const {health,marks:[m]}=read();
      draw(Math.atan2(m.x,m.y),-.026,.48);
      return {health,...log};
    });
    assert.ok(exposed.hit&&exposed.health<100,JSON.stringify(exposed));
    await photo('Rajada');
    assert.equal(await page.evaluate(()=>campus.walk(0,-1).health),100);
    const protectedSide=await page.evaluate(()=>{
      const {walk,c,w,read,move,draw,log}=campus;
      walk(0,1);
      const {x,y,eye,marks:[m]}=read();
      const d=Math.hypot(m.x-x,m.y-y);
      draw(Math.atan2(m.x-x,m.y-y),Math.atan2(1.32-eye,d));
      if(!c.shoot()||w.shoot(c)!==0)throw Error('gun could not engage first robot');
      c.contact(0);
      walk(0,15-y);walk(5.4,0);
      const before=log.blocked;
      move(7);
      draw(-.48,0);
      return {blocked:log.blocked-before,health:read().health,points:log.points};
    });
    assert.ok(protectedSide.blocked>0&&protectedSide.health===100,JSON.stringify(protectedSide));
    await photo('Protecao');
    const gear=await page.evaluate(()=>{
      const {w,read,c}=campus;
      const portraits=Object.values(w.portraits);
      c.begin(6,0);c.kit(15);
      const plate=w.strike({...read(),x:2.25,y:4},0,-.03);
      const miss=w.strike({...read(),x:2.25,y:1},0,-.03);
      c.begin(5,0);
      const p=read(),m=p.marks[0];
      const bot=w.strike({...p,x:m.x,y:m.y-1.6},0,-.18);
      return [new Set(portraits).size,plate.index,miss.index,bot.index];
    });
    assert.deepEqual(gear,[4,0,-1,0]);
    // Sample both hand poses and the WebGL blast, using live physics.
    const snapshots=await page.evaluate(()=>{
      const {w,c,move,draw}=campus;
      c.begin(5,0);
      if(!c.toss(0,0))throw Error('grenade unavailable');
      return [.18,.22,1.81].map(t=>{
        const p=move(t);
        draw(0,-.045);
        return [p.toss>0,p.fuse>0,p.blast>0,p.hits,p.shots];
      });
    });
    assert.deepEqual(snapshots,[[true,false,false,0,0],[true,true,false,0,0],[false,false,true,1,0]]);
    await photo('Granada');
    assert.deepEqual(errors,[]);
    console.log('OK connected plaza, bench and live combat',exposed,protectedSide);
  }catch(e){console.error(errors.slice(0,3));throw e}
  finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
