import * as T from '/node_modules/three/build/three.module.js';
import {breeze,readRunoff} from './runoff.js';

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
  const shift={value:new T.Vector2()};
  const material=new T.ShaderMaterial({
    uniforms:{time,rain,cover,shift},
    transparent:true,depthWrite:false,side:T.DoubleSide,forceSinglePass:true,
    vertexShader:`
      attribute vec4 cell;
      uniform vec2 shift;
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
        Drop drop=dropAt(cell.xy+floor(shift*cell.z),cell.z,cell.w,kind==0.?1.:0.);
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

  let runoff,active,area='Village';
  const noDrips=[];
  function location(name,shelter){
    if(active)active.mesh.visible=false;
    area=name;
    cover.value=area==='Village'&&runoff?runoff.canopy:shelter;
    active=runoff?.locations[area];
    if(active)active.mesh.visible=shower.visible;
  }
  async function loadRunoff(){
    runoff=await readRunoff(scene,time,rain);
    location(area,cover.value);
  }

  function coat(mat, surface, name) {
    const plant=surface==='Folha', tile=name==='Telha';
    const strength=tile ? .71 : ({Portal:.42,Cedro:.45,Tabua:.28,Coqueiro:.38,Casca:.38,
      Reboco:.22,Cantaria:.45,Folha:.56,Tijolo:.33,OlivaCaixa:.32,Juta:.2,Liga:.26})[surface];
    if(!strength)return;
    const base=mat.onBeforeCompile, key=mat.customProgramCacheKey();
    mat.customProgramCacheKey=()=>key+'-' + (tile?'clay':surface) + '-weather';
    mat.onBeforeCompile=s=>{
      base(s);
      Object.assign(s.uniforms,{rain,time,cover});
      const vertex=plant?`
        uniform sampler2D cover;
        ${paths}
        ${breeze}
      `:'';
      const movement=plant?`
        if(rain>0.){
          float tip=(vMapUv.y>=0.&&vMapUv.y<=1.)?vMapUv.y:1.;
          transformed+=rain*deflection(position,tip,time);
          // Reuse the first layer's exact incoming site and time. A leaf
          // yields under that impact and rebounds in a damped oscillation.
          vec3 eye=cameraPosition-vec3(position.x,position.z,-position.y);
          if(dot(eye,eye)<90.){
            vec2 site=position.xy+position.z*vec2(.16,.05);
            Drop hit=dropAt(floor(site*2.72),2.72,0.,0.);
            if(hit.age<.39){
              vec3 delta=vec3(site-hit.base,.42*(position.z-hit.floorZ));
              float falloff=1.-smoothstep(.02,.22,length(delta));
              float kick=sin(hit.age*43.)*exp(-hit.age*9.)*falloff;
              transformed+=rain*vec3(.009,.004,-.043)*kick*(.2+.8*tip);
            }
          }
        }
      `:'';
      s.vertexShader='uniform float rain,time; varying vec3 street;\n'+vertex+s.vertexShader.replace(
        '#include <begin_vertex>',`
          #include <begin_vertex>
          street=position;
          ${movement}
        `);
      s.fragmentShader='uniform float rain,time; uniform sampler2D cover; varying vec3 street;\n'+
        s.fragmentShader.replace('#include <metalnessmap_fragment>',`
          #include <metalnessmap_fragment>
          vec2 rainSite=(street.xy+street.z*vec2(.16,.05)+vec2(8.,7.))/vec2(16.,44.);
          float height=texture2D(cover,rainSite).r;
          float exposed=1.-smoothstep(.15,1.12,height*height*16.-street.z);
          float damp=rain*${plant?'(.31+.69*exposed)':'(.13+.87*exposed)'};
          roughnessFactor=mix(roughnessFactor,.115,damp*${strength.toFixed(2)});
          diffuseColor.rgb*=1.-vec3(.26,.23,.22)*damp;
        `);
      if(!plant&&!tile)return;
      // Metric droplets are attached to the undeformed blade. The same
      // hemisphere perturbs the PBR normal and provides a small sky highlight.
      s.fragmentShader=s.fragmentShader.replace('#include <normal_fragment_maps>',`
        #include <normal_fragment_maps>
        float highlight=0.;
        float pixel=max(length(dFdx(street)),length(dFdy(street)));
        if(rain>0.&&vViewPosition.z<6.&&pixel<.014){
          float density=${plant?'43.':'37.'};
          vec3 grain=street*density;
          vec3 hash=fract(floor(grain)*vec3(.1031,.103,.0973));
          hash+=dot(hash,hash.zyx+33.33);
          hash=fract((hash.xxy+hash.yzz)*hash.zyx);
          float age=fract(time*(.29+.31*hash.z)+hash.x);
          vec3 bead=fract(grain)-.32-.36*hash;
          bead.z+=.16*age*age;
          float radius=(.128+.139*hash.y)*(.63+.37*smoothstep(0.,.26,age));
          float d=length(bead)/radius;
          float mask=damp*(1.-smoothstep(.62,1.,d))*(1.-smoothstep(.84,1.,age));
          // Sub-pixel beads should read as sheen, not sparkling noise.
          mask*=smoothstep(.34,1.46,radius/max(.001,pixel*density));
          vec3 offset=mat3(viewMatrix)*vec3(bead.x,bead.z,-bead.y)/radius;
          normal=normalize(normal+offset*(mask*.87));
          roughnessFactor=mix(roughnessFactor,.065,mask);
          float sky=1.-smoothstep(.07,.49,length(offset.xy-vec2(-.22,.28)));
          float fresnel=1.-max(0.,dot(normal,normalize(vViewPosition)));
          highlight=mask*(.028+sky*.49+fresnel*fresnel*.19);
        }
      `).replace('#include <opaque_fragment>',`
        outgoingLight+=vec3(.71,.86,1.)*highlight;
        #include <opaque_fragment>
      `);
    };
  }
  function follow(x,y){
    // Shift by whole drop cells, keeping their trajectories fixed in world
    // space as the player runs the length of the uncovered central square.
    if(area==='Plaza')shift.value.set(x,y-10);
    else shift.value.set(0,0);
  }
  function set(enabled,instant=false){
    target=enabled?1:0;
    if(instant)rain.value=target;
    shower.visible=rain.value>0;
    if(active)active.mesh.visible=shower.visible;
  }
  function advance(dt){
    const old=rain.value;
    const step=Math.min(Math.max(dt,0),.25)*.63;
    rain.value+=T.MathUtils.clamp(target-old,-step,step);
    shower.visible=rain.value>0;
    if(active)active.mesh.visible=shower.visible;
    if(shower.visible)time.value=(time.value+dt)%3600;
    return rain.value!==old;
  }
  const waves=layers.map(([scale,offset])=>
    `impact(metres,${scale.toFixed(2)},${offset.toFixed(2)})`).join('+');
  return {rain,cover,time,set,follow,advance,coat,paths,waves,loadRunoff,location,
    get drips(){return active?.drips||noDrips}};
}
