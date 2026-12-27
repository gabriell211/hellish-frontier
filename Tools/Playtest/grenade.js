import * as T from '/node_modules/three/build/three.module.js';

// The shared simulation owns the flight, contact points and damage. All
// particles sample its clock, so pausing and inspecting the map freeze them.
const vertex=`
  uniform float age;
  attribute vec4 seed;
  varying vec2 q;
  varying float variant;
  varying float heat;
  void main(){
    q=uv*2.-1.;
    variant=seed.w;
    float dust=step(.60,variant);
    float t=max(0.,age-.036*variant);
    float spread=1.-exp(-t*10.);
    vec3 local=seed.xyz*(spread+t*.35);
    local.z+=mix(1.7,.1,dust)*t;
    vec4 center=modelViewMatrix*vec4(local,1.);
    float size=(.13+1.26*spread+.57*t)*(.67+.29*fract(variant*47.));
    center.xy+=q*size*vec2(1.,mix(1.,.46,dust));
    heat=(1.-dust)*max(0.,1.-t*2.8)*(.88+.12*sin(variant*33.));
    gl_Position=projectionMatrix*center;
  }`;
const fragment=`
  uniform sampler2D grain;
  uniform float age;
  varying vec2 q;
  varying float variant;
  varying float heat;
  float turbulence(vec2 p){
    vec2 u=p+variant*19.;
    float f=0.;
    mat2 m=mat2(1.68,1.19,-1.19,1.68);
    for(int i=0;i<5;i++){
      f+=texture2D(grain,u/128.).r*exp2(-float(i)-1.);
      u=m*u+11.;
    }
    return f;
  }
  void main(){
    float r=length(q);
    if(r>=1.)discard;
    vec2 uv=q*4.+vec2(.4,-1.5)*age;
    float f=turbulence(uv+1.2*turbulence(uv*.72));
    float d=smoothstep(.03,.48, .74-r+1.4*(f-.49));
    float dust=step(.6,variant);
    float opacity=d*(1.-smoothstep(.6,1.,r))*(1.-smoothstep(.38,1.14,age));
    if(opacity<.008)discard;
    float temp=heat*(1.34-r*.39+1.65*(f-.5));
    vec3 soot=mix(vec3(.045,.036,.032),vec3(.28,.245,.19),dust);
    soot*=.52+f+.25*q.y;
    vec3 flame=mix(vec3(.51,.031,.002),vec3(3.,.60,.013),smoothstep(.28,.80,temp));
    flame=mix(flame,vec3(6.,3.9,1.3),smoothstep(.78,1.05,temp));
    vec3 color=mix(soot,flame,smoothstep(.23,.55,temp));
    gl_FragColor=vec4(color,opacity*mix(.90,.49,dust));
    #include <tonemapping_fragment>
    #include <colorspace_fragment>
  }`;

export function grenadeFX(scene,stage,model){
  const shell=model('Grenade'),event=new T.Group();
  shell.castShadow=false;
  stage.add(shell,event);
  const light=new T.PointLight(0xff923c,0,10);
  stage.add(light);
  const radial=new T.Mesh(new T.PlaneGeometry(1,1),new T.ShaderMaterial({
    transparent:true,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-1,
    uniforms:{alpha:{value:0}},
    vertexShader:'varying vec2 v;void main(){v=uv*2.-1.;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
    fragmentShader:`varying vec2 v;uniform float alpha;
      void main(){
        float a=atan(v.y,v.x);
        float d=length(v)*(1.+.09*sin(12.*a)+.045*sin(31.*a));
        gl_FragColor=vec4(.065,.042,.021,alpha*(1.-smoothstep(.04,.88,d)));
      }`
  }));
  stage.add(radial);

  let state=71;
  function random(){state=state*16807%2147483647;return state/2147483647}
  const grain=new T.DataTexture(Uint8Array.from({length:128*128},()=>random()*256),128,128,T.RedFormat);
  grain.wrapS=grain.wrapT=T.RepeatWrapping;
  grain.minFilter=grain.magFilter=T.LinearFilter;
  grain.needsUpdate=true;
  const geo=new T.InstancedBufferGeometry().copy(new T.PlaneGeometry(2,2));
  const seeds=[];
  for(let i=0;i<20;i++){
    const a=2.4*i,dust=i>=12,r=dust?1.6+random()*.74:random()*.96;
    seeds.push(Math.cos(a)*r,Math.sin(a)*r,dust?.17:.25+random()*1.24,i/20);
  }
  geo.instanceCount=seeds.length/4;
  geo.setAttribute('seed',new T.InstancedBufferAttribute(new Float32Array(seeds),4));
  const smoke=new T.Mesh(geo,new T.ShaderMaterial({
    uniforms:{age:{value:0},grain:{value:grain}},transparent:true,depthWrite:false,
    vertexShader:vertex,fragmentShader:fragment
  }));
  smoke.frustumCulled=false;
  smoke.renderOrder=2;
  event.add(smoke);

  // Thin hot streaks and heavier tumbling chips leave the same impact.
  const sparks=new T.InstancedMesh(new T.BoxGeometry(1,1,1),
    new T.MeshBasicMaterial({color:0xffca68,toneMapped:false,transparent:true,
      blending:T.AdditiveBlending,depthWrite:false}),66);
  const chips=new T.InstancedMesh(new T.IcosahedronGeometry(1),
    new T.MeshStandardMaterial({color:0x534636,roughness:.89}),36);
  sparks.renderOrder=3;
  event.add(sparks,chips);
  const part=new T.Object3D(),dir=new T.Vector3(),up=new T.Vector3(0,0,1);
  const paths=[sparks,chips].map((set,j)=>{
    set.frustumCulled=false;
    set.instanceMatrix.setUsage(T.DynamicDrawUsage);
    return Array.from({length:set.count},()=>{
      const a=random()*Math.PI*2,speed=(.15+random()*.85)*(j?5.3:24);
      return {x:Math.cos(a)*speed,y:Math.sin(a)*speed,z:1+random()*(j?6:18),
        size:(.3+random()*.7)*(j?.056:.023),life:.12+random()*.35};
    });
  });
  function particles(set,index,age,z){
    const hot=index===0;
    let count=0;
    for(const v of paths[index]){
      if(hot&&age>v.life)continue;
      const dt=hot?(1-Math.exp(-age*4.2))/4.2:age;
      const h=v.z*dt-6*age*age;
      if(h+z<0)continue;
      part.position.set(v.x*dt,v.y*dt,h);
      const w=v.size;
      if(hot){
        dir.set(v.x,v.y,v.z-12*age);
        part.quaternion.setFromUnitVectors(up,dir.normalize());
        part.scale.set(w,w,w*22*(1-age/v.life));
      }else{
        part.rotation.set(v.x*age*6,v.y*age*5,v.z*age);
        part.scale.set(w,w*.6,w*1.48);
      }
      part.updateMatrix();
      set.setMatrixAt(count++,part.matrix);
    }
    set.count=count;set.instanceMatrix.needsUpdate=true;
  }

  const releasePoint=new T.Vector3();
  let mark=false;
  return (p,camera)=>{
    const flying=p.stage===5&&p.fuse>0,burst=p.stage===5&&p.blast>0;
    if(p.stage!==5||p.grenades||p.toss>0)mark=false;
    shell.visible=flying;
    event.visible=burst;
    radial.visible=mark||flying;
    light.intensity=0;
    if(flying){
      shell.position.set(p.gx,p.gy,p.gz);
      const t=1.65-p.fuse,spin=5.2*(1-Math.exp(-t*2.4));
      // Blend from the hand to the trajectory during its first few frames.
      // A projectile born at the camera would fill the screen on release.
      if(t<.075){
        releasePoint.set(.03,.012,-.48).applyQuaternion(camera.quaternion).add(camera.position);
        shell.position.lerp(dir.set(releasePoint.x,-releasePoint.z,releasePoint.y),1-t/.075);
      }
      shell.rotation.set(2.6*spin,.35*spin,spin);
      radial.position.set(p.gx,p.gy,.012);
      radial.scale.setScalar(.19+p.gz*.1);
      radial.material.uniforms.alpha=.62/(1+2*p.gz);
      return;
    }
    if(!burst)return;
    const age=Math.max(0,1.15-p.blast);
    event.position.set(p.gx,p.gy,p.gz);
    if(p.gz<.35){
      mark=radial.visible=true;
      radial.position.set(p.gx,p.gy,.012);
      radial.scale.setScalar(2.6);
      radial.material.uniforms.alpha=.71;
    }
    light.position.set(p.gx,p.gy,p.gz+.56);
    light.intensity=520*Math.exp(-age*13);
    smoke.material.uniforms.age.value=age;
    sparks.material.opacity=Math.max(0,1-age*2.4);
    particles(sparks,0,age,p.gz);
    particles(chips,1,age,p.gz);
    const shake=.034*Math.exp(-age*9)/(1+.12*camera.position.distanceTo(light.position));
    camera.rotateX(shake*Math.cos(74*age));
    camera.rotateZ(shake*Math.sin(45*age));
  };
}
