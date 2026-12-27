import * as T from '/node_modules/three/build/three.module.js';

// Absolute mesh coordinates in Blender metres, with +Y along the prop.
// The same mounts are used by Art/novo_reload.py and HFCharacter.
const mounts=[
  {code:'07',center:new T.Vector3(0,.302,-.212),tilt:.24,tip:.700},
  {code:'09',center:new T.Vector3(0,.2763,-.2385),tilt:-.055,tip:.570},
  {code:'12',center:new T.Vector3(0,.283,-.216),tilt:.16,tip:.910}
];
const ease=(t,a,b)=>T.MathUtils.smoothstep(t,a,b);
const rad=T.MathUtils.degToRad;
const home=new T.Vector3(0,.418,-.097);
const up=new T.Vector3(0,1,0);

export function createRig(model){
  const weapon=new T.Group(), frame=new T.Group(), socket=new T.Group(), fingers=new T.Group();
  frame.rotation.x=-Math.PI/2;
  weapon.add(frame);frame.add(socket);socket.add(fingers);
  function add(name,parent=frame){
    const part=model(name);
    part.castShadow=part.receiveShadow=false;
    parent.add(part);
    return part;
  }
  const bodies=mounts.map(m=>add('Body'+m.code));
  const magazines=mounts.map(m=>{
    const mag=add('Mag'+m.code,socket);
    mag.position.copy(m.center).negate();
    return mag;
  });
  const grip=add('Grip',fingers),support=add('Support'),can=add('Silencer');
  grip.position.copy(mounts[0].center).negate();
  let mount;
  const normal=new T.Vector3(),point=new T.Vector3();
  const rot=new T.Quaternion(),euler=new T.Euler();
  function equip(index){
    mount=mounts[index];
    bodies.forEach((mesh,i)=>mesh.visible=magazines[i].visible=i===index);
    fingers.rotation.x=mount.tilt-mounts[0].tilt;
  }
  // Reframe around the active part so the exchange stays in view on wide displays.
  function pose(center,amount,pitch,yaw,roll,x,y,z){
    rot.setFromEuler(euler.set(pitch,yaw,roll,'YXZ'));
    point.set(center.x,center.z,-center.y).applyQuaternion(rot);
    point.set(x-point.x,y-point.y,z-point.z);
    weapon.position.lerp(point,amount);
    weapon.quaternion.slerp(rot,amount);
  }
  function magazine(t,wide){
    const lift=ease(t,0,.22)*(1-ease(t,.805,1));
    const drift=ease(t,.27,.5)-ease(t,.5,.745);
    const tap=ease(t,.702,.737)-ease(t,.737,.825);
    pose(mount.center,lift,.19+.04*drift-.046*tap,.83-.057*drift,-.49-.06*drift+.035*tap,
      -.018+.012*drift,.003+.012*drift+.011*tap,-.50*wide);

    // Draw straight out of the well first, then arc below the screen.
    // Bring a fresh magazine in along a slightly wider path.
    const release=ease(t,.222,.36)-ease(t,.626,.739);
    const arc=ease(t,.325,.467)-ease(t,.528,.675);
    const fresh=t>=.5;
    const pull=.14*release-.005*tap;
    socket.position.add(normal.set(0,Math.sin(mount.tilt)*pull,-Math.cos(mount.tilt)*pull));
    // Complete the exchange below the viewport even on a portrait phone.
    normal.set(fresh?-.106:-.056,-.5,fresh?-.02:.07);
    normal.applyQuaternion(rot.copy(weapon.quaternion).invert());
    socket.position.addScaledVector(point.set(normal.x,-normal.z,normal.y),arc);
    socket.rotation.set((fresh?-.25:.19)*arc,.15*arc,arc*(fresh?.24:-.28));

    // The two hand poses exchange on the reach, before the catch opens.
    const reachIn=ease(t,.034,.204)-ease(t,.805,.97);
    const clutch=ease(t,.13,.202)-ease(t,.804,.866);
    support.visible=t<.14||t>.86;
    fingers.visible=!support.visible;
    if(support.visible){
      support.position.copy(mount.center).sub(home).multiplyScalar(reachIn);
      support.position.x-=.075*Math.sin(Math.PI*reachIn);
      support.position.z-=.061*Math.sin(Math.PI*reachIn);
    }else{
      fingers.position.set(-.072*(1-clutch),.046*(1-clutch),-.014*(1-clutch));
    }
  }
  const muzzle=new T.Vector3();
  function suppressor(t,wide){
    const hold=ease(t,.01,.278)*(1-ease(t,.76,1));
    muzzle.set(0,mount.tip,-.097);
    const first=ease(t,.31,.484), second=ease(t,.57,.744);
    const unwind=ease(t,.485,.57);
    const twist=first+second;
    pose(muzzle,hold,.155,.989+.065*(mount.tip-.7),-.245+.036*Math.sin(twist*Math.PI),
      -.074,.026-.004*twist,-.486*Math.min(1.2,wide));

    // The prop turns with the glove. Between turns the fingers reset while
    // the part keeps its current orientation. Removal runs the path backwards.
    const approach=1-ease(t,.118,.303);
    can.visible=t>=.095;
    can.position.copy(muzzle);
    can.position.y+=.016*(1-twist*.5)+.116*approach;
    can.position.x-=.062*approach;
    can.position.z-=.61*approach;
    can.rotation.set(-.34*approach,rad(48)*(twist-2),-.17*approach);
    const grab=ease(t,.016,.103)-ease(t,.788,.968);
    const wrist=rad(48)*(first-unwind+second)-rad(62);
    support.quaternion.setFromAxisAngle(up,wrist*grab);
    point.copy(home).applyQuaternion(support.quaternion);
    normal.copy(can.position);normal.y+=.074;
    normal.x-=.016*Math.sin(Math.PI*unwind);
    normal.lerp(home,1-grab);
    support.position.copy(normal).sub(point);
    support.position.z-=.085*Math.sin(Math.PI*grab);
  }
  function animate(p,aspect){
    const {aim,bob,step,recoil}=p,hip=1-aim;
    weapon.position.set(.14*hip+bob*Math.sin(step)*.0085,
      -.069*hip+bob*Math.cos(2*step)*.0045,-.02*hip+recoil*.022);
    weapon.rotation.set(rad(recoil*(.65+hip*1.4)),rad(6)*hip,rad(21)*(p.slide||0),'YXZ');
    can.visible=!!p.quiet;
    can.position.set(0,mount.tip,-.097);can.rotation.set(0,0,0);
    socket.position.copy(mount.center);socket.rotation.set(0,0,0);
    support.visible=true;support.position.set(0,0,0);support.rotation.set(0,0,0);
    fingers.visible=false;fingers.position.set(0,0,0);
    const wide=Math.max(1,aspect/2);
    if(p.reload>0)magazine(1-p.reload/1.45,wide);
    else if(p.attach>0)suppressor(p.quiet?p.attach/1.15:1-p.attach/1.15,wide);
  }
  equip(0);
  return {weapon,equip,animate};
}
