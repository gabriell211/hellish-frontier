import * as T from '/node_modules/three/build/three.module.js';
import {makeWeather} from './weather.js';
import {wetRoad,coatedGlass,haze as scatter} from './optics.js';
const radians=T.MathUtils.degToRad;
export async function view(canvas, progress) {
  const renderer=new T.WebGLRenderer({canvas,antialias:true,alpha:false,powerPreference:'high-performance'});
  renderer.shadowMap.enabled=true;
  renderer.shadowMap.type=T.PCFShadowMap;
  renderer.shadowMap.autoUpdate=false;
  renderer.toneMapping=T.ACESFilmicToneMapping;
  renderer.toneMappingExposure=1.08;
  const scene=new T.Scene(), camera=new T.PerspectiveCamera(60,1,.018,330);
  camera.layers.enable(1);
  const stage=new T.Group();
  stage.rotation.x=-Math.PI/2;
  scene.add(camera,stage);
  const haze=0xc8d4cf;
  scene.fog=new T.FogExp2(haze,.0093);
  const sun=new T.DirectionalLight(0xffd091,6.18);
  sun.position.set(-11,16.35,-47);
  sun.target.position.set(0,0,-12);
  const sh=sun.shadow;
  Object.assign(sh.camera,{left:-20,right:20,bottom:-22,top:22,near:1,far:84});
  sh.camera.updateProjectionMatrix();
  sh.mapSize.set(2048,2048);
  sh.bias=-.00015; sh.normalBias=.018;
  sun.castShadow=true;
  const hemi=new T.HemisphereLight(0xc7d6ec,0xf4b581,.64);
  scene.add(sun,sun.target,hemi);
  const fill=new T.DirectionalLight(0xbfdcff,.38);
  fill.position.set(7,4,8);
  scene.add(fill);
  const dome=new T.Mesh(new T.SphereGeometry(260,48,24),new T.ShaderMaterial({
    side:T.BackSide,depthWrite:false,uniforms:{sunDir:{value:sun.position.clone().sub(sun.target.position).normalize()}},
    vertexShader:`varying vec3 ray;void main(){ray=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
    fragmentShader:`varying vec3 ray;uniform vec3 sunDir;
    float hash(vec2 p){return fract(sin(dot(p,vec2(77.7,153.3)))*893.793);}
    float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);}
    void main(){vec3 r=normalize(ray);
      float glow=max(0.,dot(r,sunDir));
      vec2 p=r.xz/(.3+max(.025,r.y))*4.;
      float cloud=noise(p)*.53+noise(p*2.11)*.27+noise(p*4.1)*.12+noise(p*8.2)*.08;
      vec3 col=mix(vec3(.88,1.07,1.14),vec3(.109,.345,.621),smoothstep(.08,.65,r.y));
      col=mix(col,vec3(1.7,1.74,1.66),smoothstep(.4,.67,cloud)*.94);
      col+=vec3(1.36,.67,.15)*(pow(glow,13.)+pow(glow,200.)*3.);
      gl_FragColor=vec4(col,1.);
      #include <tonemapping_fragment>
      #include <colorspace_fragment>
    }`
  }));
  scene.add(dome);
  // Sample the sky and earth once for metallic surfaces and wet stones.
  const env=new T.Scene();
  env.add(dome.clone());
  const ground=new T.Mesh(new T.PlaneGeometry(500,500),new T.MeshBasicMaterial({color:0x96775d}));
  ground.position.y=-4; ground.rotation.x=-Math.PI/2;env.add(ground);
  const pm=new T.PMREMGenerator(renderer);
  scene.environment=pm.fromScene(env,.025,.1,320).texture;
  scene.environmentIntensity=.31;
  pm.dispose();
  const loader=new T.TextureLoader(), tex={}, meshes={}, mats={}, vertex={};
  const board=await (await fetch('/Field/scene.json',{cache:'no-cache'})).json();
  const names=[...new Set(Object.values(board.materials).map(x=>x.surface).filter(Boolean))];
  const meshNames=Object.keys(board.meshes);
  const total=2*names.length+meshNames.length;
  let done=0;
  await Promise.all([
    ...names.flatMap(n=>['D','N'].map(async type=>{
      const map=await loader.loadAsync('/Field/Textures/'+n+'_'+type+'.png?art=2');
      map.flipY=false;
      map.wrapS=map.wrapT=T.RepeatWrapping;
      map.anisotropy=4;
      if(type==='D')map.colorSpace=T.SRGBColorSpace;
      tex[n+type]=map;
      progress(++done/total);
    })),
    ...meshNames.map(async n=>{
      const ab=await fetch('/Field/Meshes/'+n+'.hfm?art=2');
      const raw=await new Response(ab.body.pipeThrough(new DecompressionStream('deflate'))).arrayBuffer();
      if(raw.byteLength!==board.meshes[n].bytes)throw Error('Malha incompleta: '+n);
      if(!['Hills','Plate'].includes(n)){
        const shade=await fetch('/Field/Meshes/'+n+'_AO.hfm?art=2');
        vertex[n]=new Uint8Array(await shade.arrayBuffer());
      }
      meshes[n]=new T.InterleavedBuffer(new Float32Array(raw),8);
      progress(++done/total);
    })
  ]);
  const panorama=await loader.loadAsync('/Field/Textures/Mantiqueira.png');
  panorama.colorSpace=T.SRGBColorSpace;
  panorama.flipY=false;
  const clouds=await loader.loadAsync('/Field/Textures/Nuvem.png');
  clouds.flipY=false;clouds.colorSpace=T.SRGBColorSpace;
  const lime=await loader.loadAsync('/Field/Textures/Cal.png');
  lime.flipY=false;lime.colorSpace=T.SRGBColorSpace;
  lime.wrapS=lime.wrapT=T.MirroredRepeatWrapping;
  lime.anisotropy=8;
  const contact=await loader.loadAsync('/Field/Textures/Contact.png?art=2');
  contact.flipY=false;
  contact.channel=1;
  for(const [name,m] of Object.entries(board.materials)){
    const paint=new T.Color(...m.tint);
    const mat=new T.MeshStandardMaterial({color:paint,metalness:m.metal,
      roughness:m.surface?(m.surface==='Liga'?m.rough/.42:1):m.rough,
      side:m.two?T.DoubleSide:T.FrontSide,emissive:paint,emissiveIntensity:m.glow});
    if(m.surface){
      mat.map=tex[m.surface+'D'];
      mat.normalMap=tex[m.surface+'N'];
      mat.normalScale.set(1,1);
      mat.onBeforeCompile=s=>{s.fragmentShader=s.fragmentShader.replace('#include <roughnessmap_fragment>',
       '#include <roughnessmap_fragment>\n roughnessFactor=clamp(roughnessFactor*diffuseColor.a,0.055,1.);')};
    }
    if(m.surface==='Reboco'){
      const prior=mat.onBeforeCompile;
      mat.customProgramCacheKey=()=> 'historicLime';
      mat.onBeforeCompile=s=>{
        prior(s);
        s.uniforms.lime={value:lime};
        s.fragmentShader='uniform sampler2D lime;\n'+s.fragmentShader.replace('#include <map_fragment>',`
          #include <map_fragment>
          vec3 coat=texture2D(lime,vMapUv).rgb;
          float chip=1.-smoothstep(.285,.57,coat.g);
          vec3 weathered=diffuseColor.rgb*(.42+1.02*coat);
          diffuseColor.rgb=mix(weathered,coat*vec3(.72,.69,.68),chip*.75);
        `);
      };
    }
    if(m.surface==='Tabua'||m.surface==='Liga'){
      const base=mat.onBeforeCompile;
      const wood=m.surface==='Tabua';
      mat.customProgramCacheKey=()=>wood?'paintedWood':'steelRub';
      mat.onBeforeCompile=s=>{
        base(s);
        s.fragmentShader=s.fragmentShader.replace('#include <map_fragment>',
          '#include <map_fragment>\n'+(wood?
            'float chip=smoothstep(.679,.822,diffuseColor.a); diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.39,.274,.17)*sampledDiffuseColor.g,chip*.77);':
            'float nick=smoothstep(.76,.97,sampledDiffuseColor.g); diffuseColor.rgb+=vec3(.105,.094,.073)*nick;'));
      };
    }
    if(name==='Parabrisa'){
      mat.transparent=true;mat.opacity=.43;mat.roughness=.11;mat.depthWrite=false;
    }
    if(name==='Rua')mat.aoMap=contact;
    if(name.startsWith('Car_')){
      mat.envMapIntensity=.59;
      if(name==='Car_Glove'||name==='Car_Sleeve')mat.color.multiplyScalar(1.58);
    }
    mats[name]=mat;
  }
  mats.Vista=new T.MeshBasicMaterial({map:panorama,color:new T.Color(1.6,1.41,1.27),fog:false,side:T.DoubleSide});
  function model(name){
    const geo=new T.BufferGeometry(), buf=meshes[name], slots=[];
    geo.setAttribute('position',new T.InterleavedBufferAttribute(buf,3,0));
    geo.setAttribute('normal',new T.InterleavedBufferAttribute(buf,3,3));
    geo.setAttribute('uv',new T.InterleavedBufferAttribute(buf,2,6));
    if(vertex[name]){
      geo.setAttribute('color',new T.BufferAttribute(vertex[name],3,true));
    }
    if(name==='Outpost'){
      const attr=geo.attributes.position, mapped=new Float32Array(attr.count*2);
      for(let i=0;i<attr.count;i++){
        mapped[i*2]=(attr.getX(i)+8)/16;
        mapped[i*2+1]=(attr.getY(i)+7)/44;
      }
      geo.setAttribute('uv1',new T.BufferAttribute(mapped,2));
    }
    let index=0;
    for(const s of board.meshes[name].sections){
      geo.addGroup(index,s.vertices,slots.length);
      let material=mats[s.material];
      if(vertex[name])material.vertexColors=true;
      else if(name==='Plate'){
        const ref=material;
        material=material.clone();
        material.onBeforeCompile=ref.onBeforeCompile;
        material.customProgramCacheKey=ref.customProgramCacheKey;
        material.vertexColors=false;
      }
      slots.push(material);index+=s.vertices;
    }
    const mesh=new T.Mesh(geo,slots);
    mesh.name=name;
    mesh.castShadow=name!=='Hills'&&name!=='Plate'&&name!=='Carbine';
    mesh.receiveShadow=name!=='Carbine';
    return mesh;
  }
  const blockers=[];
  for(const name of meshNames){
    if(['Plate','Carbine'].includes(name))continue;
    const mesh=model(name);
    stage.add(mesh);
    if(!['Palms','Hills','Stands'].includes(name))blockers.push(mesh);
  }
  const plate=model('Plate');
  const plates=board.plates.map(p=>{
    const piece=plate.clone();piece.position.set(...p);stage.add(piece);return piece;
  });
  const rifle=model('Carbine'), weapon=new T.Group();
  rifle.rotation.x=-Math.PI/2;
  const flash=new T.PointLight(0xff9b32,0,3);
  flash.position.set(0,-.09,-.71);
  weapon.add(rifle,flash);
  camera.add(weapon);
  const shelter=await loader.loadAsync('/Field/Textures/Abrigo.png');
  shelter.flipY=false;
  shelter.minFilter=shelter.magFilter=T.NearestFilter;
  shelter.generateMipmaps=false;
  const weather=makeWeather(scene,shelter);
  const reflections=wetRoad(renderer,scene,mats.Rua,weapon,weather);
  const coating=coatedGlass(weapon,panorama);
  const direction=new T.Vector3(-.207,.424,-1).normalize();
  for(const [n,material] of Object.entries(mats)){
    if(!n.startsWith('Car_'))weather.coat(material,board.materials[n].surface);
    if(n!=='Vista')scatter(material,direction,board.materials[n].two);
  }
  let sunny=false;
  const stormSky=new T.Color(.56,.645,.762);
  function atmosphere(){
    const r=weather.rain.value;
    mats.Vista.map=sunny?panorama:clouds;
    mats.Vista.color.copy(sunny?new T.Color(1.6,1.41,1.27):new T.Color(1.16,1.19,1.25));
    sun.color.set(sunny?0xffd091:0xfff5e6);
    sun.intensity=sunny?6.18:.98;
    sun.shadow.radius=sunny?1.3:4;
    fill.intensity=sunny?.38:.64;
    fill.color.set(sunny?0xbfdcff:0xfff1dd);
    hemi.intensity=sunny?.64:1.74;
    hemi.color.set(sunny?0xc7d6ec:0xe9f1ff);
    hemi.groundColor.set(sunny?0xf4b581:0xe0c0a0);
    scene.environmentIntensity=sunny?.31:.45;
    direction.set(sunny?-.207:0,sunny?.424:0,sunny?-1:0).normalize();
    scene.fog.color.set(sunny?0xc8d4cf:0xc7d8e6);
    scene.fog.density=sunny?.0093:.0082;
    renderer.toneMappingExposure=sunny?1.08:1.24;
    if(r>0){
      mats.Vista.color.lerp(stormSky,r);
      hemi.intensity*=1.-.42*r;
      hemi.groundColor.lerp(new T.Color(0xb5c1cb),r);
      sun.intensity*=1.-.72*r;
      fill.intensity*=1.-.6*r;
      scene.environmentIntensity*=1.-.12*r;
      scene.fog.color.lerp(new T.Color(0x8596a3),r);
      scene.fog.density+=.0128*r;
      renderer.toneMappingExposure*=1.-.079*r;
    }
    mats.Luz.emissiveIntensity=board.materials.Luz.glow*(1.+r*2.5);
  }
  function refresh(){
    atmosphere();
    renderer.shadowMap.needsUpdate=true;
    reflections.reset();
  }
  function lighting(){
    sunny=!sunny;
    weather.set(false,true);
    refresh();
    return sunny;
  }
  function setRain(on,instant=false){
    sunny=false;
    weather.set(on,instant);
    refresh();
  }
  refresh();
  const ray=new T.Raycaster();
  const look=new T.Vector2();
  const stands=stage.getObjectByName('Stands');
  function training(enabled){
    stands.visible=enabled;
    plates.forEach(m=>m.visible=enabled);
    renderer.shadowMap.needsUpdate=true;
    reflections.reset();
  }
  function showWeapon(visible){weapon.visible=visible;state=null}
  function shoot(){
    ray.setFromCamera(look,camera);
    const hits=ray.intersectObjects(plates.filter(p=>p.visible),false);
    if (!hits.length)return false;
    ray.far=hits[0].distance;
    const blocked=ray.intersectObjects(blockers,false).length;
    ray.far=Infinity;
    if (blocked)return false;
    hits[0].object.visible=false;
    return true;
  }
  function resize(){
    const gpu=renderer.getContext(), ext=gpu.getExtension('WEBGL_debug_renderer_info');
    const cpu=ext && /SwiftShader|llvmpipe/i.test(gpu.getParameter(ext.UNMASKED_RENDERER_WEBGL));
    const pixels=cpu && !document.getElementById('intro').hidden?2200000:cpu?650000:2500000;
    const quality=cpu && !document.getElementById('intro').hidden?1.25:1;
    renderer.setPixelRatio(Math.min(1.6,devicePixelRatio*quality,Math.sqrt(pixels/(innerWidth*innerHeight))));
    renderer.setSize(innerWidth,innerHeight,false);
    renderer.shadowMap.needsUpdate=true;
    camera.aspect=innerWidth/innerHeight;
    camera.updateProjectionMatrix();
  }
  resize();
  let state;
  function frame(p,seconds=0){
    const change=weather.advance(seconds);
    if(change){
      atmosphere();
      if(weather.rain.value===0 || weather.rain.value===1)reflections.reset();
    }
    const key=[camera.aspect,p.x,p.y,p.z,p.yaw,p.pitch,p.aim.toFixed(3),p.recoil.toFixed(3),p.bob,p.step,p.reload,canvas.width,canvas.height].join('|');
    if(key===state&&!renderer.shadowMap.needsUpdate&&!change&&!weather.rain.value)return;
    state=key;
    const {x,y,z,yaw,pitch,aim,recoil,bob,step,reload}=p;
    const hip=1-aim, lower=Math.sin(Math.PI*reload/1.45);
    camera.position.set(x,1.64+z,-y);
    camera.rotation.set(pitch,-yaw,0,'YXZ');
    camera.fov=2*180/Math.PI*Math.atan(Math.tan(radians((88-aim*36+recoil*.65)*.5))/Math.max(1.12,camera.aspect));
    camera.updateProjectionMatrix();
    weapon.position.set(.14*hip+bob*Math.sin(step)*.0085-lower*.045,
      -.069*hip+bob*Math.cos(2*step)*.0045-lower*.09,-.02*hip+recoil*.022);
    weapon.rotation.set(radians(recoil*(.65+hip*1.4)-lower*14),radians(6)*hip,radians(32)*lower,'YXZ');
    flash.intensity=recoil>.62?7:0;
    camera.updateMatrixWorld(true);
    coating(p,sunny);
    reflections(camera);
    renderer.render(scene,camera);
  }
  renderer.shadowMap.needsUpdate=true;
  return {board,shoot,training,frame,resize,lighting,showWeapon,setRain};
}
