// Real WebGL scene, centre-screen shots and feedback. Set HF_SCREENSHOTS
// to capture the contact frames, the open windshield and the tire.
const {chromium}=require('playwright');
const {mkdirSync,writeFileSync}=require('node:fs');
const assert=require('node:assert/strict');

async function run(){
  const b=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  const width=Number(process.env.HF_WIDTH||480),dir=process.env.HF_SCREENSHOTS;
  if(dir)mkdirSync(dir,{recursive:true});
  const page=await b.newPage({viewport:{width,height:Math.round(width*9/16)}});
  const errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,650))});
  try{
    await page.route('**/surfaces.html',r=>r.fulfill({contentType:'text/html',
      body:'<style>*{margin:0;overflow:hidden}</style><canvas></canvas><div id="intro" hidden></div>'}));
    await page.goto((process.env.HF_URL||'http://localhost:3000')+'/surfaces.html');
    await page.evaluate(async()=>{
      const {view}=await import('/view.js'),{training}=await import('/training.js');
      const canvas=document.querySelector('canvas');
      const [w,{read,core}]=await Promise.all([view(canvas,()=>{}),training()]);
      let wet=false,last;
      core.begin(0,0);core.equip(1,0,0);
      window.strike=([x,y,yaw,pitch,rain=false],save)=>{
        if(wet!==rain){wet=rain;w.setRain(wet,true)}
        const pose={...read(),x,y,yaw,pitch,bob:0,aim:0,step:0};
        w.frame(pose,.18);
        if(!core.shoot())throw Error('shot blocked');
        let result;
        const index=w.shoot(core,(kind,hit,target,exposure,damage)=>{
          last=hit.object;
          const material=last.material[hit.face.materialIndex].name;
          result={kind,material,name:last.name,target,exposure,damage,distance:hit.distance,
            marks:last.children.filter(child=>child.name==='Impact').length};
        });
        if(index!==-1)throw Error('unintended scoring hit');
        w.frame(pose,.055);
        const png=save?canvas.toDataURL().split(',')[1]:null;
        core.move(.55,0,0,0,0);
        return {result,png};
      };
      window.resetMarks=()=>{
        core.begin(0,0);w.location(0);return last.children.filter(child=>child.name==='Impact').length;
      };
      window.wheelPhoto=elapsed=>{
        // Low inspection view, with no weapon occluding the contact patch.
        w.frame({...read(),x:-1.09,y:9.01,eye:.43,tour:1,yaw:-1.23,
          pitch:-.112,bob:0,aim:0,step:0},elapsed);
        return canvas.toDataURL().split(',')[1];
      };
      window.drips=()=>w.climateState().drips.reduce((set,p)=>{set[p[2]]++;return set},{roof:0,leaf:0});
    });
    const counts=await page.evaluate(()=>drips());
    console.log('Runoff contacts',counts);
    assert.ok(counts.roof>0&&counts.leaf>0);
    async function photograph(name,elapsed){
      const data=await page.evaluate(dt=>wheelPhoto(dt),elapsed);
      writeFileSync(dir+'/'+name+'.png',Buffer.from(data,'base64'));
    }
    if(dir)await photograph('Antes',0);
    const windshield=[-3.08,8.01,-.1722,-.1275];
    const tread=[-1.37,8.58,-.85,-.8];
    let glassDepth;
    for(const [id,kind,body,pose,damage=null] of [
      ['Lataria','metal','Pickup',[-3.09,7.68,-.074,-.37]],
      ['Vidro','glass','Pickup',windshield,'glass'],
      ['Banco','cloth','Pickup',windshield],
      ['Pneu','rubber','Pickup',tread,'tire'],
      ['PneuFurado','rubber','Pickup',tread],
      ['Folha','leaf','Palms',[-3.09,7.68,-2.4,.7]],
      ['Terra','earth','Village',[3.8,23,1.2,-.42]],
      ['Parede','stone','Village',[-3.09,7.68,-1.80,-.42]],
      ['Madeira','wood','Village',[-3.35,5.49,-1.29,-.146]],
      ['Sacos','cloth','Outpost',[-.32,9.64,-.04,-.402]],
      ['Pedras','stone','Outpost',[.04,5.15,-.17,-.91]],
      ['Poca','water','Outpost',[.04,5.15,-.17,-.91,true]],
      ['Telhas','stone','Village',[-3.09,7.68,-2.4,.84,true]]
    ]){
      const {result,png}=await page.evaluate(([p,save])=>strike(p,save),[pose,!!dir]);
      if(png)writeFileSync(dir+'/'+id+'.png',Buffer.from(png,'base64'));
      console.log(id,JSON.stringify(result));
      assert.deepEqual(errors,[]);
      assert.equal(result?.kind,kind);
      assert.equal(result.name,body);
      assert.equal(result.damage,damage);
      if(id==='Vidro')glassDepth=result.distance;
      if(id==='Banco'){
        assert.equal(result.material,'Banco');
        assert.ok(result.distance>glassDepth+.2);
      }
      if(dir&&id==='PneuFurado')await photograph('Depois',1.9);
      if(kind!=='water'&&kind!=='leaf'&&!damage)assert.ok(result.marks>0);
    }
    assert.equal(await page.evaluate(()=>resetMarks()),0);
    const reset=await page.evaluate(p=>strike(p,false),windshield);
    assert.equal(reset.result.damage,'glass');
    assert.ok(Math.abs(reset.result.distance-glassDepth)<.001);
    console.log('OK: hit materials, shot-through windshield, one puncture, wet paving and reset');
  }catch(error){console.error(errors);throw error}finally{await b.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1});
