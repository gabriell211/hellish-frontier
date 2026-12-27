// Real WebGL scene, centre-screen shots and feedback. Set HF_SCREENSHOTS
// to capture the contact frames and the remaining windshield cracks.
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
      core.begin(0,0);
      window.strike=([x,y,yaw,pitch,rain=false],save)=>{
        if(wet!==rain){wet=rain;w.setRain(wet,true)}
        const pose={...read(),x,y,yaw,pitch,bob:0,aim:0,step:0};
        w.frame(pose,.18);
        if(!core.shoot())throw Error('shot blocked');
        let result;
        const index=w.shoot(core,(kind,hit,target,exposure)=>{
          last=hit.object;
          const material=last.material[hit.face.materialIndex].name;
          result={kind,material,name:last.name,target,exposure,
            marks:last.children.filter(child=>child.name==='Impact').length};
        });
        if(index!==-1)throw Error('unintended scoring hit');
        w.frame(pose,.055);
        const png=save?canvas.toDataURL().split(',')[1]:null;
        core.move(.55,0,0,0,0);
        return {result,png};
      };
      window.resetMarks=()=>{
        w.location(0);return last.children.filter(child=>child.name==='Impact').length;
      };
      window.drips=()=>w.climateState().drips.reduce((set,p)=>{set[p[2]]++;return set},{roof:0,leaf:0});
    });
    const counts=await page.evaluate(()=>drips());
    console.log('Runoff contacts',counts);
    assert.ok(counts.roof>0&&counts.leaf>0);
    for(const [id,kind,body,pose] of [
      ['Lataria','metal','Pickup',[-3.09,7.68,-.074,-.37]],
      ['Vidro','glass','Pickup',[-3.09,7.68,-.30,-.14]],
      ['Pneu','rubber','Pickup',[-1.37,8.58,-.85,-.8]],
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
      if(kind!=='water'&&kind!=='leaf')assert.ok(result.marks>0);
    }
    assert.equal(await page.evaluate(()=>resetMarks()),0);
    console.log('OK: hit materials, vehicle parts, wet paving and clearing on restart');
  }catch(error){console.error(errors);throw error}finally{await b.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1});
