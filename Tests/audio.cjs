// Observe actual browser decoding and playback without replacing the audio graph.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
(async()=>{
  const b=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const page=await b.newPage({viewport:{width:540,height:334}});
  page.setDefaultTimeout(150000);
  const errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  page.on('console',e=>{if(e.type()==='error')errors.push(e.text())});
  try{
    await page.addInitScript(()=>{
      const paths=new WeakMap(),names=new WeakMap();
      const bytes=Response.prototype.arrayBuffer,decode=BaseAudioContext.prototype.decodeAudioData;
      const start=AudioBufferSourceNode.prototype.start;
      window.clipsPlayed=[];
      Response.prototype.arrayBuffer=async function(){
        const data=await bytes.call(this);
        paths.set(data,this.url.split('/').pop());return data;
      };
      BaseAudioContext.prototype.decodeAudioData=async function(data,...args){
        const decoded=await decode.call(this,data,...args);
        names.set(decoded,paths.get(data));return decoded;
      };
      AudioBufferSourceNode.prototype.start=function(...args){
        const path=names.get(this.buffer);
        if(path)clipsPlayed.push(path);
        return start.apply(this,args);
      };
    });
    await page.goto(process.env.HF_URL||'http://localhost:3000/');
    await page.waitForSelector('#start:enabled');
    await page.keyboard.press('Digit7');
    await page.click('#start');
    const wait=async path=>{
      await page.waitForFunction(name=>clipsPlayed.includes(name+'.wav'),path);
      console.log('Heard',path);
    };
    await wait('Brief6');
    for(const gun of ['Shot07','Shot09','Shot12']){
      await page.evaluate(()=>{
        for(const type of ['mousedown','mouseup'])
          document.getElementById('field').dispatchEvent(new MouseEvent(type,{bubbles:true,button:0}));
      });
      await wait(gun);
      await page.keyboard.press('KeyG');
      await page.waitForTimeout(550);
    }
    await page.keyboard.down('KeyA');
    await wait('StepStone2');await wait('StepStone1');
    await page.keyboard.up('KeyA');
    await page.keyboard.press('KeyD');
    await page.keyboard.press('Digit4');
    await page.keyboard.down('KeyW');
    await page.keyboard.press('ControlLeft');
    await wait('Slide');
    await page.keyboard.up('KeyW');
    // The same point on the street should go from dry stone to a wet
    // splash. Switch weather in the pause menu for the full rain intensity.
    await page.keyboard.press('Digit1');
    await wait('Brief0');
    await page.evaluate(async()=>{
      document.dispatchEvent(new MouseEvent('mousemove',{movementX:22,movementY:485}));
      await new Promise(requestAnimationFrame);
    });
    const tap=()=>page.evaluate(()=>{
      for(const type of ['mousedown','mouseup'])
        document.getElementById('field').dispatchEvent(new MouseEvent(type,{bubbles:true,button:0}));
    });
    await tap();await wait('ImpactStone');
    await page.keyboard.press('Escape');
    await page.waitForSelector('#intro:visible');
    await page.click('#rain');
    await page.click('#start');
    await wait('RainEaves');await wait('RainLeaves');
    await page.waitForFunction(()=>!document.querySelector('#cross').classList.contains('hit'));
    await page.evaluate(async()=>{
      const t=performance.now();
      while(performance.now()-t<430)await new Promise(requestAnimationFrame);
      await new Promise(requestAnimationFrame);
    });
    await tap();await wait('ImpactWater');
    await page.keyboard.press('Digit1');
    // Aim low on the tread so that the sinking bumper won't intercept
    // the second shot from the entrance. It mustn't start another leak.
    const aim=([x,y])=>page.evaluate(async ([movementX,movementY])=>{
      document.dispatchEvent(new MouseEvent('mousemove',{movementX,movementY}));
      for(let frame=0;frame<3;frame++)await new Promise(requestAnimationFrame);
    },[x,y]);
    await aim([-130,38]);await tap();await wait('GlassBreak');
    await page.waitForTimeout(350);
    await aim([41,62]);await tap();await wait('TireLeak');
    await page.waitForTimeout(420);
    await aim([0,0]);await tap();await wait('ImpactRubber');
    assert.equal(await page.evaluate(()=>clipsPlayed.filter(s=>s==='TireLeak.wav').length),1);
    await page.keyboard.press('Escape');
    assert.deepEqual(errors,[]);
    console.log('OK: Web Audio sources started:',await page.evaluate(()=>clipsPlayed));
  }catch(e){
    console.error(errors,await page.evaluate(()=>clipsPlayed));throw e;
  }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
