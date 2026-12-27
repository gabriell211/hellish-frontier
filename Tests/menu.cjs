const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const {mkdirSync}=require('node:fs');
const {resolve}=require('node:path');
(async()=>{
  const b=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const out=process.env.HF_SCREENSHOTS;
  if(out)mkdirSync(out,{recursive:true});
  const w=+process.env.HF_WIDTH||1024;
  const page=await b.newPage({viewport:{width:w,height:Math.round(w*.6)}});
  const errors=[];
  page.setDefaultTimeout(150000);
  page.on('pageerror',e=>errors.push(e.message));
  page.on('console',e=>{if(e.type()==='error')errors.push(e.text())});
  const shot=async name=>{if(out)await page.screenshot({path:resolve(out,name+'.png')});console.log(name)};
  try{
    await page.goto(process.env.HF_URL||'http://localhost:3000/');
    await page.waitForSelector('#start:enabled');
    const village=page.locator('#stages>button');
    const assertVillage=async()=>{
      assert.deepEqual(await village.locator('strong').allTextContents(),['Vila']);
      assert.equal(await village.count(),1);
      assert.ok(await village.isVisible());
      assert.ok(await page.locator('#stages').evaluate(el=>el.scrollWidth===el.clientWidth));
    };
    await assertVillage();
    await shot('Inicio');
    await page.click('#guide');await page.waitForSelector('dialog[open]');
    await page.click('#close');
    for(const [i,name] of [[1,'Entardecer'],[2,'Noite'],[3,'Neblina'],[4,'Tempestade'],[5,'Ciclo automático'],[6,'Nublado']]){
      await page.click('#light');
      assert.equal(await page.textContent('#conditions'),name);
      if(i>=2&&i<=4)await shot(name);
    }
    await page.setViewportSize({width:390,height:844});
    await assertVillage();
    await village.click();
    await page.waitForSelector('#atlas:visible');
    assert.equal(await page.locator('#destinations button').count(),8);
    assert.match(await page.innerText('#here'),/Arsenal/i);
    await page.click('#atlas header button');
    assert.ok(await page.isVisible('#settings.complete'));
    await page.click('#gun');await page.click('#scope');await page.click('#suppress');
    const gear=await page.evaluate(()=>JSON.parse(localStorage.getItem('serra.provas.v1')).gear);
    assert.deepEqual(gear,[1,1,1]);
    await shot('ArsenalMovel');
    await page.setViewportSize({width:844,height:390});
    await shot('Paisagem');
    await assertVillage();
    await village.click();
    await page.locator('#destinations button').filter({hasText:'Pista'}).click();
    await assertVillage();
    await page.click('#start');await page.waitForSelector('#hud.track:visible');
    await page.keyboard.down('KeyW');
    async function step(key,word){
      await page.waitForFunction(text=>document.getElementById('feedback').textContent.includes(text),word);
      await page.keyboard.press(key);
    }
    await step('Space','Saltar');await step('KeyE','Escalar');await step('ControlLeft','Deslizar');
    await page.waitForSelector('#intro:visible');
    await page.keyboard.up('KeyW');
    assert.equal(await page.innerText('#passed'),'1 / 6');
    await shot('Medalha');
    await page.keyboard.press('Enter');
    await page.waitForSelector('#hud:visible');
    assert.equal(await page.innerText('#count'),'00 / 03');
    await page.keyboard.press('KeyG');await page.keyboard.press('KeyV');
    assert.ok((await page.innerText('#gear')).includes('HF-12'));
    await page.keyboard.press('Escape');
    await page.waitForSelector('#intro:visible');
    await page.reload();
    await page.waitForSelector('#start:enabled');
    assert.equal(await page.innerText('#passed'),'1 / 6');
    await assertVillage();
    await village.click();
    assert.match(await page.locator('#destinations button').filter({hasText:'Pista'}).getAttribute('data-medal'),/^★{1,3}$/);
    assert.deepEqual(errors,[]);
    console.log('OK: weather, mobile landscape and portrait, gear, keyboard obstacle race, medals, next, reload.');
  }catch(e){
    console.error(e,errors,await page.locator('body').innerText().catch(()=>''));throw e;
  }finally{await b.close()}
})().catch(()=>{process.exitCode=1});
