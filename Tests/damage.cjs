// Exercise the actual vehicle mesh and the same spatial index used in play.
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
function load(name){
  const js=readFileSync(play+'/'+name+'.js','utf8').replace(three,engine);
  return import('data:text/javascript;base64,'+Buffer.from(js).toString('base64'));
}
async function test(){
  const T=await import(engine);
  const {createTrace}=await load('collision');
  const {createDamage}=await load('damage');
  const {projectTruck}=await load('raincover');
  const scene=new T.Scene(),stage=new T.Group(),camera=new T.PerspectiveCamera();
  stage.rotation.x=-Math.PI/2;
  scene.add(stage);
  const geo=new T.BufferGeometry();
  const raw=inflateSync(readFileSync(field+'/Meshes/Pickup.hfm'));
  const data=new T.InterleavedBuffer(new Float32Array(raw.buffer,raw.byteOffset,raw.byteLength/4),8);
  const pos=new T.InterleavedBufferAttribute(data,3,0);
  geo.setAttribute('position',pos);
  geo.setAttribute('normal',new T.InterleavedBufferAttribute(data,3,3));
  geo.setAttribute('uv',new T.InterleavedBufferAttribute(data,2,6));
  geo.setAttribute('color',new T.BufferAttribute(new Uint8Array(readFileSync(field+'/Meshes/Pickup_AO.hfm')),3,true));
  let offset=0;
  const slots=board.meshes.Pickup.sections.map(({vertices,material},index)=>{
    geo.addGroup(offset,vertices,index);offset+=vertices;
    return new T.MeshStandardMaterial({name:material,side:board.materials[material].two?T.DoubleSide:T.FrontSide});
  });
  const pickup=new T.Mesh(geo,slots);
  pickup.name='Pickup';
  stage.add(pickup);
  const trace=createTrace();
  const damage=createDamage(scene,pickup,()=>trace.invalidate(pickup));
  trace.prepare(pickup);
  scene.updateMatrixWorld(true);
  const initial=data.array.slice();
  for(const value of Object.values(geo.attributes))assert.equal(value.count,pos.count);
  function rainMap(){
    const heights=new Uint8Array(512*1408);
    projectTruck(pickup,heights,512,1408);
    for(let i=0;i<heights.length;i++)if(heights[i]){
      const u=i%512,v=Math.floor(i/512);
      assert.ok(u>=96&&u<212&&v>=480&&v<664);
    }
    return heights;
  }
  const hood=map=>16*(map[Math.floor((9.4+7)*32)*512+Math.floor((8-3.2)*32)]/255)**2;
  const dry=rainMap();
  assert.ok(Math.abs(hood(dry)-1.10)<.035);

  function shoot(pose,expectedDamage){
    const [x,y,yaw,pitch]=pose;
    camera.position.set(x,1.64,-y);
    camera.rotation.set(pitch,-yaw,0,'YXZ');
    camera.updateMatrixWorld(true);
    const ray=new T.Raycaster();
    ray.setFromCamera(new T.Vector2(),camera);
    const first=ray.intersectObject(pickup,false)[0];
    const result=trace.cast(camera,[pickup],false);
    assert.equal(result?.hit.faceIndex,first?.faceIndex);
    assert.ok(first);
    const {hit,direction}=result;
    assert.equal(damage.hit(hit,direction),expectedDamage,pose.join(','));
    if(expectedDamage)assert.equal(hit.skipMark,true);
    return slots[hit.face.materialIndex].name;
  }
  const front=[-3.08,8.01,-.1722,-.1275],back=[-3.34,13.85,-3.0283,-.0908];
  for(const [pose,material] of [[front,'Parabrisa'],[back,'Vidro']]){
    assert.equal(shoot(pose,'glass'),material);
    if(pose===front){
      const open=rainMap();
      assert.ok(open.some((value,i)=>value<dry[i]-1));
      assert.equal(hood(open),hood(dry));
    }
    assert.equal(shoot(pose,null),'Banco');
    const bits=pickup.children.at(-1);
    assert.equal(bits.name,'Shards');
    const coord=bits.geometry.attributes.position;
    const start=coord.array.slice();
    assert.ok(damage.advance(.09));
    assert.notDeepEqual(coord.array,start);
    for(let i=0;i<100;i++)damage.advance(.02);
    assert.ok(coord.array.every(Number.isFinite));
    assert.ok(!damage.advance(.02));
  }
  const lamp=[-3.09,7.68,-.60,-.70];
  assert.equal(shoot(lamp,'glass'),'Lente');
  assert.notEqual(shoot(lamp,null),'Lente');
  damage.clear();
  assert.equal(pickup.children.length,0);
  assert.deepEqual(data.array,initial);

  // A clear line between the two front seats reaches the inside of the
  // windshield after the rear pane has been shot out.
  const through=[-3.31,13.69,3.1093,-.0924];
  assert.equal(shoot(through,'glass'),'Vidro');
  assert.equal(shoot(through,'glass'),'Parabrisa');
  damage.clear();

  const poses=[[-1.37,8.58,-.85,-.80],[-1.24,11.818,-1.4778,-.7978],
    [-4.93,9.083,1.1855,-.8266],[-5.38,11.818,1.6548,-.8803]];
  const p=new T.Vector3();
  const wheels=poses.map((_,j)=>{
    const indices=[];
    for(let i=0;i<pos.count;i++){
      p.fromBufferAttribute(pos,i);
      const dx=p.x+3.278,dy=p.y-10.8;
      const x=dx*Math.cos(.128)+dy*Math.sin(.128);
      const y=dy*Math.cos(.128)-dx*Math.sin(.128);
      if(x*(j<2?1:-1)>.6&&(y-(j%2?1.298:-1.437))**2+(p.z-.347)**2<.358**2)indices.push(i);
    }
    return indices;
  });
  function heights(){
    return wheels.map(indices=>{
      const h=indices.map(i=>p.fromBufferAttribute(pos,i).applyMatrix4(pickup.matrix).z);
      assert.ok(Math.abs(Math.min(...h)+.006)<.001);
      return Math.max(...h);
    });
  }
  const h=heights();
  for(const [j,pose] of poses.entries()){
    assert.equal(shoot(pose,'tire'),'Pneu');
    assert.equal(shoot(pose,null),'Pneu');
    assert.ok(damage.advance(.4));
    const mid=heights()[j];
    assert.ok(mid<h[j]-.01);
    assert.ok(damage.advance(1.5));
    assert.ok(!damage.advance(.016));
    assert.ok(heights()[j]<mid);
    if(j===0)assert.ok(pickup.quaternion.angleTo(new T.Quaternion())>.02);
    heights().forEach((z,i)=>assert.ok(Math.abs(z-h[i]+(i<=j ? .117 : 0))<.0001));
  }
  assert.ok(Math.abs(pickup.position.z+.117)<.0001);
  assert.ok(Math.abs(hood(dry)-hood(rainMap())-.117)<.035);
  damage.clear();
  assert.deepEqual(data.array,initial);
  assert.deepEqual(rainMap(),dry);
  assert.equal(shoot(front,'glass'),'Parabrisa');
  assert.equal(shoot(poses[0],'tire'),'Pneu');
  damage.advance(.17);damage.clear();
  assert.deepEqual(data.array,initial);
  console.log('OK: four independent tire footprints, chassis travel, glass openings, cabin contacts, lamp and reset');
}
test().catch(e=>{console.error(e);process.exitCode=1});
