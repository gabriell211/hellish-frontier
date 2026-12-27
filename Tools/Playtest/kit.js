import * as T from '/node_modules/three/build/three.module.js';

const ease=(t,a,b)=>T.MathUtils.smoothstep(t,a,b);
// Render the actual props once, in a small studio isolated from the field.
// The framed images are shared by the start screen and both workbench views.
export function kitStudio(renderer,environment,model){
  const scene=new T.Scene(),camera=new T.OrthographicCamera(-1,1,1,-1,.01,6);
  scene.environment=environment;
  scene.environmentIntensity=.68;
  const key=new T.DirectionalLight(0xffedd1,4.1),rim=new T.DirectionalLight(0xcbe8ff,6);
  key.position.set(-1,-2,3);rim.position.set(1,1,2);
  scene.add(key,rim,new T.HemisphereLight(0xe2edff,0xffd5a3,1.3));
  const out={};
  const target=new T.WebGLRenderTarget(320,210,{samples:4,colorSpace:T.SRGBColorSpace});
  const rgba=new Uint8Array(320*210*4),active=renderer.getRenderTarget();
  const canvas=document.createElement('canvas');
  canvas.width=320;canvas.height=210;
  const ctx=canvas.getContext('2d'),frame=ctx.createImageData(320,210);
  const alpha=renderer.getClearAlpha();
  renderer.setClearAlpha(0);
  camera.up.set(0,0,1);
  for(const name of ['Vest','Knife','Medkit']){
    const mesh=model(name);
    mesh.castShadow=mesh.receiveShadow=false;
    scene.add(mesh);
    const blade=name==='Knife';
    mesh.rotation.y=blade?-.36:0;
    const box=new T.Box3().setFromObject(mesh),center=box.getCenter(new T.Vector3());
    const ext=box.getSize(new T.Vector3());
    const h=Math.max(ext.x*210/320,ext.z)*(blade?.59:.56),w=h*320/210;
    camera.position.copy(center).add(new T.Vector3(blade?.08:.76,-2,blade?.38:.53));
    camera.lookAt(center);
    Object.assign(camera,{left:-w,right:w,top:h,bottom:-h});
    camera.updateProjectionMatrix();
    renderer.setRenderTarget(target);
    renderer.render(scene,camera);
    renderer.setRenderTarget(active);
    renderer.readRenderTargetPixels(target,0,0,320,210,rgba);
    for(let y=0;y<210;y++)frame.data.set(rgba.subarray(y*1280,(y+1)*1280),(209-y)*1280);
    ctx.putImageData(frame,0,0);
    out[name]=canvas.toDataURL();
    scene.remove(mesh);
    mesh.geometry.dispose();
  }
  renderer.setRenderTarget(active);
  renderer.setClearAlpha(alpha);
  target.dispose();
  return out;
}

export function makeTools(camera,model){
  const hand=new T.Group(),pouch=new T.Group();
  camera.add(hand,pouch);
  function prop(name,parent){
    const part=model(name);
    part.rotation.x=-Math.PI/2;
    part.castShadow=part.receiveShadow=false;
    parent.add(part);
    return part;
  }
  prop('KnifeHand',hand);
  const medicine=prop('Medkit',pouch),glove=prop('Grip',pouch);
  medicine.position.set(-.071,.069,-.04);
  glove.position.set(0,.212,.302);
  hand.visible=pouch.visible=false;
  return function animate(p,aspect){
    hand.visible=p.slash>0;
    pouch.visible=p.heal>0;
    if(hand.visible){
      const t=.55-p.slash;
      const raise=ease(t,0,.135),sweep=ease(t,.114,.326),lower=ease(t,.322,.55);
      const arc=Math.sin(Math.PI*sweep);
      hand.rotation.set(-.48*(1-raise)+.058*arc-.72*lower,
        -.25+.48*sweep,.18-.38*sweep-.35*lower,'YXZ');
      hand.position.set(.087-.172*sweep+.07*lower,-.41*(1-raise)-.39*lower+.012*arc,-.055*arc);
      hand.scale.setScalar(Math.min(1,1.85/Math.max(1,aspect)));
    }
    if(pouch.visible){
      const t=1.2-p.heal,raise=ease(t,0,.26)-ease(t,.90,1.2);
      const pull=ease(t,.25,.44)-ease(t,.48,.73);
      pouch.position.set(.138-.065*raise+.033*pull,-.52+.322*raise,-.363-.054*raise);
      pouch.rotation.set(-.12+.30*pull,-.24,.24-.36*pull);
    }
  };
}
