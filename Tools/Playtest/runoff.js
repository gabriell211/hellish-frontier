import * as T from '/node_modules/three/build/three.module.js';

// Shared between the blade vertices and water clinging to the moving tips.
export const breeze=`
  vec3 deflection(vec3 p,float tip,float clock){
    float phase=dot(p,vec3(.71,.31,.51));
    float gust=sin(phase+clock*2.38)+.53*sin(1.93*phase-clock*3.67);
    float reach=smoothstep(.06,.52,p.z)*(.018+.052*smoothstep(4.,8.,p.z));
    float flutter=sin(clock*5.7+phase*3.1)*tip;
    return vec3(1.,.34,-.26)*reach*(gust+flutter*.25);
  }
`;

// One draw per active location. Anchors are in the same metric space as the
// HFM meshes. A is uphill, B is the lip or leaf tip, C the first lower contact.
function particles(rows,material){
  const geo=new T.InstancedBufferGeometry();
  const pos=[],index=[];
  for(let part=0;part<7;part++){
    const slices=part===1?5:1;
    for(let i=0;i<=slices;i++){
      const j=pos.length/3;
      for(const x of [-1,1])pos.push(x,2*i/slices-1,part);
      if(i)for(const k of [-2,-1,1,1,0,-2])index.push(j+k);
    }
  }
  geo.setIndex(index);
  geo.setAttribute('position',new T.Float32BufferAttribute(pos,3));
  const drips=[];
  const data=new Float32Array(rows.length*11);
  rows.forEach(([a,b,c,leaf,seed],i)=>{
    data.set([...a,...b,...c,leaf,seed],i*11);
    if(c[2]<.32)drips.push([c[0],c[1],leaf?'leaf':'roof']);
  });
  const packed=new T.InstancedInterleavedBuffer(data,11);
  for(const [name,n,offset] of [['uphill',3,0],['lip',3,3],['contact',3,6],['typeSeed',2,9]])
    geo.setAttribute(name,new T.InterleavedBufferAttribute(packed,n,offset));
  geo.instanceCount=rows.length;
  const mesh=new T.Mesh(geo,material);
  mesh.visible=false;
  mesh.frustumCulled=false;
  mesh.renderOrder=4;
  mesh.layers.set(1);
  return {mesh,drips};
}

const vertexShader=`
  uniform float rain,time;
  attribute vec3 uphill,lip,contact;
  attribute vec2 typeSeed;
  varying vec2 patchUV;
  varying float passKind,light,pulse;
  ${breeze}
  vec3 world(vec3 p){return vec3(p.x,p.z,-p.y);}
  void main(){
    patchUV=position.xy;
    passKind=position.z;
    pulse=0.;
    light=0.;
    gl_Position=vec4(2.,2.,2.,1.);
    float leaf=typeSeed.x,seed=typeSeed.y;
    vec3 slope=normalize(lip-uphill);
    vec3 v=slope*mix(.53,.04,leaf);
    float height=lip.z-contact.z;
    float fall=(v.z+sqrt(v.z*v.z+19.62*height))/9.81;
    float waiting=mix(.12+.34*seed,.64+1.78*seed,leaf);
    float period=waiting+fall+.185;
    float t=mod(time+fract(seed*47.91)*period,period)-waiting;
    float y=position.y*.5+.5;
    vec3 p;
    float width,stretch=1.;
    vec3 velocity=vec3(0.,0.,1.);
    float shade=mix(.93,.74,leaf);
    if(passKind<1.5){
      if(leaf>.5)return;
      // A thin mobile film in the valley, continuing as a short narrowing
      // thread over the edge before the stream breaks into separate drops.
      float head=sin((7.+seed*3.)*time+seed*145.);
      if(passKind<.5){
        p=mix(uphill,lip,y);
        pulse=13.*time-y*length(lip-uphill)*18.+seed*145.;
        width=.006+.006*seed;
        shade*=smoothstep(0.,.22,y)*(.58+.23*head);
      }else{
        float feed=.44+.29*head+.27*sin(3.14*time+seed*68.);
        float dt=y*min(fall*.88,.071+.199*feed+.113*seed*seed);
        p=lip+v*dt+4.905*vec3(.16,.05,-1.)*dt*dt;
        pulse=17.*time-y*14.+seed*145.;
        width=mix(.011,.0024,y)*(.67+.51*feed+.13*sin(pulse));
        shade*=(1.-smoothstep(.46,1.,y))*(.5+.43*feed);
      }
      p+=normalize(vec3(-slope.y,slope.x,0.))*width*position.x;
    }else if(passKind<2.5){
      if(t>fall)return;
      float age=max(t,0.), f=age/fall;
      float swell=smoothstep(-min(waiting,.51),.0,t);
      // The quadratic reaches the baked surface exactly. A moving leaf
      // transfers its release position but cannot drag a detached bead.
      vec3 drift=contact-lip-v*fall;
      p=lip+v*age+drift*f*f;
      velocity=v+2.*drift*f/fall;
      if(leaf>.5)p+=deflection(lip,1.,time-age)*rain*(1.-f*f);
      p.z-=.008*swell*(1.-f);
      width=(.005+.004*seed)*swell;
      stretch=1.22+min(7.8,length(velocity)*.95);
      shade*=swell;
    }else if(passKind>5.5){
      // Short-lived concentric wavelets where runoff reaches flat paving.
      float age=t-fall;
      if(age<0.||contact.z>.01)return;
      pulse=age/.185;
      width=.072+.046*seed;
      p=contact+vec3(width*position.xy,.007);
      shade*=.51*(1.-pulse);
    }else{
      float age=t-fall;
      if(age<0.)return;
      float speed=.48+.43*fract(seed*36.7+passKind*.314);
      float rise=age*(speed-4.905*age);
      if(rise<0.)return;
      float a=seed*125.+passKind*2.39996;
      vec2 lateral=vec2(cos(a),sin(a))*(.22+.47*seed);
      p=contact+vec3(lateral*age,.005+rise);
      velocity=vec3(lateral,speed-9.81*age);
      width=.0034+.0019*seed;
      stretch=1.05+abs(velocity.z);
      shade*=1.-smoothstep(.05,.18,age);
    }
    vec4 eye=viewMatrix*vec4(world(p),1.);
    float depth=-eye.z;
    if(depth<.08||depth>20.)return;
    if(passKind>1.5&&passKind<5.5){
      vec2 axis=(mat3(viewMatrix)*world(velocity)).xy;
      axis=length(axis)>.001?normalize(axis):vec2(0.,1.);
      float radius=width*(1.+.108*depth);
      eye.xy+=radius*(vec2(axis.y,-axis.x)*position.x+axis*position.y*stretch);
    }
    light=rain*shade*(1.-smoothstep(8.,20.,depth));
    gl_Position=projectionMatrix*eye;
  }
`;
const fragmentShader=`
  varying vec2 patchUV;
  varying float passKind,light,pulse;
  void main(){
    vec2 uv=patchUV;
    if(passKind<1.5){
      float x=abs(uv.x+.15*sin(pulse));
      float line=(1.-smoothstep(.15,1.,x))*(.71+.29*sin(pulse));
      gl_FragColor=vec4(.78,.88,.95,light*line);
    }else if(passKind>5.5){
      float d=length(uv)-pulse;
      float wave=1.-smoothstep(.018,.095,abs(d));
      wave+=.42*(1.-smoothstep(.015,.073,abs(d+.22)));
      gl_FragColor=vec4(.67,.82,.96,light*wave);
    }else{
      float dist=length(uv);
      float glint=1.-smoothstep(.13,.52,length(uv-vec2(-.24,.35)));
      float rim=smoothstep(.49,.78,dist);
      float alpha=(1.-smoothstep(.69,1.,dist))*(.51+.3*rim+.42*glint);
      gl_FragColor=vec4(vec3(.62,.77,.89)+.25*rim+glint,light*alpha);
    }
  }
`;

export async function readRunoff(scene,time,rain){
  const loader=new T.TextureLoader();
  const [canopy,atlas]=await Promise.all(['Canopy','Runoff'].map(name=>
    loader.loadAsync('/Field/Textures/'+name+'.png?map=4')));
  canopy.flipY=false;
  canopy.generateMipmaps=false;
  canopy.minFilter=canopy.magFilter=T.NearestFilter;
  const canvas=document.createElement('canvas');
  const width=canvas.width=atlas.image.width,height=canvas.height=atlas.image.height;
  if(width!==7)throw Error('Invalid runoff atlas');
  const ctx=canvas.getContext('2d');
  ctx.drawImage(atlas.image,0,0);
  const pixels=ctx.getImageData(0,0,width,height).data;
  atlas.dispose();
  const groups={Village:[],Urban:[],Range:[],Course:[]},areas=Object.keys(groups);
  for(let i=0;i<pixels.length;i+=28){
    const xyz=k=>[16,8,1].map((origin,j)=>
      (256*pixels[i+k+j]+pixels[i+k+j+4])*.001-origin);
    groups[areas[pixels[i+24]]].push([xyz(0),xyz(8),xyz(16),pixels[i+25],(pixels[i+26]+.5)/256]);
  }
  const material=new T.ShaderMaterial({uniforms:{time,rain},vertexShader,fragmentShader,
    transparent:true,depthWrite:false,side:T.DoubleSide,forceSinglePass:true});
  const locations={};
  for(const name of areas){
    const part=locations[name]=particles(groups[name],material);
    scene.add(part.mesh);
  }
  return {locations,canopy};
}
