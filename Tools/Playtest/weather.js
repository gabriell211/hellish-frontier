import * as T from '/node_modules/three/build/three.module.js';

// Each layer has one incoming drop per cell. Use a new site after every
// impact. Both passes ask for the same site, phase and shelter intersection.
const layers=[[2.72,0],[3.4,19.43],[2.19,58.3]];
const paths=`
  vec3 rainHash(vec2 p){
    vec3 h=fract(p.xyx*vec3(.1031,.1030,.0973));
    h+=dot(h,h.yzx+33.33);
    return fract((h.xxy+h.yzz)*h.zyx);
  }
  struct Drop { vec2 base; float floorZ; float phase; float age; vec3 seed; };
  Drop dropAt(vec2 cell, float scale, float offset, float incoming){
    vec3 initial=rainHash(cell+vec2(offset+2.2,3.7));
    float rate=.49+.221*initial.x;
    float clock=time*rate+initial.y;
    vec3 seed=rainHash(cell+vec2(17.4,5.31)*(floor(clock)+incoming)+offset);
    vec2 base=(cell+.26+.48*seed.xy-offset)/scale;
    vec2 site=(base+vec2(8.,7.))/vec2(16.,44.);
    float coverZ=textureLod(cover,site,0.).r;
    return Drop(base,16.*coverZ*coverZ,fract(clock),fract(clock)/rate,seed);
  }
`;

// Static wind-slanted trajectories use the same projection as Art/shelter.py.
export function makeWeather(scene, shelter) {
  const time={value:0}, rain={value:0}, cover={value:shelter};
  let target=0;
  const geometry=new T.InstancedBufferGeometry();
  const corners=[], triangles=[], sites=[];
  // One slender streak and three smaller spray beads share a single draw call.
  for(let k=0;k<4;k++){
    for(const [x,y] of [[-1,-1],[1,-1],[1,1],[-1,1]])corners.push(x,y,k);
    for(const index of [0,1,2,2,3,0])triangles.push(k*4+index);
  }
  geometry.setIndex(triangles);
  geometry.setAttribute('position',new T.Float32BufferAttribute(corners,3));
  for(const [scale,offset] of layers){
    for(let i=Math.floor(-8*scale+offset);i<8*scale+offset;i++){
      for(let j=Math.floor(-7*scale+offset);j<37*scale+offset;j++){
        sites.push(i,j,scale,offset);
      }
    }
  }
  geometry.instanceCount=sites.length/4;
  geometry.setAttribute('cell',new T.InstancedBufferAttribute(new Float32Array(sites),4));
  const material=new T.ShaderMaterial({
    uniforms:{time,rain,cover},
    transparent:true,depthWrite:false,side:T.DoubleSide,forceSinglePass:true,
    vertexShader:`
      attribute vec4 cell;
      uniform float time,rain;
      uniform sampler2D cover;
      varying vec2 band;
      varying float light,kind;
      ${paths}
      void main(){
        kind=position.z;
        band=position.xy;
        light=0.;
        gl_Position=vec4(2.,2.,2.,1.);
        Drop drop=dropAt(cell.xy,cell.z,cell.w,kind==0.?1.:0.);
        float top=drop.floorZ;
        if(top>13.8)return;
        vec4 eye;
        if(kind==0.){
          float z=mix(14.,top,drop.phase)+(position.y*.5+.5)*(.118+.144*drop.seed.z);
          vec2 p=drop.base-z*vec2(.16,.05);
          eye=viewMatrix*vec4(p.x,z,-p.y,1.);
          float dist=-eye.z;
          float fade=smoothstep(.54,1.64,dist)*(1.-smoothstep(8.,28.,dist));
          eye.x+=position.x*(.0016+max(0.,dist)*.00089);
          light=rain*fade*(.15+.38*drop.seed.z);
        }else{
          // The last drop has reached this exact location. Launch three
          // short ballistic arcs in metres and seconds, then retire each bead.
          float age=drop.age;
          float speed=.54+.54*fract(drop.seed.x+kind*.37);
          float height=age*(speed-4.905*age);
          if(height<0.)return;
          float angle=6.283185*drop.seed.y+kind*2.39996;
          vec2 p=drop.base-top*vec2(.16,.05);
          p+=age*vec2(cos(angle),sin(angle))*(.22+.39*drop.seed.z);
          eye=viewMatrix*vec4(p.x,top+.004+height,-p.y,1.);
          float dist=-eye.z;
          if(dist>12. || dist<.24)return;
          float fade=(1.-smoothstep(4.,12.,dist))*(1.-smoothstep(.08,.22,age));
          float radius=.0038+.0022*drop.seed.z+.00055*dist;
          eye.xy+=position.xy*radius*vec2(1.,1.+1.7*abs(speed-9.81*age));
          light=rain*fade*(.57+.31*drop.seed.z);
        }
        gl_Position=projectionMatrix*eye;
      }`,
    fragmentShader:`
      varying vec2 band; varying float light,kind;
      void main(){
        float s=band.y*.5+.5;
        float mask=kind==0.?(1.-abs(band.x))*smoothstep(0.,.15,s)*(1.-smoothstep(.19,1.,s)):
                             1.-smoothstep(.11,1.,length(band));
        gl_FragColor=vec4(.78,.874,.943,light*mask);
      }`
  });
  const shower=new T.Mesh(geometry,material);
  shower.renderOrder=3;
  shower.frustumCulled=false;
  shower.visible=false;
  // The reflected view samples the buildings, not a second layer of rain.
  shower.layers.set(1);
  scene.add(shower);

  function coat(mat, surface) {
    const plant=surface==='Folha';
    const strength=({Portal:.42,Cedro:.45,Tabua:.28,Coqueiro:.38,Casca:.38,
      Reboco:.22,Cantaria:.45,Folha:.47,Tijolo:.33,OlivaCaixa:.32,Juta:.2,Liga:.26})[surface];
    if(!strength)return;
    const base=mat.onBeforeCompile, key=mat.customProgramCacheKey();
    mat.customProgramCacheKey=()=>key+'-' + surface + '-weather';
    mat.onBeforeCompile=s=>{
      base(s);
      Object.assign(s.uniforms,{rain,time,cover});
      s.vertexShader='uniform float rain,time; varying vec3 street;\n'+s.vertexShader.replace(
        '#include <begin_vertex>',`
          #include <begin_vertex>
          street=position;
          ${plant?`
          // A travelling gust displaces fronds in phase with their neighbours.
          float phase=position.x*.71+position.y*.31+position.z*.51;
          float breeze=sin(phase+time*2.38)+.53*sin(1.93*phase-time*3.67);
          float reach=smoothstep(.06,.52,position.z)*(.021+.067*smoothstep(4.,8.,position.z));
          float tip=sin(time*5.7+phase*3.1)*clamp(vMapUv.y,0.,1.);
          transformed+=vec3(1.,.34,-.26)*rain*reach*(breeze+tip*.25);
          `:''}
        `);
      s.fragmentShader='uniform float rain; uniform sampler2D cover; varying vec3 street;\n'+
        s.fragmentShader.replace('#include <metalnessmap_fragment>',`
          #include <metalnessmap_fragment>
          vec2 rainSite=(street.xy+street.z*vec2(.16,.05)+vec2(8.,7.))/vec2(16.,44.);
          float height=texture2D(cover,rainSite).r;
          float exposed=1.-smoothstep(.15,1.12,height*height*16.-street.z);
          float damp=rain*(.13+.87*exposed);
          roughnessFactor=mix(roughnessFactor,.115,damp*${strength.toFixed(2)});
          diffuseColor.rgb*=1.-vec3(.26,.23,.22)*damp;
        `);
    };
  }

  function set(enabled,instant=false){
    target=enabled?1:0;
    if(instant)rain.value=target;
    shower.visible=rain.value>0;
  }
  function advance(dt){
    const old=rain.value;
    const step=Math.min(Math.max(dt,0),.25)*.63;
    rain.value+=T.MathUtils.clamp(target-old,-step,step);
    shower.visible=rain.value>0;
    if(shower.visible)time.value=(time.value+dt)%3600;
    return rain.value!==old;
  }
  const waves=layers.map(([scale,offset])=>
    `impact(metres,${scale.toFixed(2)},${offset.toFixed(2)})`).join('+');
  return {rain,cover,time,set,advance,coat,paths,waves};
}
