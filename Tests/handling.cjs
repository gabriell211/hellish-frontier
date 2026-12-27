// CHROME_PATH=/usr/bin/chromium HF_URL=http://localhost:3000 node Tests/handling.cjs
const {chromium}=require('playwright');
const assert=require('node:assert/strict');

async function run(){
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const page=await browser.newPage({viewport:{width:540,height:334}});
  page.setDefaultTimeout(180000);
  const errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  page.on('console',m=>{
    if(m.type()==='error'||/WebGL.*(?:INVALID_|CONTEXT_LOST|OUT_OF_MEMORY)/i.test(m.text()))
      errors.push(m.text());
  });
  page.on('requestfailed',r=>errors.push(r.failure().errorText+' '+r.url()));
  page.on('response',r=>{if(r.status()>=400)errors.push(r.status()+' '+r.url())});
  try{
    // Track actual decoded buffers through a successful Web Audio start, not just downloads.
    await page.addInitScript(()=>{
      const paths=new WeakMap(),names=new WeakMap();
      const bytes=Response.prototype.arrayBuffer,decode=BaseAudioContext.prototype.decodeAudioData;
      const start=AudioBufferSourceNode.prototype.start;
      window.clipsPlayed=[];
      Response.prototype.arrayBuffer=async function(){
        const data=await bytes.call(this);
        paths.set(data,new URL(this.url,location.href).pathname.split('/').pop());
        return data;
      };
      BaseAudioContext.prototype.decodeAudioData=async function(data,...args){
        const buffer=await decode.call(this,data,...args);
        names.set(buffer,paths.get(data));
        return buffer;
      };
      AudioBufferSourceNode.prototype.start=function(...args){
        const result=start.apply(this,args);
        const name=names.get(this.buffer);
        if(name)clipsPlayed.push(name);
        return result;
      };
    });
    await page.goto(process.env.HF_URL||'http://localhost:3000/');
    await page.waitForSelector('#start:enabled');
    await page.keyboard.press('Digit1');
    assert.equal(await page.innerText('#start'),'INICIAR TREINO');
    assert.equal(await page.textContent('#stages button[aria-current=true] strong'),'Vila');
    await page.click('#start');
    await page.waitForSelector('#hud:visible');
    await page.waitForFunction(()=>clipsPlayed.includes('Brief0.wav'));

    // Remember even a short action if it ends between two Playwright polls.
    await page.evaluate(()=>{
      const hud=document.querySelector('#hud');
      window.actionsSeen=[];
      new MutationObserver(records=>{
        for(const name of [...records.map(r=>r.oldValue),hud.dataset.action]){
          if(name&&name!==actionsSeen.at(-1))actionsSeen.push(name);
        }
      }).observe(hud,{attributeFilter:['data-action'],attributeOldValue:true});
    });
    const gear=(gun,zoom,silenced=false)=>page.waitForFunction(([gun,zoom,silenced])=>{
      const text=document.querySelector('#gear').textContent.replace(',','.');
      const value=text.match(/(\d+(?:\.\d+)?)\s*×/);
      return text.includes(gun)&&(!zoom||Number(value?.[1])===zoom)&&/\bSIL\b/.test(text)===silenced;
    },[gun,zoom,silenced]);
    async function testZoom(gun,base){
      await gear(gun,base);
      await page.mouse.down({button:'right'});
      await page.waitForSelector('#cross.aim',{state:'attached'});
      await page.mouse.wheel(0,-100);
      await gear(gun,base+.5);
      await page.mouse.wheel(0,100);
      await gear(gun,base);
      await page.mouse.up({button:'right'});
      await page.waitForSelector('#cross.aim',{state:'detached'});
      console.log(gun,'zoom',base,base+.5,base);
    }
    async function action(key,name,wav){
      const before=await page.evaluate(()=>clipsPlayed.length);
      await page.keyboard.press(key);
      await page.waitForFunction(name=>actionsSeen.includes(name),name);
      await page.waitForFunction(name=>document.querySelector('#hud').dataset.action!==name,name);
      await page.waitForFunction(([index,file])=>clipsPlayed.slice(index).includes(file),[before,wav]);
      console.log(name,wav);
    }
    const rounds=n=>page.waitForFunction(n=>Number(document.querySelector('#ammo strong').textContent)===n,n);
    await testZoom('HF-07',2);
    await rounds(12);
    // A single event-loop turn avoids firing a burst on a slow software renderer.
    await page.evaluate(()=>{
      for(const type of ['mousedown','mouseup'])
        document.querySelector('#field').dispatchEvent(new MouseEvent(type,{bubbles:true,button:0}));
    });
    await rounds(11);
    await action('KeyR','reload','Reload07.wav');
    await rounds(12);
    await action('KeyB','attach','ThreadOn.wav');
    await gear('HF-07',2,true);
    await action('KeyB','detach','ThreadOff.wav');
    await gear('HF-07',2);
    await page.keyboard.press('KeyG');
    await gear('HF-09');
    await page.keyboard.press('KeyG');
    await testZoom('HF-12',4);
    assert.ok(await page.isVisible('#hud'));
    assert.deepEqual(errors,[]);
    console.log('OK: zoom, reload, suppressor, weapon switch and Web Audio');
  }catch(error){
    const trace=await page.evaluate(()=>({
      gear:document.querySelector('#gear')?.textContent,
      ammo:document.querySelector('#ammo strong')?.textContent,
      action:document.querySelector('#hud')?.dataset.action,
      actions:window.actionsSeen,clips:window.clipsPlayed
    })).catch(()=>null);
    console.error('Handling trace:',{trace,errors});
    throw error;
  }finally{await browser.close()}
}
run().catch(error=>{console.error(error);process.exitCode=1});
