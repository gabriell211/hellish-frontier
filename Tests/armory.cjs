// Render equipment thumbnails using the same mesh groups as the mounted guns.
const {chromium}=require('playwright');
const {writeFileSync}=require('node:fs');
const {resolve}=require('node:path');
(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,
    args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage']});
  try{
    const page=await browser.newPage();
    await page.route('**/cards.html',r=>r.fulfill({contentType:'text/html',body:'<canvas></canvas>'}));
    await page.goto((process.env.HF_URL||'http://localhost:3000')+'/cards.html');
    const images=await page.evaluate(async()=>{
      const T=await import('/node_modules/three/build/three.module.js');
      const {materials}=await (await fetch('/Field/scene.json')).json();
      const {meshes}=await (await fetch('/Field/Armory/arms.json')).json();
      const renderer=new T.WebGLRenderer({canvas:document.querySelector('canvas'),alpha:true,antialias:true});
      renderer.setSize(576,210);
      renderer.toneMapping=T.ACESFilmicToneMapping;
      const scene=new T.Scene(),cam=new T.OrthographicCamera(-1,1,1,-1,.01,12);
      const key=new T.DirectionalLight(0xfff1dc,4.2);
      key.position.set(2,1,3);
      const edge=new T.DirectionalLight(0xcce8ff,7);
      edge.position.set(-2,-1,1);
      scene.add(key,edge,new T.HemisphereLight(0xf0faff,0x948776,2.6));
      const sky=new T.Scene();
      sky.background=new T.Color(.74,.82,.91);
      const floor=new T.Mesh(new T.PlaneGeometry(12,12),new T.MeshBasicMaterial({color:0x474645}));
      floor.position.y=-.5;
      floor.rotation.x=-Math.PI/2;
      sky.add(floor);
      scene.environment=new T.PMREMGenerator(renderer).fromScene(sky,.11,.1,18).texture;
      const tex=new T.TextureLoader(),maps={};
      const images={};
      for(const code of ['07','09','12']){
        const parts=new T.Group(),box=new T.Box3();
        scene.add(parts);
        for(const name of ['Body'+code,'Mag'+code]){
          const res=await fetch('/Field/Armory/'+name+'.hfm');
          const buf=new T.InterleavedBuffer(new Float32Array(await new Response(
            res.body.pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()),8);
          const geometry=new T.BufferGeometry();
          for(const [id,size,start] of [['position',3,0],['normal',3,3],['uv',2,6]])
            geometry.setAttribute(id,new T.InterleavedBufferAttribute(buf,size,start));
          const slots=[];
          let start=0;
          for(const {material:id,vertices} of meshes[name].sections){
            if(!/^Car_(Glove|Sleeve|Webbing)$/.test(id)){
              for(let j=start;j<start+vertices;j++)box.expandByPoint(
                new T.Vector3().fromBufferAttribute(geometry.attributes.position,j));
              const m=materials[id];
              if(m.surface&&!maps[m.surface]){
                const map=maps[m.surface]=await tex.loadAsync('/Field/Textures/'+m.surface+'_D.png');
                map.colorSpace=T.SRGBColorSpace;
                map.wrapS=map.wrapT=T.RepeatWrapping;
                map.flipY=false;
              }
              geometry.addGroup(start,vertices,slots.length);
              slots.push(new T.MeshStandardMaterial({color:new T.Color(...m.tint),map:maps[m.surface]||null,
                metalness:m.metal,roughness:m.rough}));
            }
            start+=vertices;
          }
          parts.add(new T.Mesh(geometry,slots));
        }
        const target=box.getCenter(new T.Vector3());
        const size=box.getSize(new T.Vector3());
        const w=Math.max(size.y,size.z*576/210)*.53;
        cam.up.set(0,0,1);
        cam.position.copy(target).add(new T.Vector3(2,.28,.29));
        cam.lookAt(target);
        Object.assign(cam,{left:-w,right:w,top:w*210/576,bottom:-w*210/576});
        cam.updateProjectionMatrix();
        renderer.render(scene,cam);
        images[code]=renderer.domElement.toDataURL().split(',')[1];
        scene.remove(parts);
      }
      return images;
    });
    for(const [code,data] of Object.entries(images))
      writeFileSync(resolve(__dirname,'..','Field','Textures','HF'+code+'.png'),Buffer.from(data,'base64'));
  }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
