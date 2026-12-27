// Run with node Tests/collision.cjs after installing the playtest dependencies.
const assert=require('node:assert/strict');
const {readFileSync}=require('node:fs');
const {resolve}=require('node:path');
const {pathToFileURL}=require('node:url');
const {inflateSync}=require('node:zlib');
const play=resolve(__dirname,'../Tools/Playtest');
const field=resolve(__dirname,'../Field');
const three='/node_modules/three/build/three.module.js';
const engine=pathToFileURL(play+three).href;
const board=require(field+'/scene.json');
const campus=require(field+'/Campus/areas.json');

function load(name){
  const js=readFileSync(play+'/'+name+'.js','utf8').replace(three,engine);
  return import('data:text/javascript;base64,'+Buffer.from(js).toString('base64'));
}

async function main(){
  const T=await import(engine);
  const {createTrace}=await load('collision');
  const {createImpacts}=await load('impacts');
  const scene=new T.Scene(),stage=new T.Group(),camera=new T.PerspectiveCamera();
  stage.rotation.x=-Math.PI/2;
  scene.add(stage);
  const trace=createTrace(),fx=createImpacts(scene),ray=new T.Raycaster();
  function model(name){
    const local=board.meshes[name],spec=local||campus.meshes[name];
    const raw=inflateSync(readFileSync(resolve(field,local?'Meshes':'Campus',name+'.hfm')));
    const data=new T.InterleavedBuffer(new Float32Array(raw.buffer,raw.byteOffset,raw.byteLength/4),8);
    const geo=new T.BufferGeometry();
    geo.setAttribute('position',new T.InterleavedBufferAttribute(data,3,0));
    geo.setAttribute('uv',new T.InterleavedBufferAttribute(data,2,6));
    let offset=0;
    const slots=spec.sections.map(({vertices,material},index)=>{
      geo.addGroup(offset,vertices,index);offset+=vertices;
      const mat=board.materials[material];
      return new T.MeshBasicMaterial({name:material,side:mat.two?T.DoubleSide:T.FrontSide});
    });
    const obj=new T.Mesh(geo,slots);
    obj.name=name;stage.add(obj);trace.prepare(obj);
    return obj;
  }
  const village=['Village','Outpost','Palms','Pickup','Stands','Plate'].map(model);
  const urban=['Urban','Door'].map(model);
  const range=[model('Range')];
  const plate=village.at(-1),door=urban.at(-1);
  plate.position.set(...board.plates[0]);
  door.position.set(-3.8,6,0);
  scene.updateMatrixWorld(true);

  function aim(x,y,yaw,pitch){
    camera.position.set(x,1.64,-y);
    camera.rotation.set(pitch,-yaw,0,'YXZ');
    camera.updateMatrixWorld(true);
  }
  // The same camera poses used for the visual checks. Compare first contact
  // with a full Three sweep, independent of the playtest's acceleration tree.
  function shoot(objects,pose,kind,rain=0){
    aim(...pose);
    ray.setFromCamera(new T.Vector2(),camera);
    const first=ray.intersectObjects(objects.filter(m=>m.visible),false)[0];
    const result=trace.cast(camera,objects,false);
    const label=pose.join(', ');
    if(!kind){
      assert(!first&&!result,label);
      return;
    }
    assert(first&&result,label);
    const {hit,direction}=result;
    assert(hit.object===first.object,label);
    assert(Math.abs(hit.distance-first.distance)<1e-5,label);
    assert.equal(hit.face.materialIndex,first.face.materialIndex,label);
    assert(hit.point.distanceTo(first.point)<1e-5&&hit.uv.distanceTo(first.uv)<1e-5,label);
    const previous=hit.object.children.length;
    assert.equal(fx.hit(hit,direction,rain,0),kind,label);
    const persistent=hit.object!==plate&&kind!=='water'&&kind!=='leaf';
    assert.equal(hit.object.children.length,previous+Number(persistent),label);
    if(persistent){
      const attr=hit.object.children.at(-1).geometry.attributes.position;
      assert(attr.count>0&&attr.array.every(Number.isFinite),label);
    }
    assert(fx.advance(1/60));
    return result;
  }
  for(const [kind,...pose] of [
    ['metal',0,0,-.42,-.055],                 // training plate
    ['metal',-3.09,7.68,-.074,-.37],          // hood
    ['glass',-3.09,7.68,-.30,-.14],           // windscreen
    ['glass',-3.09,7.68,-.60,-.70],           // headlamp
    ['rubber',-1.37,8.58,-.85,-.80],
    ['wood',-3.35,5.49,-1.29,-.146],
    ['wood',3.81,5.66,1.7,.06],
    ['wood',1.91,14.88,.38,-.34],
    ['wood',-1.46,8.5,-1.2,.14],
    ['glass',-3.09,7.68,-2.1,.42],
    ['stone',-3.09,7.68,-1.8,-.42],
    ['stone',-3.09,7.68,-2.4,.84],
    ['stone',3.34,4.83,.88,.4],
    ['stone',-3.9,4.7,-1.5,-.7],
    ['leaf',-3.09,7.68,-2.4,.7],
    ['earth',3.8,23,1.2,-.42],
    ['cloth',-.32,9.64,-.04,-.402],
    ['stone',.04,5.15,-.17,-.91],
    [null,0,0,0,1.5]
  ])shoot(village,pose,kind);
  shoot(village,[.04,5.15,-.17,-.91],'water',1);
  shoot(range,[0,7,0,-1.45],'earth');
  shoot(range,[15,7,0,-1.45],'earth');

  // Opening the door moves the old mark with it and uncovers the room.
  const pose=[-3,4.7,-.16,-.36];
  const closed=shoot(urban,pose,'wood');
  assert(closed.hit.object===door);
  const mark=door.children[0];
  const anchor=mark.worldToLocal(closed.hit.point.clone());
  door.rotation.z=Math.PI/2;
  door.updateMatrixWorld(true);
  assert(mark.localToWorld(anchor).distanceTo(closed.hit.point)>.3);
  const open=shoot(urban,pose,'wood');
  assert(open.hit.object!==door&&open.hit.distance>closed.hit.distance);
  const straight=trace.cast(camera,urban,true,{drift:()=>0,drop:()=>0});
  assert(straight.hit.point.distanceTo(open.hit.point)<1e-5);

  fx.clear();
  for(let i=0;i<80;i++)fx.hit(open.hit,open.direction,0,i%3);
  assert.equal(open.hit.object.children.length,56);
  assert(fx.advance(.016));
  const chips=scene.children.find(m=>m.isInstancedMesh&&m.visible);
  assert(chips&&chips.count>0&&chips.count<=chips.instanceMatrix.count);
  assert(chips.instanceMatrix.array.every(Number.isFinite));
  assert(fx.advance(2)&&!fx.advance(.016));
  fx.clear();
  for(const obj of stage.children)assert.equal(obj.children.length,0);
  assert(!scene.children.some(m=>m!==stage&&m.visible));
  console.log('Collision and impact checks passed');
}
main().catch(e=>{console.error(e);process.exitCode=1});
