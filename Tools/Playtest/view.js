import * as T from '/node_modules/three/build/three.module.js';
import {createImpacts} from './impacts.js';
import {origins} from './training.js';
import {createSquad} from './combat.js';
import {createTrace} from './collision.js';
import {createDamage} from './damage.js';
import {movableCover} from './raincover.js';
import {grenadeFX} from './grenade.js';
import {kitStudio,makeTools} from './kit.js';
import {createRig} from './handling.js';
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
  // Match the direction of the disc registered in Art/horizon.py.
  const az=radians(-11.70),alt=radians(22.55);
  const sunset=new T.Vector3(Math.sin(az)*Math.cos(alt),Math.sin(alt),-Math.cos(az)*Math.cos(alt));
  sun.target.position.set(0,0,-12);
  sun.position.copy(sun.target.position).addScaledVector(sunset,39);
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
  const board=await (await fetch('/Field/scene.json?map=5',{cache:'no-cache'})).json();
  const names=[...new Set(Object.values(board.materials).map(x=>x.surface).filter(Boolean))];
  const folders={};
  for (const [folder,file] of [['Campus','areas'],['Armory','arms']]){
    const manifest=await (await fetch('/Field/'+folder+'/'+file+'.json?map=6',{cache:'no-cache'})).json();
    for(const [n,spec] of Object.entries(manifest.meshes)){
      board.meshes[n]=spec;
      folders[n]=folder;
    }
  }
  // Skip the combined display meshes when rendering the articulated version.
  const meshNames=Object.keys(board.meshes).filter(n=>!['Carbine','SMG','Marksman'].includes(n));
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
      const path='/Field/'+(folders[n]||'Meshes')+'/'+n;
      const version=['Workshop','Bot','Outpost','Course','Urban','Range','Plaza','Arena'].includes(n)?4:['Hills','Silencer'].includes(n)?3:2;
      const ab=await fetch(path+'.hfm?art='+version);
      const raw=await new Response(ab.body.pipeThrough(new DecompressionStream('deflate'))).arrayBuffer();
      if(raw.byteLength!==board.meshes[n].bytes)throw Error('Malha incompleta: '+n);
      if(!['Hills','Plate'].includes(n)){
        const shade=await fetch(path+'_AO.hfm?art='+version);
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
  const contact=await loader.loadAsync('/Field/Textures/Contact.png?art=4');
  contact.flipY=false;
  contact.channel=1;
  for(const [name,m] of Object.entries(board.materials)){
    const paint=new T.Color(...m.tint);
    const mat=new T.MeshStandardMaterial({name,color:paint,metalness:m.metal,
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
  // Only the lower sky uses the panoramic view of the valley.
  // Planar cloud coordinates have no longitude seam or singularity overhead.
  const clearSky={value:0};
  mats.Vista=new T.MeshBasicMaterial({map:panorama,fog:false,side:T.DoubleSide});
  mats.Vista.onBeforeCompile=shader=>{
    Object.assign(shader.uniforms,{clearSky,cloudLayer:{value:clouds}});
    shader.vertexShader='varying vec3 skyRay;\n'+shader.vertexShader.replace(
      '#include <begin_vertex>','#include <begin_vertex>\n skyRay=position;');
    shader.fragmentShader=`
      varying vec3 skyRay;
      uniform sampler2D cloudLayer;
      uniform float clearSky;
    `+shader.fragmentShader.replace('#include <map_fragment>',`
      vec3 dir=normalize(skyRay);
      vec2 cloudUV=vec2(.5)+dir.xy*vec2(.225,-.44)/(1.+.76*max(0.,dir.z));
      vec3 overcast=texture2D(cloudLayer,cloudUV).rgb;
      vec3 vista=texture2D(map,vMapUv).rgb;
      float horizon=1.-smoothstep(0.,.83,dir.z);
      vec3 upper=mix(vec3(.062,.185,.462),vec3(.46,.48,.59),horizon);
      float density=smoothstep(.17,.68,1.-overcast.g);
      vec3 gold=mix(upper,vec3(.75,.64,.58),density*.42);

      // Across the valley, two forested ridges fade into evening haze.
      // Evaluate their silhouettes from direction, including at the rear seam.
      vec2 h=dir.xy/max(.0001,length(dir.xy));
      float front=smoothstep(.39,.64,dot(h,vec2(.2024,.9793)));
      float t=atan(h.x,dir.z>.9999?1.:-h.y);
      float grain=texture2D(cloudLayer,vec2(.5+.144*t,.43)).r-.65;
      float grain2=texture2D(cloudLayer,vec2(.5+.147*t,.61)).r-.65;
      // Forest canopy breaks the silhouette at two finer angular scales.
      float treeline=texture2D(map,vec2(.5+.122*t,.784)).g-.055;
      float crown=texture2D(map,vec2(.5+.147*t,.701)).g-.065;
      float high=.316+.154*treeline+.046*crown+.066*sin(4.*t+.6)+.031*sin(11.*t)+.054*grain+.008*sin(28.*t)+.013*grain2;
      float low=.222+.119*crown+.108*treeline+.054*sin(3.*t-.61)+.016*cos(14.*t)+.046*grain2+.012*grain;
      vec3 forest=texture2D(map,vec2(.5+.14*t,.77-.35*dir.z)).rgb;
      forest*=.75+3.7*texture2D(map,vec2(.5-.15*t,.87-.46*dir.z)).g;
      vec3 distant=mix(gold,vec3(.142,.186,.219)+forest*.64,1.-smoothstep(high-.002,high+.002,dir.z));
      vec3 foothills=mix(distant,vec3(.052,.078,.092)+forest,1.-smoothstep(low-.002,low+.002,dir.z));
      vec3 clear=mix(foothills,vista,front*smoothstep(.01,.145,vMapUv.y));
      diffuseColor.rgb*=mix(overcast,clear,clearSky);
    `);
  };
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
  const areas=['Village','Range','Urban','Course','Range','Arena','Workshop','Plaza'];
  // Static scenery stays in its authoring coordinates. Rebase the groups at
  // a gate so the player, weather, ballistics and audio share local metres.
  const sectors=origins.map(()=>{
    const group=new T.Group();
    stage.add(group);
    return group;
  });
  const objects={},fixturesBySector=[];
  for(const [i,name] of areas.entries()){
    const names=i===0?['Village','Outpost','Pickup','Palms','Stands']:[name];
    fixturesBySector[i]=names.map(id=>{
      const piece=id==='Range'&&i===4?objects.Range.clone():model(id);
      objects[i===4?'Mirante':id]=piece;
      sectors[i].add(piece);
      return piece;
    });
  }
  const glass=new T.Mesh(new T.BoxGeometry(2.06,14.04,.026),new T.MeshStandardMaterial({
    name:'Vidro',color:0x9ac5d4,transparent:true,opacity:.21,roughness:.17,depthWrite:false}));
  glass.position.set(0,1,4.17);
  sectors[6].add(glass);
  fixturesBySector[6].push(glass);
  objects.Hills=model('Hills');
  stage.add(objects.Hills);
  const plate=model('Plate'),door=model('Door');
  const doors=[door,door.clone()];
  doors.forEach((piece,i)=>{piece.position.set(-3.8+6*i,6,0);sectors[2].add(piece)});
  const rod=new T.CylinderGeometry(.027,.043,1,10);
  const steel=new T.MeshStandardMaterial({name:'Ferro',color:0x514739,metalness:.6,roughness:.63});
  const squad=createSquad(scene,stage,model);
  const plates=board.plates.map((p,i)=>{
    const piece=plate.clone();
    piece.position.set(...p);piece.userData.index=i;stage.add(piece);return piece;
  });
  const posts=plates.map(()=>{
    const prop=new T.Mesh(rod,steel);prop.name='Post';
    prop.rotation.x=Math.PI/2;
    stage.add(prop);
    return prop;
  });
  const portraits=kitStudio(renderer,scene.environment,model);
  const animateTools=makeTools(camera,model);
  const showGrenade=grenadeFX(scene,stage,model);
  const rig=createRig(model),weapon=rig.weapon;
  const flash=new T.PointLight(0xff9b32,0,3);
  weapon.add(flash);
  const viewModel=new T.Group();
  viewModel.add(weapon);camera.add(viewModel);
  const covers={};
  await Promise.all([...new Set(areas)].map(async area=>{
    const map=area==='Plaza'?new T.DataTexture(new Uint8Array([0]),1,1,T.RedFormat):
      await loader.loadAsync('/Field/Textures/'+(area==='Village'?'Abrigo':'Cover'+area)+'.png?map=4');
    map.flipY=false;
    map.minFilter=map.magFilter=T.NearestFilter;
    map.generateMipmaps=false;
    map.needsUpdate=true;
    covers[area]=map;
  }));
  const weather=makeWeather(scene,covers.Village);
  const [parking]=await Promise.all([loader.loadAsync('/Field/Textures/Parking.png'),weather.loadRunoff()]);
  const canopy=weather.cover.value;
  let repaintCover,coverDirty=false,coverAge=0;
  const impacts=createImpacts(scene);
  const trace=createTrace();
  const truck=createDamage(scene,objects.Pickup,()=>{
    trace.invalidate(objects.Pickup);
    coverDirty=true;
  });
  const scenery=[...fixturesBySector.flat(),...doors];
  for(const mesh of scenery)trace.prepare(mesh);
  const reflections=wetRoad(renderer,scene,mats.Rua,weapon,weather);
  const coating=coatedGlass(weapon,panorama);
  const direction=sunset.clone();
  for(const [n,material] of Object.entries(mats)){
    if(!n.startsWith('Car_'))weather.coat(material,board.materials[n].surface,n);
    if(n!=='Vista')scatter(material,direction,board.materials[n].two);
  }
  const lamps=[0,1,2,3].map(()=>{
    const lamp=new T.PointLight(0xffc383,0,9,1.8);
    stage.add(lamp);return lamp;
  });
  const fixtures={
    Village:[[-4,4,2.55],[4,8.4,2.55],[-3.5,19,2.5],[2,29,2.5]],
    Range:[[-2,.5,3.25],[2,.5,3.25],[-3,13,3.5],[3,22,3.5]],
    Urban:[[-3,9.5,2.7],[3,9.5,2.7],[-3,4.8,2.9],[3,4.8,2.9]],
    Course:[[0,3,3],[0,10,4.1],[0,16,3.5],[0,24,3.5]],
    Plaza:[[-74,-6,4],[-20,-6,4],[0,-6,4],[24,-6,4]],
    Arena:[[-5,5,4],[5,5,4],[-5,20,4],[5,20,4]],
    Workshop:[[-5.94,1.95,2.68],[-2.06,1.95,2.68],[-1.45,4.42,2.61],[1.45,4.42,2.61]]
  };

  let sunny=false,state=null,level=0,area='Village',climate=0,cycle=0;
  let bolt=0,storm=0,thunderAt=0,thunder=false,gun=0,quiet=false;
  let colliders=[],lane=0;
  // Freeze the expensive shadow pass between camera moves. Follow the
  // player along the avenue in overlapping strips instead of stretching it.
  function trackSun(x,y){
    if(x===sun.target.position.x&&-y===sun.target.position.z)return;
    sun.target.position.set(x,0,-y);
    sun.position.copy(sun.target.position).addScaledVector(sunset,39);
    renderer.shadowMap.needsUpdate=true;
  }
  const stormSky=new T.Color(.56,.645,.762);
  const smooth=(a,b,t)=>T.MathUtils.smoothstep(t,a,b);
  function atmosphere(){
    const r=weather.rain.value;
    // A full day lasts two minutes. Sunlight, fog and lamp levels blend
    // continuously, including during the automatic coastal squall.
    let dusk=climate===1?1:0, night=climate===2?1:0, fog=climate===3?1:0;
    if(climate===5){
      const elevation=Math.cos(cycle*Math.PI/60);
      dusk=1-smooth(.01,.58,Math.abs(elevation));
      night=1-smooth(-.52,.09,elevation);
      fog=smooth(86,90,cycle)*(1-smooth(92,102,cycle));
    }
    sunny=dusk>.18;
    const far=area==='Range';
    clearSky.value=dusk*(1.-r);
    mats.Vista.color.setRGB(1.16+dusk*.74,1.19+dusk*.06,1.25-dusk*.63);
    sun.color.set(0xfff5e6).lerp(new T.Color(0xffbb72),dusk);
    sun.intensity=.98+dusk*5.2;
    sun.shadow.radius=4-2.7*dusk;
    fill.intensity=.64-dusk*.26;
    fill.color.set(0xfff1dd).lerp(new T.Color(0xbfdcff),dusk);
    hemi.intensity=1.74-dusk*1.10;
    hemi.color.set(0xe9f1ff).lerp(new T.Color(0xc7d6ec),dusk);
    hemi.groundColor.set(0xe0c0a0).lerp(new T.Color(0xf4b581),dusk);
    scene.environmentIntensity=.45-dusk*.14;
    direction.copy(sunset).multiplyScalar(dusk);
    scene.fog.color.set(0xc7d8e6).lerp(new T.Color(0xf7bc82),dusk*.5);
    scene.fog.density=.0082+dusk*.0011;
    renderer.toneMappingExposure=1.24-dusk*.16;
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
    scene.fog.density+=fog*.047;
    if(far)scene.fog.density=Math.min(.0106,scene.fog.density*.42);
    scene.fog.color.lerp(new T.Color(0x849aa5),fog*.75).lerp(new T.Color(0x192a40),night);
    sun.color.lerp(new T.Color(0x8ab5ff),night);
    sun.intensity=sun.intensity*(1-.86*night)+3*bolt;
    hemi.color.lerp(new T.Color(0x829fe0),night);
    hemi.intensity=hemi.intensity*(1-.78*night)+bolt*2;
    hemi.groundColor.lerp(new T.Color(0x404c5e),night);
    fill.intensity*=1-.88*night;
    scene.environmentIntensity*=1-.8*night;
    mats.Vista.color.lerp(new T.Color(.026,.048,.107),night).multiplyScalar(1+bolt);
    mats.Luz.emissiveIntensity=board.materials.Luz.glow*(1.+r*2.5+night*6);
    for(const [i,lamp] of lamps.entries()){
      const inside=area==='Workshop'||(area==='Urban'&&i<2);
      lamp.intensity=(inside?4.9:0)+night*10+r*1.4;
      lamp.color.set(area==='Workshop'&&i>=2?0xd0f0ff:0xffbf77);
    }
  }
  function refresh(){atmosphere();renderer.shadowMap.needsUpdate=true;reflections.reset();state=null}
  function sky(index,instant=true){
    climate=index;cycle=storm=bolt=thunderAt=0;thunder=false;
    weather.set(index===4,instant);refresh();
  }
  function lighting(){sky(climate===1?0:1);return sunny}
  function setRain(on,instant=false){sky(0,instant);weather.set(on,instant);refresh()}
  function updateSky(seconds){
    if(climate===5){
      cycle=(cycle+seconds)%120;
      weather.set(cycle>66 && cycle<87);
    }
    const oldBolt=bolt;
    if((climate===4||climate===5)&&weather.rain.value>.75){
      storm+=seconds;
      bolt=Math.max(0,bolt-5.4*seconds);
      if(storm>=3.3){
        bolt=1;thunderAt=1.12;
        storm=-7.2-Math.sin(cycle+weather.time.value)*2.1;
      }
    }else bolt=0;
    if(thunderAt>0 && (thunderAt-=seconds)<=0)thunder=true;
    const change=weather.advance(seconds);
    if(change||climate===5||oldBolt!==bolt){
      atmosphere();
      if((change && (weather.rain.value===0||weather.rain.value===1)) ||
        (climate===5&&Math.floor(cycle/3)!==Math.floor((cycle-seconds)/3)))reflections.reset();
      return true;
    }
    return false;
  }
  function climateState(){
    const event={rain:weather.rain.value,thunder,drips:weather.drips};
    thunder=false;return event;
  }
  function location(index,restart=true){
    level=index;area=areas[index];
    const [x,y]=origins[index];
    sectors.forEach((sector,i)=>sector.position.set(origins[i][0]-x,origins[i][1]-y,0));
    fixtures[area].forEach((p,i)=>lamps[i].position.set(...p));
    weather.location(area,covers[area]);
    if(restart){
      impacts.clear();
      truck.clear();
      coverDirty=false;coverAge=0;
    }else{
      impacts.clearDebris();
      if(area==='Village'&&repaintCover)coverDirty=true;
    }
    for(const d of doors)d.rotation.z=0;
    for(const m of [...plates,...posts])m.visible=false;
    squad.reset();
    lane=NaN;
    refresh();
  }
  function districts(p){
    const avenue=level===7;
    const strip=avenue?Math.round(p.x/10)*10:0;
    if(strip===lane)return;
    lane=strip;
    trackSun(strip,avenue?-6:level===6?5:12);
    for(const [i,list] of fixturesBySector.entries()){
      // The tall continuous facades occlude parallel training lanes.
      // The plaza and both halves of the firing hall share sight lines.
      const visible=i===level||i===7||(avenue&&Math.abs(origins[i][0]-strip)<38)
        ||((level===5||level===6)&&(i===5||i===6));
      for(const m of list)m.visible=visible;
    }
    for(const d of doors)d.visible=objects.Urban.visible;
    colliders=[...plates,...posts,...scenery.filter(o=>o.visible)];
  }
  function training(enabled){
    objects.Stands.visible=enabled&&level===0;
    plates.forEach(m=>m.visible=enabled&&level===0);
    renderer.shadowMap.needsUpdate=true;reflections.reset();
  }
  function equip(index,suppressed){
    gun=index;quiet=!!suppressed;
    rig.equip(gun);
    const barrel=[.700,.570,.910][gun];

    flash.position.set(0,-.097,-barrel-(quiet?.17:0));
    state=null;
  }
  function sync(p){
    if(p.stage!==level)location(p.stage,false);
    districts(p);
    squad.sync(p);
    if(p.gun!==gun||!!p.quiet!==quiet)equip(p.gun,p.quiet);
    weapon.visible=!p.tour&&level!==3&&!p.slash&&!p.heal&&!p.toss;
    const approach=level===7&&objects.Village.visible;
    objects.Stands.visible=!p.tour&&(level===0||approach);
    if(level===2){
      for(const [i,d] of doors.entries()){
        const angle=(i?p.doorB:p.doorA)*Math.PI/2;
        if(d.rotation.z!==angle){d.rotation.z=angle;state=null;renderer.shadowMap.needsUpdate=true}
      }
    }
    if(level===5){state=null;return}
    for(const [i,m] of plates.entries()){
      const item=approach?{x:board.plates[i][0],y:board.plates[i][1],z:board.plates[i][2],alive:true,scale:1}:p.marks[i];
      const live=!!item?.alive;
      if(m.visible!==live){state=null;reflections.reset()}
      m.visible=live;
      const support=posts[i];
      support.visible=live&&[1,2,4].includes(level);
      if(!live)continue;
      m.position.set(item.x,item.y,item.z);
      m.scale.setScalar(item.scale);
      if(level===1||level===6&&item.flash!==m.userData.flash)state=null;
      m.userData.flash=item.flash;
      m.rotation.x=level===6?-item.flash*1.6:0;
      if(support.visible){
        support.position.set(item.x,item.y+.06,item.z*.5);
        support.scale.set(item.scale,item.z,item.scale);
      }
    }
  }
  location(0);districts({x:0});training(true);equip(0,false);
  function showWeapon(visible){weapon.visible=visible;state=null}
  // Read a single texel from the same wind-projected shelter map as rain.
  // A puddle outdoors shouldn't make the floor or furniture inside wet.
  const sample=document.createElement('canvas');
  sample.width=sample.height=1;
  const ctx=sample.getContext('2d',{willReadFrequently:true});
  function exposure({x,y,z}){
    if(!weather.rain.value)return 0;
    const img=weather.cover.value.image;
    const u=Math.floor((x+y*.16+8)*img.width/16);
    const v=Math.floor((-z+y*.05+7)*img.height/44);
    if(u<0||u>=img.width||v<0||v>=img.height)return 0;
    if(!img.data)ctx.drawImage(img,u,v,1,1,0,0,1,1);
    const code=img.data?img.data[v*img.width+u]:ctx.getImageData(0,0,1,1).data[0];
    const h=16*(code/255)**2;
    return weather.rain.value*(1-T.MathUtils.smoothstep(h-y,.15,1.12));
  }
  function shoot(core,onImpact){
    const contact=trace.cast(camera,level===5?[...squad.colliders,...colliders]:colliders,level===4,core);
    if(!contact)return -1;
    const {hit,direction}=contact;
    const target=level===7?-1:(hit.object.userData.index??-1);
    const wet=exposure(hit.point);
    const damage=hit.object===objects.Pickup?truck.hit(hit,direction):null;
    if(level===5&&target>=0)hit.skipMark=true;
    const kind=impacts.hit(hit,direction,wet,gun,damage);
    if(damage){
      renderer.shadowMap.needsUpdate=true;
      reflections.reset();
    }
    if(kind)onImpact?.(kind,hit,target,wet,damage);
    state=null;
    return target;
  }
  function strike(p,yaw,pitch){
    sync(p);
    stage.updateMatrixWorld(true);
    const eye=new T.Vector3(p.x,p.z+p.eye,-p.y);
    const direction=new T.Vector3(Math.sin(yaw)*Math.cos(pitch),Math.sin(pitch),-Math.cos(yaw)*Math.cos(pitch));
    const first=trace.castFrom(eye,direction,2.1,level===5?[...squad.colliders,...colliders]:colliders);
    if(!first)return {index:-1,distance:0};
    // Only the closest triangle can receive the strike. Armor plates and
    // walls block it, but a knife does not leave a bullet crater.
    return {index:first.object.userData.index??-1,distance:first.distance};
  }
  function resolveShots(core,p,onShot,onImpact){
    if(p.stage!==5||!p.incoming.length)return;
    sync(p);
    stage.updateMatrixWorld(true);
    const eye=new T.Vector3(p.x,p.eye+p.z,-p.y);
    for(const [i,event] of p.incoming.entries()){
      const {x,y,z,aimX,aimY,aimZ,onTarget,gun}=event;
      const from=new T.Vector3(x,z,-y);
      const heading=new T.Vector3(aimX,aimZ,-aimY).sub(from);
      const range=onTarget?heading.length():95;
      heading.normalize();
      const hit=trace.castFrom(from,heading,range,scenery);
      core.resolveEnemy(i,+!hit);
      onShot?.(event,!hit&&onTarget);
      squad.tracer(from,heading,hit?.distance??range);
      if(hit){
        const wet=exposure(hit.point);
        const kind=impacts.hit(hit,heading,wet,gun);
        hit.distance=eye.distanceTo(hit.point);
        if(kind)onImpact?.(kind,hit,-1,wet,null);
      }
    }
    state=null;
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

  let wasMoving=false,shadowAge=0,arenaAge=0,remaining=0;
  function frame(p,seconds=0){
    if(p.marks)sync(p);
    weather.follow(p.x,p.y);
    if(level===5){
      arenaAge+=seconds;
      if(arenaAge>=.12||remaining!==p.hits){
        arenaAge=0;
        remaining=p.hits;
        renderer.shadowMap.needsUpdate=true;
      }
    }
    const change=updateSky(seconds);
    const debris=impacts.advance(seconds);
    const tracer=squad.advance(seconds);
    const moving=truck.advance(seconds);
    if(coverDirty&&weather.rain.value>0&&area==='Village'){
      coverAge+=seconds;
      if(!moving||coverAge>=.12||weather.cover.value===canopy){
        repaintCover??=movableCover(objects.Pickup,canopy,parking);
        weather.cover.value=repaintCover();
        coverDirty=false;coverAge=0;
      }
    }
    // Limit costly secondary views during suspension travel. Always refresh
    // once at rest so the parked truck's shadow and reflection stay aligned.
    if(moving||wasMoving){
      shadowAge+=seconds;
      if(!moving||shadowAge>=.15){
        renderer.shadowMap.needsUpdate=true;
        reflections.reset();
        shadowAge=0;
      }
      wasMoving=moving;
    }
    const key=[camera.aspect,p.x,p.y,p.z,p.eye,p.zoom,p.yaw,p.pitch,p.aim.toFixed(3),p.recoil.toFixed(3),p.bob,p.step,p.reload,p.attach,p.slash,p.heal,p.toss,p.fuse,p.blast,canvas.width,canvas.height].join('|');
    if(key===state&&!renderer.shadowMap.needsUpdate&&!change&&!debris&&!tracer&&!moving&&!weather.rain.value)return;
    state=key;
    const {x,y,z,yaw,pitch,aim,recoil}=p;
    camera.position.set(x,(p.eye??1.64)+z,-y);
    objects.Hills.position.set(x,y,camera.position.y);
    camera.rotation.set(pitch,-yaw,0,'YXZ');
    const magnification=1+aim*((p.zoom||2)-1);
    const viewport=Math.max(1.12,camera.aspect);
    camera.fov=2*180/Math.PI*Math.atan(Math.tan(radians((88+recoil*.65)*.5))/magnification/viewport);
    // Keep the housing at a constant apparent size. The optical adjustment
    // changes the field of view through the sight, not the distance to the eye.
    const eyeRelief=(gun===0?2.62:3.02)*1.78*Math.min(1,camera.aspect)/viewport;
    const modelScale=gun===1?1:(1+aim*(eyeRelief-1))/magnification;
    viewModel.scale.set(modelScale,modelScale,1);
    camera.updateProjectionMatrix();
    rig.animate({...p,quiet},camera.aspect);
    animateTools(p,camera.aspect);
    showGrenade(p,camera);
    flash.intensity=recoil>.62?(quiet?.8:7):0;
    camera.updateMatrixWorld(true);
    coating(p,sunny);
    if(area==='Village')reflections(camera);
    renderer.render(scene,camera);
  }
  renderer.shadowMap.needsUpdate=true;
  return {board,portraits,shoot,strike,resolveShots,training,frame,resize,lighting,showWeapon,setRain,sky,climateState,location,sync};
}
