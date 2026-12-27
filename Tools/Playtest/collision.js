import * as T from '/node_modules/three/build/three.module.js';

// HFM stores unindexed triangles grouped by material. Adjacent faces usually
// belong to the same object (one tile, shutter, frond...). Reject whole runs
// before asking Three for the exact face, UV, point and normal. The query
// mesh borrows the original attributes and never alters the render groups.
function spatialIndex(mesh){
  const geo=mesh.geometry, pos=geo.attributes.position;
  const proxyGeo=new T.BufferGeometry();
  proxyGeo.attributes=geo.attributes;
  const proxy=new T.Mesh(proxyGeo,mesh.material);
  const point=new T.Vector3();
  function group(start,count,materialIndex){
    const box=new T.Box3();
    if(count<=3*48){
      for(let j=start;j<start+count;j++)box.expandByPoint(point.fromBufferAttribute(pos,j));
      return {box,start,count,materialIndex};
    }
    const mid=3*Math.floor(count/6);
    const left=group(start,mid,materialIndex),right=group(start+mid,count-mid,materialIndex);
    return {box:box.copy(left.box).union(right.box),left,right};
  }
  const roots=geo.groups.map(g=>group(g.start,g.count,g.materialIndex));
  const bounds=new T.Box3();
  for(const root of roots)bounds.union(root.box);
  proxyGeo.boundingSphere=bounds.getBoundingSphere(new T.Sphere());
  const inverse=new T.Matrix4(),local=new T.Ray(),end=new T.Vector3();
  function visit(node,distSq){
    if(!node.box.containsPoint(local.origin)&&
       (!local.intersectBox(node.box,point)||point.distanceToSquared(local.origin)>distSq))return;
    if(node.left){
      visit(node.left,distSq);visit(node.right,distSq);
    }else proxyGeo.groups.push(node);
  }
  return function intersect(ray,hits){
    proxy.matrixWorld.copy(mesh.matrixWorld);
    inverse.copy(mesh.matrixWorld).invert();
    local.copy(ray.ray).applyMatrix4(inverse);
    ray.ray.at(ray.far,end).applyMatrix4(inverse);
    const distSq=end.distanceToSquared(local.origin);
    proxyGeo.groups.length=0;
    for(const root of roots)visit(root,distSq);
    if(!proxyGeo.groups.length)return;
    const start=hits.length;
    proxy.raycast(ray,hits);
    for(let i=start;i<hits.length;i++)hits[i].object=mesh;
  };
}

export function createTrace(){
  const indexes=new WeakMap();
  const ray=new T.Raycaster(),results=[];
  const center=new T.Vector2(),start=new T.Vector3(),forward=new T.Vector3(),right=new T.Vector3(),next=new T.Vector3();
  function prepare(mesh){
    const geo=mesh.geometry;
    if(!geo.index&&geo.attributes.position.count>4500&&geo.groups.length&&!indexes.get(mesh))
      indexes.set(mesh,spatialIndex(mesh));
  }
  // Wheel vertices move during deflation. Rebuild only on the next shot,
  // never once per animation frame. Rigid movement uses matrixWorld directly.
  function invalidate(mesh){
    if(indexes.has(mesh))indexes.set(mesh,null);
  }
  function segment(objects){
    let nearest=null;
    for(const mesh of objects){
      if(!mesh.visible)continue;
      if(indexes.get(mesh)===null)prepare(mesh);
      const indexed=indexes.get(mesh);
      if(indexed)indexed(ray,results);
      else mesh.raycast(ray,results);
      for(const hit of results){
        if(nearest&&hit.distance>=nearest.distance)continue;
        nearest=hit;
        ray.far=hit.distance;
      }
      results.length=0;
    }
    return nearest;
  }
  function cast(camera,objects,precision,core){
    ray.setFromCamera(center,camera);
    start.copy(ray.ray.origin);
    forward.copy(ray.ray.direction);
    right.set(1,0,0).applyQuaternion(camera.quaternion);
    // Use the same piecewise path for scenery and plates as the native game.
    // No independent target ray can slip past a nearer door or wall.
    const span=precision?3:150;
    for(let d=span;d<=150;d+=span){
      next.copy(start).addScaledVector(forward,d);
      if(precision){
        next.addScaledVector(right,core.drift(d));
        next.y-=core.drop(d);
      }
      ray.ray.direction.subVectors(next,ray.ray.origin);
      ray.far=ray.ray.direction.length();
      ray.ray.direction.normalize();
      const first=segment(objects);
      if(first){
        first.distance=start.distanceTo(first.point);
        return {hit:first,direction:ray.ray.direction.clone()};
      }
      ray.ray.origin.copy(next);
    }
    return null;
  }
  // Same closest-triangle ordering for fire originating away from the camera.
  function castFrom(origin,direction,distance,objects){
    ray.set(origin,direction);
    ray.far=distance;
    return segment(objects);
  }
  return {prepare,invalidate,cast,castFrom};
}
