// From repository root, with Playwright available and the private preview running.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const {plates}=require('../Field/scene.json');
const root=process.env.HF_URL||'http://localhost:3000';
const snap=process.env.HF_SCREENSHOTS;
async function run() {
  const browser=await chromium.launch({
    executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']
  });
  const page=await browser.newPage({viewport:{width:1220,height:720}});
  page.setDefaultTimeout(120000);
  const errors=[];
  const trace=[];
  try{
    page.on('pageerror',e=>errors.push(e.message));
    page.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
    const screenshot=async name=>snap?await page.screenshot({path:snap+'/'+name+'.png'}):null;
    // Send one complete click in a single event-loop task. If two independent
    // browser commands cross a slow frame, holding the trigger fires a burst.
    const fireOnce=async()=>page.evaluate(()=>{
      const field=document.querySelector('#field');
      for(const type of ['mousedown','mouseup'])
        field.dispatchEvent(new MouseEvent(type,{button:0,bubbles:true,cancelable:true}));
      return {
        count:document.querySelector('#count').textContent,
        rounds:Number(document.querySelector('#ammo strong').textContent),
        time:document.querySelector('#timer').textContent
      };
    });
    await page.goto(root);
    await page.waitForSelector('#start:enabled',{timeout:120000});
    assert.equal(await page.innerText('#start'),'ENTRAR NO ARSENAL');
    await page.keyboard.press('Digit1');
    assert.equal(await page.innerText('#start'),'INICIAR TREINO');
    await screenshot('menu');
    await page.click('#start');
    await page.waitForSelector('#hud:visible');
    await page.keyboard.press('KeyH');
    await page.waitForSelector('#hud.tour',{state:'attached'});
    await page.keyboard.press('KeyH');
    await page.waitForSelector('#hud:not(.tour)',{state:'attached'});
    await screenshot('fps');
    // Fire, zoom and reload, then move and reset.
    trace.push(await fireOnce());
    await page.waitForFunction(()=>document.querySelector('#ammo strong').textContent==='11');
    await page.mouse.down({button:'right'});
    await page.waitForSelector('#cross.aim',{state:'attached'});
    await screenshot('scope');
    await page.mouse.up({button:'right'});
    await page.keyboard.press('KeyR');
    await page.waitForFunction(()=>document.querySelector('#ammo strong').textContent==='12');
    await page.keyboard.press('KeyF');
    await page.waitForFunction(()=>document.querySelector('#timer').textContent==='00:00.00');
    await page.keyboard.down('KeyW');
    await page.waitForFunction(()=>document.querySelector('#timer').textContent!=='00:00.00');
    await page.keyboard.up('KeyW');
    await page.keyboard.press('KeyF');
    await page.waitForFunction(()=>document.querySelector('#timer').textContent==='00:00.00');
    console.log('Ready, fired, aimed, reloaded, moved, reset');
    let yaw=-.048,pitch=.059;
    // Calculate mouse displacement only from world geometry. Never touch game state.
    for(const [i,[x,y,z]] of plates.entries()){
      const angle=Math.atan2(x,y),elevation=Math.atan2(z-1.64,Math.hypot(x,y));
      const dx=Math.round((angle-yaw)/.0022),dy=Math.round((pitch-elevation)/.0022);
      yaw+=.0022*dx; pitch-=.0022*dy;
      await page.evaluate(async ([movementX,movementY])=>{
        document.dispatchEvent(new MouseEvent('mousemove',{movementX,movementY}));
        // The renderer consumes camera input on the next animation frame.
        await new Promise(requestAnimationFrame);
      },[dx,dy]);
      // The hit marker lasts longer than the shot cooldown, even at high FPS.
      await page.waitForFunction(()=>!document.querySelector('#cross').classList.contains('hit'));
      const shot=await fireOnce();
      trace.push({plate:i+1,dx,dy,...shot});
      console.log('Plate',i+1,shot);
      assert.equal(shot.rounds,11-i);
      assert.equal(shot.count,'0'+(i+1)+' / 06');
    }
    assert.ok((await page.innerText('#brief')).includes('100%'));
    await screenshot('win');
    await page.click('#start');
    assert.equal(await page.innerText('#count'),'00 / 04');
    await page.keyboard.press('Escape');
    await page.waitForSelector('#intro:visible');
    await page.setViewportSize({width:390,height:844});
    await page.waitForFunction(()=>{
      const canvas=document.querySelector('#field');
      return innerWidth===390 && innerHeight===844 && canvas.height>canvas.width;
    });
    await screenshot('phone');
    await page.setViewportSize({width:1100,height:630});
    await page.click('#rain');
    assert.equal(await page.getAttribute('#rain','aria-pressed'),'true');
    await page.click('#tour');
    await page.waitForSelector('#hud.tour',{state:'attached'});
    await screenshot('rain');
    await page.keyboard.press('KeyC');
    assert.equal(await page.getAttribute('#rain','aria-pressed'),'false');
    await page.keyboard.press('KeyC');
    assert.equal(await page.getAttribute('#rain','aria-pressed'),'true');
    await page.keyboard.press('KeyL');
    assert.equal(await page.getAttribute('#rain','aria-pressed'),'false');
    await page.keyboard.press('Escape');
    await page.waitForSelector('#intro:visible');
    console.log('OK: rain, tour, C, daylight, pause');
    assert.deepEqual(errors,[]);
    console.log('OK: 6/6, win screen, restart, pause, resize, no WebGL or JS errors');
  }catch(error){
    const hud=await page.evaluate(()=>Object.fromEntries(
      ['start','brief','count','timer','pct','ammo','feedback'].map(id=>[id,document.getElementById(id)?.textContent])
    )).catch(()=>null);
    console.error('Playtest trace:',{trace,hud,errors});
    throw error;
  }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1});
