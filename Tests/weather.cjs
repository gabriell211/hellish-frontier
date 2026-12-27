// Exercise the live trajectory shader on both sides of impact. Uses the same
// Three.js build, heights and WebGL driver as the browser playtest.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');

async function check(){
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  try{
    const page=await browser.newPage();
    const errors=[];
    page.on('console',msg=>{if(msg.type()==='error')errors.push(msg.text())});
    await page.route('**/weather-check.html',r=>r.fulfill({contentType:'text/html',body:'<!doctype html>'}));
    await page.goto((process.env.HF_URL||'http://localhost:3000')+'/weather-check.html');
    const result=await page.evaluate(async()=>{
      const T=await import('/node_modules/three/build/three.module.js');
      const {makeWeather}=await import('/weather.js');
      const cover=await new T.TextureLoader().loadAsync('/Field/Textures/Abrigo.png');
      cover.flipY=false;
      cover.minFilter=cover.magFilter=T.NearestFilter;
      const scene=new T.Scene();
      const weather=makeWeather(scene,cover);
      const rain=scene.children[0], sites=rain.geometry.attributes.cell;
      await weather.loadRunoff();
      const canopy=weather.cover.value;
      const counts={paths:0,contacts:0};
      for(const name of ['Village','Range','Urban','Course','Workshop']){
        weather.location(name,cover);
        weather.set(true,true);
        const active=scene.children.slice(1).filter(m=>m.visible);
        if(name==='Workshop'){
          if(active.length||weather.drips.length)throw Error('Runoff in workshop');
          continue;
        }
        if(active.length!==1)throw Error('Overlapping sectors');
        const {uphill,lip,contact,typeSeed}=active[0].geometry.attributes;
        for(let j=0;j<lip.count;j++){
          if(!(lip.getZ(j)>contact.getZ(j)))throw Error('Drop travelling uphill');
          if(!typeSeed.getX(j)&&uphill.getZ(j)<lip.getZ(j))throw Error('Reversed roof');
          counts.paths++;
        }
        counts.contacts+=weather.drips.length;
      }
      weather.location('Village',cover);
      if(weather.cover.value!==canopy||canopy===cover)throw Error('Missing foliage coverage');
      for(const type of ['roof','leaf'])
        if(!weather.drips.some(p=>p[2]===type))throw Error('No local rain source '+type);
      weather.set(false,true);
      weather.set(true);
      for(let i=0;i<60;i++)weather.advance(1/60);
      const halfway=weather.rain.value;
      for(let i=0;i<60;i++)weather.advance(1/60);
      const peak=weather.rain.value;
      weather.set(false);
      for(let i=0;i<120;i++)weather.advance(1/60);
      // One pixel per live rain site. Red marks a discontinuity at impact.
      // Green and blue count contacts in the open and above street level.
      const width=256,height=Math.ceil(sites.count/width);
      const cells=new Float32Array(width*height*4);
      cells.set(sites.array);
      const input=new T.DataTexture(cells,width,height,T.RGBAFormat,T.FloatType);
      input.needsUpdate=true;
      const probe=new T.ShaderMaterial({
        uniforms:{cover:{value:canopy},cells:{value:input}},
        vertexShader:'void main(){gl_Position=vec4(position.xy,0.,1.);}',
        fragmentShader:`
          uniform sampler2D cover,cells;
          float time;
          ${weather.paths}
          void main(){
            vec4 cell=texelFetch(cells,ivec2(gl_FragCoord.xy),0);
            if(cell.z<=0.){gl_FragColor=vec4(0.);return;}
            vec3 initial=rainHash(cell.xy+vec2(cell.w+2.2,3.7));
            float crossing=(1.-initial.y)/(.49+.221*initial.x);
            time=crossing-.0001;
            Drop falling=dropAt(cell.xy,cell.z,cell.w,1.);
            time=crossing+.0001;
            Drop landed=dropAt(cell.xy,cell.z,cell.w,0.);
            bool same=falling.phase>.999 && landed.age<.001 &&
              distance(falling.base,landed.base)<.0001 &&
              abs(falling.floorZ-landed.floorZ)<.0001;
            float high=step(.01,landed.floorZ);
            gl_FragColor=vec4(same?0.:1.,1.-high,high,1.);
          }`
      });
      const renderer=new T.WebGLRenderer(), target=new T.WebGLRenderTarget(width,height);
      const quad=new T.Mesh(new T.PlaneGeometry(2,2),probe);
      quad.frustumCulled=false;
      renderer.setRenderTarget(target);
      renderer.render(quad,new T.Camera());
      const data=new Uint8Array(width*height*4);
      renderer.readRenderTargetPixels(target,0,0,width,height,data);
      let misses=0,open=0,covered=0;
      for(let i=0;i<data.length;i+=4){
        if(data[i])misses++;
        if(data[i+1])open++;
        if(data[i+2])covered++;
      }
      return {halfway,peak,stopped:!scene.children.some(m=>m.visible),misses,open,covered,total:sites.count,...counts};
    });
    assert.deepEqual(errors,[]);
    assert.ok(result.halfway>.5 && result.halfway<.75 && result.peak===1 && result.stopped);
    assert.equal(result.misses,0);
    assert.equal(result.open+result.covered,result.total);
    assert.ok(result.open>0 && result.covered>0);
    console.log('OK: impact positions, cover, start and stop',result);
  }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1});
