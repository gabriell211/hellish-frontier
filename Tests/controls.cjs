// Test the DOM, Playwright input stack, real WASM and Web Audio. Only the drawing module is stubbed.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const root=process.env.HF_URL||'http://localhost:3000';
const errors=[],warnings=[];
const stub=`export async function view(){
 return {frame(p){window.drawn=p},climateState(){return {rain:0}},resize(){},location(){},
         setRain(){},sky(){},shoot(){return -1},
         strike(){window.strikes=(window.strikes||0)+1;return {index:-1,distance:0}},
         resolveShots(core,p,report){p.incoming.forEach((event,i)=>{
           core.resolveEnemy(i,1);report(event,event.onTarget);
         })}};
}`;
async function create(browser,mobile=false){
 const page=await browser.newPage({isMobile:mobile,hasTouch:mobile,viewport:mobile?{width:390,height:844}:{width:1024,height:600}});
 page.setDefaultTimeout(6500);
 page.on('pageerror',e=>errors.push(e.message));
 page.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
 page.on('response',r=>{if(r.status()>=400)errors.push(r.status()+' '+r.url())});
 await page.route('**/view.js',r=>r.fulfill({contentType:'text/javascript',body:stub}));
 await page.addInitScript(()=>{
   const array=Response.prototype.arrayBuffer,decode=BaseAudioContext.prototype.decodeAudioData;
   const start=AudioBufferSourceNode.prototype.start,stop=AudioBufferSourceNode.prototype.stop;
   const map=new WeakMap();
   window.clips=[];
   Response.prototype.arrayBuffer=async function(){
     const data=await array.call(this);map.set(data,this.url.split('/').pop().split('.')[0]);return data;
   };
   BaseAudioContext.prototype.decodeAudioData=async function(data,...rest){
     const buffer=await decode.call(this,data,...rest);map.set(buffer,map.get(data));return buffer;
   };
   AudioBufferSourceNode.prototype.start=function(...args){
     const result=start.apply(this,args);
     if(map.has(this.buffer))clips.push({name:map.get(this.buffer),offset:args[1]||0,duration:this.buffer.duration});
     return result;
   };
   AudioBufferSourceNode.prototype.stop=function(...args){
     const result=stop.apply(this,args);
     if(map.has(this.buffer))clips.push({name:'-'+map.get(this.buffer)});
     return result;
   };
 });
 await page.goto(root);
 await page.waitForSelector('#start:enabled');
 if(mobile)await page.tap('#start');else await page.click('#start');
 await page.waitForFunction(()=>clips.some(x=>x.name==='Brief6'));
 return page;
}
const read=p=>p.evaluate(()=>{
 const $=id=>document.getElementById(id);
 const {gun,optic,quiet,seconds,aim,shots,zoom,attach,reload}=drawn;
 return {gun,optic,quiet,seconds,aim,shots,zoom,attach,reload,
         action:$('hud').dataset.action,gear:$('gear').textContent,ammo:Number($('ammo').querySelector('strong').textContent),
         labels:$('handling').textContent,clips:clips.filter(x=>/^-?(Shot|Thread|Reload)/.test(x.name))};
});
async function desktop(b){
 const p=await create(b);
 const key=code=>p.keyboard.press(code);
 const fire=()=>p.mouse.click(490,290);
 const wait=name=>p.waitForFunction(n=>document.getElementById('hud').dataset.action===n,name);
 async function blocked(name,expectedAmmo,expectedQuiet,clip,shouldPause){
   const before=await read(p);
   await key(name==='reload'?'KeyR':'KeyB');await wait(name);
   await p.mouse.down({button:'right'});await p.mouse.wheel(0,-100);
   await p.mouse.down();
   for(const code of ['KeyB','KeyR','KeyG','KeyV'])await key(code);
   await p.waitForTimeout(155);
   const busy=await read(p);
   assert.equal(busy.action,name);assert.ok(busy.labels);
   for(const k of ['gear','gun','optic','shots','quiet','ammo'])assert.equal(busy[k],before[k],name+' changed '+k);
   assert.ok(busy.aim<.1);
   const newClips=busy.clips.slice(before.clips.length);
   assert.deepEqual(newClips.map(x=>x.name),[clip]);
   assert.ok(newClips[0].offset<.02);
   await p.mouse.up({button:'right'});
   if(shouldPause){
     await p.mouse.up();
     await key('Escape');
     await p.waitForSelector('#intro:visible');
     assert.equal(await p.locator('#settings > button:disabled').count(),3);
     const paused=await read(p);
     assert.equal(paused.clips.at(-1).name,'-'+clip);
     for(const code of ['KeyB','KeyG','KeyV','KeyR'])await key(code);
     await p.waitForTimeout(240);assert.deepEqual(await read(p),paused);
     await p.click('#start');await p.waitForSelector('#hud:visible');
     await p.waitForFunction(n=>clips.at(-1).name===n,clip);
     const resumed=await read(p);
     const delta=resumed.clips.at(-1).offset-(newClips[0].duration-(paused.reload||paused.attach));
     assert.ok(delta>=-.001&&delta<=.18,'bad resume offset '+delta);
     console.log('pause/resume',clip,'offset',resumed.clips.at(-1).offset.toFixed(3));
   }
   await wait('');await p.waitForTimeout(50);await p.mouse.up();
   const after=await read(p);
   assert.equal(after.ammo,expectedAmmo);assert.equal(after.quiet,expectedQuiet);
   assert.equal(after.shots,before.shots,'held fire queued from busy');
   assert.equal(after.gun,before.gun);assert.equal(after.optic,before.optic);
   assert.equal(after.labels,'');
   assert.deepEqual(after.clips.slice(before.clips.length).map(x=>x.name),[clip,'-'+clip,...(shouldPause?[clip,'-'+clip]:[])]);
   console.log('OK',name,after.gear,after.ammo);
 }
 try{
   await key('KeyR');assert.equal((await read(p)).action,'');
   for(const [code,cap] of [['07',12],['09',24],['12',6]]){
     if(code!=='07')await key('KeyG');
     const current=await read(p);
     if(/\d+[.,]\d{4}/.test(current.gear))warnings.push('Unrounded zoom: '+current.gear);
     assert.equal(current.ammo,cap);
     await fire();await p.waitForFunction(n=>drawn.rounds===n,cap-1);
     assert.equal((await read(p)).clips.at(-1).name,'Shot'+code);
     await blocked('reload',cap,0,'Reload'+code,code==='07');
     if(code==='07'){
       await fire();await p.waitForFunction(()=>drawn.rounds===11);
       await blocked('attach',11,1,'ThreadOn',true);
       await blocked('detach',11,0,'ThreadOff',false);
     }
   }
   await p.mouse.wheel(0,-100);await p.waitForTimeout(80);
   assert.equal((await read(p)).zoom,4);
   await key('KeyB');await wait('attach');await key('KeyF');await wait('');
   await p.waitForTimeout(1200);
   assert.equal((await read(p)).quiet,0);
   assert.equal((await read(p)).clips.at(-1).name,'-ThreadOn');
   console.log('OK restart interrupted attachment');
 }catch(e){console.error(await read(p).catch(()=>null));throw e}
 finally{await p.close()}
}
async function walk(b){
  const p=await create(b);
  const go=async(key,check)=>{
    await p.keyboard.down(key);
    try{await p.waitForFunction(check)}finally{await p.keyboard.up(key)}
  };
  try{
    await p.keyboard.press('KeyI');
    await p.waitForSelector('#rack:visible');
    await p.click('#rackKit button:nth-child(2)');
    await p.click('#ready');
    await p.waitForFunction(()=>drawn.kit===13);
    await p.keyboard.press('KeyQ');
    assert.equal(await p.evaluate(()=>drawn.slash),0);
    await p.reload();
    await p.waitForSelector('#start:enabled');
    assert.equal(await p.getAttribute('#kit button:nth-child(2)','aria-pressed'),'false');
    await p.click('#kit button:nth-child(2)');
    await p.click('#start');
    await p.waitForFunction(()=>drawn.kit===15&&clips.some(c=>c.name==='Brief6'));
    await p.keyboard.press('KeyQ');
    await p.waitForFunction(()=>drawn.slash>0);
    await p.waitForFunction(()=>drawn.slash===0);
    assert.equal(await p.evaluate(()=>window.strikes),1);
    assert.ok(await p.evaluate(()=>clips.some(c=>c.name==='KnifeSwing')));
    assert.equal(await p.evaluate(()=>drawn.shots),0);
    // Reach the real counter prompt, switch rifle, walk through the gate,
    // take a burst and retreat. Do not use sector shortcuts for this path.
    await go('KeyA',()=>drawn.x< -2.8);
    await go('KeyW',()=>drawn.prompt===6);
    await p.keyboard.press('KeyE');
    await p.waitForSelector('#rack:visible');
    await p.click('#options button:last-child');
    await p.click('#ready');
    await p.waitForFunction(()=>drawn.gun===2&&!document.querySelector('#hud').hidden);
    await go('KeyD',()=>drawn.x>=-.1);
    await go('KeyW',()=>drawn.stage===5&&drawn.y>.6);
    await p.waitForFunction(()=>drawn.armor<50&&clips.some(c=>c.name==='Shot07'));
    assert.equal(await p.evaluate(()=>drawn.health),100);
    assert.equal(await p.evaluate(()=>drawn.kit),15);
    assert.ok(await p.evaluate(()=>clips.some(c=>c.name==='ArmorHit')));
    await p.waitForFunction(()=>drawn.health<100);
    await p.keyboard.press('KeyX');
    await p.waitForFunction(()=>drawn.heal>0&&!drawn.meds);
    assert.ok(await p.evaluate(()=>clips.some(c=>c.name==='Medkit')));
    await p.waitForFunction(()=>drawn.heal===0);
    assert.equal(await p.evaluate(()=>drawn.meds),0);
    assert.equal((await read(p)).gun,2);
    await go('KeyS',()=>drawn.stage===6);
    assert.equal(await p.evaluate(()=>drawn.health),100);
    await go('KeyS',()=>drawn.stage===7);
    await p.keyboard.press('KeyM');
    await p.waitForSelector('#atlas:visible');
    assert.equal(await p.innerText('#here'),'Você está aqui / Praça');
    await p.click('#destinations button:first-child');
    await p.waitForFunction(()=>drawn.stage===0&&!document.querySelector('#hud').hidden);
    assert.equal((await read(p)).gun,2);
    console.log('OK workbench, combat sounds, recovery, walking between gates and map');
  }finally{await p.close()}
}
async function grenade(b){
  for(const mobile of [false,true]){
    const p=await create(b,mobile);
    const press=async()=>mobile?p.tap('#toss'):p.keyboard.press('KeyT');
    try{
      await press();
      await p.waitForSelector('#utility:visible');
      assert.equal(await p.evaluate(()=>drawn.grenades),1);
      await p.keyboard.press('KeyK');
      await p.waitForFunction(()=>drawn.kit===7);
      assert.ok(!await p.isVisible('#toss'));
      await p.keyboard.press('KeyK');
      await p.keyboard.press('Digit6');
      await p.waitForFunction(()=>drawn.stage===5&&drawn.grenades===1);
      await press();
      await p.waitForFunction(()=>drawn.toss>0);
      assert.equal(await p.innerText('#nadeCount'),'0');
      await p.waitForFunction(()=>drawn.fuse>0);
      await p.waitForFunction(()=>drawn.blast>0);
      await press();
      const end=await p.evaluate(()=>({
        sounds:clips.map(c=>c.name).filter(n=>n.startsWith('Grenade')),
        hits:drawn.hits,shots:drawn.shots,grenades:drawn.grenades
      }));
      assert.ok(end.sounds.includes('GrenadeBounce'));
      assert.deepEqual(end.sounds.filter(n=>n!=='GrenadeBounce'),['GrenadeThrow','GrenadeBlast']);
      assert.deepEqual([end.hits,end.shots,end.grenades],[1,0,0]);
      await p.keyboard.press('KeyF');
      await p.waitForFunction(()=>drawn.grenades===1&&!drawn.blast&&!drawn.fuse);
      console.log('OK grenade selection, throw, audio, reset',mobile?'touch':'keyboard');
    }finally{await p.close()}
  }
}
async function touch(b){
 const p=await create(b,true);
 const tap=id=>p.tap('#'+id);
 const gear=n=>p.waitForFunction(n=>Math.abs(drawn.zoom-n)<.001,n);
 async function layout(label){
   for(const [width,height] of [[320,568],[360,640],[390,844],[568,320],[640,360],[844,390]]){
     await p.setViewportSize({width,height});
     const issues=await p.evaluate(()=>{
       const list=['ammo','controls','sectorInfo','radio','actions','pause','joy','interact','quickKit'];
       const rect=id=>document.getElementById(id).getBoundingClientRect();
       const problems=[];
       for(let i=0;i<list.length;i++){
         const a=rect(list[i]);
         for(const id of list.slice(i+1)){
           const b=rect(id),x=Math.min(a.right,b.right)-Math.max(a.left,b.left),y=Math.min(a.bottom,b.bottom)-Math.max(a.top,b.top);
           if(x>0&&y>0)problems.push([list[i],id,x.toFixed(1),y.toFixed(1)]);
         }
       }
       return problems;
     });
     if(issues.length)warnings.push([label,width,height,issues]);
   }
   await p.setViewportSize({width:390,height:844});
 }
 try{
  await tap('slash');
  await p.waitForFunction(()=>drawn.slash>0);
  await p.waitForFunction(()=>drawn.slash===0);
  await tap('heal');
  await p.waitForSelector('#utility:visible');
  assert.equal(await p.evaluate(()=>drawn.meds),1);
  for(const [code,base] of [['07',2],['09',1.45],['12',4]]){
    if(code!=='07')await tap('swap');
    await gear(base);assert.ok((await read(p)).gear.includes(code));
    assert.equal(await p.isVisible('#closer'),false);
    await tap('zoom');await p.waitForFunction(()=>drawn.aim>.7);
    await layout('aim'+code);
    if(code!=='09'){
      await tap('closer');await gear(base+.5);await tap('farther');await gear(base);
    }else{
      assert.equal(await p.isVisible('#closer'),false);assert.equal(await p.isVisible('#farther'),false);
    }
    await tap('zoom');await p.waitForFunction(()=>drawn.aim<.1);
    console.log('OK touch zoom',code,base);
  }
  await tap('fire');await tap('mag');
  await p.waitForFunction(()=>drawn.reload>0);
  await layout('reload');
  for(const id of ['fire','swap','optic','muffle'])await tap(id);
  await tap('pause');await p.waitForSelector('#intro:visible');
  const paused=await read(p);
  assert.equal(paused.ammo,5);assert.equal(paused.action,'reload');
  await tap('start');await p.waitForFunction(()=>drawn.rounds===6);
  await tap('muffle');await p.waitForFunction(()=>drawn.attach>0);
  await layout('attach');
  await p.waitForFunction(()=>drawn.quiet);
  await tap('zoom');await tap('closer');await gear(4.5);
  await layout('silenced-4.5x');
  await tap('zoom');
  await tap('muffle');await p.waitForFunction(()=>drawn.attach>0);
  await layout('detach');
  await p.waitForFunction(()=>!drawn.quiet);
  console.log('OK touch controls and pause');
 }catch(e){console.error(await read(p).catch(()=>null));throw e}
 finally{await p.close()}
}
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--disable-dev-shm-usage']});
 try{
   for(const suite of [grenade,walk,desktop,touch])try{await suite(browser)}catch(e){console.error(suite.name,e);process.exitCode=1}
   console.log('HTTP and JS errors',errors,'observations',JSON.stringify(warnings));
   assert.deepEqual(errors,[]);assert.deepEqual(warnings,[]);
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
