import * as T from '/node_modules/three/build/three.module.js';

// Weapons share the first-person meshes. Exclude the human's sleeve and grip
// from the render and from the gun's collision groups.
const barrels=[.7,.57,.91];
const available=['07','09','12'];
const up=new T.Vector3(0,1,0);
const sentries=[{x:-2,y:11,gun:0},{x:2,y:18,gun:1}];
// Bind the lower limbs to the two hip/knee chains in novo_drone.py.
// Animate the actual positions so a moving shin still blocks a ray.
function stride(robot){
  const geo=robot.geometry=robot.geometry.clone();
  const pos=geo.getAttribute('position');
  const rest=new Float32Array(pos.count*3);
  const legs=[[],[]];
  for(let i=0;i<pos.count;i++){
    const x=pos.getX(i),z=pos.getZ(i);
    if(z>.841)continue;
    rest.set([x,pos.getY(i),z],i*3);
    legs[x>0?1:0].push(i);
  }
  const motion=pos.data||pos;
  motion.setUsage(T.DynamicDrawUsage);
  geo.computeBoundingSphere();
  geo.boundingSphere.radius+=.25;
  let last=-1;
  return (p,i,angle)=>{
    const t=p.stage===5?p.seconds:0;
    if(last===t)return;
    last=t;
    // Derivatives of the two patrol axes, rotated into the chassis frame.
    const speedX=.74+.21*p.wave+.08*i,speedY=.62+.12*i;
    const dx=(.59+.17*p.wave)*speedX*Math.cos(t*speedX)*(i===1?-1:1);
    const dy=.74*speedY*Math.cos(t*speedY);
    const side=dx*Math.cos(angle)+dy*Math.sin(angle);
    const fwd=dy*Math.cos(angle)-dx*Math.sin(angle);
    for(let k=0;k<2;k++){
      const phase=t*8.5+i*2+k*Math.PI;
      const step=t?Math.sin(phase)*.17:0;
      const lift=t?Math.max(0,Math.cos(phase))*.088:0;
      for(const j of legs[k]){
        const z=rest[j*3+2];
        const foot=T.MathUtils.clamp((.86-z)/.7,0,1);
        const knee=T.MathUtils.clamp(1-Math.abs(z-.52)/.34,0,1);
        pos.setXYZ(j,rest[j*3]+foot*side*step,
          rest[j*3+1]+foot*fwd*step-knee*lift*.86,z+foot*lift);
      }
    }
    motion.needsUpdate=true;
  };
}

export function createSquad(scene,stage,model){
  const shell=model('Bot');
  const guns=available.map(code=>{
    const body=model('Body'+code),mag=model('Mag'+code);
    body.geometry.groups=body.geometry.groups.filter(g=>
      !/^Car_(Glove|Sleeve|Webbing)$/.test(body.material[g.materialIndex].name));
    return [body,mag];
  });
  const burst=new T.Mesh(new T.OctahedronGeometry(1,1),new T.MeshBasicMaterial({
    color:0xffdc8f,blending:T.AdditiveBlending,transparent:true,depthWrite:false,toneMapped:false}));
  const shadow=new T.Mesh(new T.PlaneGeometry(1.16,.84),new T.ShaderMaterial({
    transparent:true,depthWrite:false,
    vertexShader:'varying vec2 v;void main(){v=2.*uv-1.;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
    fragmentShader:'varying vec2 v;void main(){gl_FragColor=vec4(.017,.011,.006,.52*(1.-smoothstep(.05,1.,length(v))));}'}));
  shadow.position.z=.017;
  const agents=Array.from({length:3},(_,index)=>{
    const robot=shell.clone();
    robot.userData.index=index;
    const mount=new T.Group(),spark=burst.clone();
    mount.position.set(-.31,0,1.497);
    mount.rotation.z=Math.PI;
    robot.add(mount,shadow.clone());
    const models=guns.map(parts=>{
      const [body,mag]=parts.map(m=>m.clone());
      body.userData.index=mag.userData.index=index;
      mount.add(body,mag);
      return {body,mag};
    });
    mount.add(spark);
    stage.add(robot);
    return {robot,mount,models,spark,walk:stride(robot)};
  });
  // Tracers are short lived, clipped at the actual point of contact. The
  // streak ends short of the eye so it never flashes across the entire view.
  const trails=Array.from({length:12},()=>{
    const line=new T.Mesh(new T.CylinderGeometry(.003,.012,1,5),new T.MeshBasicMaterial({
      color:0xffc072,transparent:true,depthWrite:false,blending:T.AdditiveBlending,toneMapped:false}));
    line.visible=false;
    scene.add(line);
    return {line,age:0};
  });
  let cursor=0;
  function tracer(origin,direction,range){
    const t=trails[cursor++%trails.length];
    const line=t.line;
    const len=Math.min(6,range*.68);
    line.position.copy(origin).addScaledVector(direction,range*.53);
    line.scale.y=len;
    line.quaternion.setFromUnitVectors(up,direction);
    t.age=0;
    line.visible=true;
  }
  function advance(dt){
    let changed=false;
    for(const t of trails)if(t.line.visible){
      changed=true;
      t.age+=t.age===0?Math.min(dt,.017):dt;
      t.line.material.opacity=Math.max(0,1-t.age/.092);
      t.line.visible=t.age<.092;
    }
    return changed;
  }
  function reset(){
    for(const t of trails)t.line.visible=false;
    for(const a of agents)a.robot.visible=false;
  }
  const colliders=[];
  function sync(p){
    colliders.length=0;
    const live=p.stage===5;
    for(const [i,{robot,mount,models,spark,walk}] of agents.entries()){
      const mark=live?p.marks[i]:sentries[i];
      robot.visible=live?!!mark?.alive:!!mark&&p.stage===6;
      if(!robot.visible)continue;
      const {gun,x,y,reload=0,muzzle=0}=mark;
      robot.position.set(x,y+(live?0:8),mark.z||0);
      robot.rotation.z=live?Math.atan2(p.x-x,y-p.y):0;
      robot.scale.setScalar(mark.scale||1);
      walk(p,i,robot.rotation.z);
      const kick=Math.min(1,muzzle*14);
      mount.rotation.x=(reload?.38:0)-kick*.055;
      mount.position.y=kick*.045;
      for(const [j,{body,mag}] of models.entries()){
        body.visible=mag.visible=gun===j;
        if(j!==gun)continue;
        mag.position.z=reload?-Math.min(.16,reload*.39):0;
        if(live)colliders.push(robot,body,mag);
      }
      // A short burst can start and end between two slow frames.
      spark.visible=muzzle>0||!!p.incoming?.some(shot=>shot.bot===i);
      spark.position.set(0,barrels[gun]+.095,-.097);
      spark.scale.set(.098,.246,.098).multiplyScalar(.6+kick*.55);
    }
  }
  return {colliders,reset,sync,advance,tracer};
}
