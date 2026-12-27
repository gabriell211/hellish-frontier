import * as T from '/node_modules/three/build/three.module.js';

// Art/pickup.py exports one mesh, with the vehicle's pose baked into the
// vertices. Work in its original right / rear / up frame, measured in metres.
const V=T.Vector3,turn=.128,c=Math.cos(turn),s=Math.sin(turn);
const origin=new V(-3.278,10.8,0);
const frame=new T.Matrix4().makeRotationZ(turn).setPosition(origin);
const local=frame.clone().invert();
const front=-1.437,rear=1.298,track=1.48;
const middle=new V(0,(front+rear)/2,.347).applyMatrix4(frame);
const downTime=1.8,drop=.117;
const rand=(a,b)=>a+(b-a)*Math.random();

// The original opaque rear window was laid over a solid sheet of steel.
// Reuse the sheet's UVs, normals and baked lighting on four strips forming
// an actual window frame. The frame remains in the ray and shadow meshes.
function windowFrame(mesh,start,slot,windshield,part){
  const geo=mesh.geometry,base=geo.attributes.position.count;
  const copies=3,count=36;
  // The windshield was authored as a one-sided sheet. After the rear
  // window breaks, rays can also hit it from inside the cab.
  const reverse=base+count*copies;
  const inside=windshield.faces.flatMap(i=>[i,i+2,i+1]);
  const total=reverse+inside.length;
  const expanded=new Set();
  for(const attr of Object.values(geo.attributes)){
    const buf=attr.isInterleavedBufferAttribute?attr.data:attr;
    if(expanded.has(buf))continue;
    expanded.add(buf);
    const stride=buf.stride||buf.itemSize;
    const data=new buf.array.constructor(total*stride);
    data.set(buf.array);
    const strip=buf.array.subarray(start*stride,(start+count)*stride);
    for(let i=0;i<copies;i++)data.set(strip,(base+i*count)*stride);
    inside.forEach((source,i)=>{
      data.set(buf.array.subarray(source*stride,(source+1)*stride),(reverse+i)*stride);
    });
    buf.array=data;
    buf.count=total;
  }
  geo.addGroup(base,count*copies,slot);
  const pane=mesh.material.findIndex(m=>m.name==='Parabrisa');
  const normal=geo.attributes.normal;
  if(inside.length)geo.addGroup(reverse,inside.length,pane);
  for(let i=reverse;i<total;i+=3){
    part.set(i,windshield);windshield.faces.push(i);
    if(normal)for(let j=i;j<i+3;j++)normal.setXYZ(j,-normal.getX(j),-normal.getY(j),-normal.getZ(j));
  }
  const pos=geo.attributes.position;
  const edges=[
    [-.775,-.6835,1.1105,1.6215],[.6835,.775,1.1105,1.6215],
    [-.6835,.6835,1.1105,1.161],[-.6835,.6835,1.563,1.6215]
  ];
  const p=new V();
  edges.forEach(([left,right,bottom,top],i)=>{
    const offset=i===0?start:base+(i-1)*count;
    for(let j=offset;j<offset+count;j++){
      p.fromBufferAttribute(pos,j).applyMatrix4(local);
      p.x=p.x<0?left:right;
      p.z=p.z<1.36?bottom:top;
      p.applyMatrix4(frame);
      pos.setXYZ(j,p.x,p.y,p.z);
    }
  });
}

// Voronoi glass: bisect the pane between uneven grains, concentrating the
// smallest pieces near the bullet. The two axes are measured on the pane,
// so sloping glass fractures in its own plane.
function fracture(width,height,top,impact,count,round){
  const w=width/2,h=height/2;
  const edge=round?Array.from({length:24},(_,i)=>{
    const a=i*Math.PI/12;return [w*Math.cos(a),h*Math.sin(a)];
  }):[[-w,-h],[w,-h],[top,h],[-top,h]];
  const sites=[];
  for(let i=0;i<count;i++){
    let x=rand(-w,w),y=rand(-h,h);
    if(i<count*.22){
      const r=Math.random()**1.35*Math.min(h,.18),a=rand(0,Math.PI*2);
      x=impact.x+r*Math.cos(a);y=impact.y+r*Math.sin(a);
    }
    if(Math.abs(y)>h||Math.abs(x)>w+(top-w)*(.5+.5*y/h))continue;
    if(round&&(x/w)**2+(y/h)**2>1)continue;
    sites.push([x,y]);
  }
  const cells=[];
  for(const site of sites){
    const [x,y]=site;
    let polygon=edge;
    for(const other of sites){
      if(site===other)continue;
      const dx=other[0]-x,dy=other[1]-y;
      const cutoff=dx*(x+.5*dx)+dy*(y+.5*dy);
      let a=polygon.at(-1),da=a[0]*dx+a[1]*dy-cutoff;
      const next=[];
      for(const b of polygon){
        const db=b[0]*dx+b[1]*dy-cutoff;
        if((da<0)!==(db<0)){
          const k=da/(da-db);
          next.push([a[0]+k*(b[0]-a[0]),a[1]+k*(b[1]-a[1])]);
        }
        if(db<0)next.push(b);
        a=b;da=db;
      }
      polygon=next;
      if(!polygon.length)break;
    }
    if(polygon.length>=3)cells.push(polygon);
  }
  return cells;
}

function glassBurst(pickup,pane,impact,direction){
  const {width,height,center,slope=0,windshield,rearWindow,tail,lens}=pane;
  const at=new V(0,Math.sin(slope),Math.cos(slope));
  const u=impact.clone().sub(center);
  const cells=fracture(width,height,pane.top??width/2,{x:u.x,y:u.dot(at)},
    windshield?196:rearWindow?144:25,lens);
  const pieces=[],vertices=[],colors=[],indices=[];
  const base=new T.Color(tail?0xa72a13:0xa9d6d7);
  const highlight=new T.Color(tail?0xff8e54:0xe8fcff);
  for(const cell of cells){
    const pos=new V();
    for(const [x,y] of cell){pos.x+=x;pos.addScaledVector(at,y)}
    pos.divideScalar(cell.length);
    const start=vertices.length/3;
    const shade=rand(.24,.93);
    // Each piece has a narrow reflective bevel which catches the light
    // independently of the darker body as the glass spins.
    for(const [x,y] of cell){
      const q=at.clone().multiplyScalar(y);
      q.x=x;q.sub(pos);
      const k=Math.max(.72,1-.0018/Math.max(.001,q.length()));
      vertices.push(q.x*k,q.y*k,q.z*k,q.x,q.y-.001,q.z);
      colors.push(...base.clone().multiplyScalar(shade).toArray(),
                  ...highlight.clone().multiplyScalar(rand(.95,2.7)).toArray());
    }
    for(let i=0;i<cell.length;i++){
      const a=start+2*i,b=start+2*((i+1)%cell.length);
      indices.push(a,a+1,b+1,a,b+1,b);
      if(i>0&&i<cell.length-1)indices.push(start,a,b);
    }
    pos.add(center);
    const away=pos.clone().sub(impact);
    const energy=.27+Math.exp(-4*away.length());
    const out=Math.random()<(windshield||rearWindow ? .39 : .95);
    const side=(rearWindow||tail||pane.mirror?1:-1)*(out?1:-1);
    const v=away.normalize().multiplyScalar(energy*rand(.37,1.61))
      .addScaledVector(direction,energy*.43);
    v.z+=rand(-.46,1.51)*energy;
    v.y=side*rand(.43,2.56)*energy;
    const axis=new V(rand(-1,1),rand(-1,1),rand(-1,1)).normalize();
    const spin=rand(4,20);
    pieces.push({start,end:vertices.length/3,pos,v,axis,spin,bounces:0,done:false,
      save:(windshield||rearWindow)&&Math.random()<.16});
  }
  const geo=new T.BufferGeometry();
  const coords=new T.Float32BufferAttribute(vertices,3).setUsage(T.DynamicDrawUsage);
  geo.setAttribute('position',coords);
  geo.setAttribute('color',new T.Float32BufferAttribute(colors,3));
  geo.setIndex(indices);
  const mat=new T.MeshStandardMaterial({flatShading:true,vertexColors:true,
    transparent:true,depthWrite:false,opacity:.72,metalness:.49,roughness:.14,
    side:T.DoubleSide,forceSinglePass:true});
  const mesh=new T.Mesh(geo,mat);
  mesh.name='Shards';
  mesh.frustumCulled=false;
  mesh.raycast=()=>{};
  mesh.position.copy(origin);
  mesh.rotation.z=turn;
  pickup.add(mesh);
  let age=0,active=true;
  const q=new T.Quaternion(),p=new V();
  function step(dt){
    if(!active)return false;
    age+=dt;
    active=false;
    for(const piece of pieces){
      if(piece.done)continue;
      const {pos,v,axis,spin,start,end}=piece;
      pos.addScaledVector(v,dt);
      pos.z-=4.905*dt*dt;v.z-=9.81*dt;
      let height=0;
      if(Math.abs(pos.x)<.79){
        if(windshield&&pos.y>=-2.09&&pos.y<-.85)height=1.083+.0295*(pos.y+1.939);
        else if(rearWindow&&pos.y>.30&&pos.y<2.08)height=.83;
        else if(windshield||rearWindow)height=1.103;
      }
      if(v.z<0&&pos.z<height+.015){
        pos.z=height+.015;
        v.multiplyScalar(.54);v.z*=-.55;
        if(++piece.bounces>=2){
          piece.done=true;
          piece.save=piece.save&&height>.8;
        }
      }
      if(age>1.45){piece.done=true;piece.save=false}
      if(piece.done&&!piece.save){
        coords.array.fill(0,start*3,end*3);continue;
      }
      if(piece.done){
        q.setFromAxisAngle(new V(1,0,0),Math.PI/2+slope);
        pos.z=height+.004;
      }else{
        q.setFromAxisAngle(axis,age*spin);
        active=true;
      }
      for(let i=start;i<end;i++){
        p.fromArray(vertices,i*3).applyQuaternion(q).add(pos);
        coords.setXYZ(i,p.x,p.y,p.z);
      }
    }
    coords.needsUpdate=true;
    return true;
  }
  step(0);
  return {step,dispose(){mesh.removeFromParent();geo.dispose();mat.dispose()}};
}

// Classify triangles, not just their material. Pneu is also used on the
// radiator, steering wheel and wipers; Parabrisa includes both wing mirrors.
function boundaries(mesh){
  const geo=mesh.geometry,pos=geo.attributes.position;
  const wheels=[],panes=[];
  const pane=spec=>{spec.faces=[];panes.push(spec);return spec};
  const windshield=pane({windshield:true,center:new V(0,-.7555,1.3415),width:1.52,
    height:Math.hypot(.249,.539),slope:Math.atan2(.249,.539),top:.73});
  const back=pane({rearWindow:true,center:new V(0,.379,1.362),width:1.367,height:.402});
  const sides={};
  for(const side of [-1,1]){
    for(const y of [front,rear])wheels.push({side,y,vertices:[],time:0,flat:false});
    sides[side]={
      mirror:pane({mirror:true,center:new V(side*1.013,-.64,1.333),width:.166,height:.126}),
      lamp:pane({lens:true,center:new V(side*.706,-2.17,.792),width:.19,height:.19}),
      tail:pane({tail:true,center:new V(side*.764,2.145,.741),width:.092,height:.215})
    };
  }
  const wheelMats=new Set(['Pneu','Cromo','Ferrugem','Ferro']);
  const part=new Map(),points=[new V(),new V(),new V()];
  let panel=-1,slot=-1;
  for(const group of geo.groups){
    const name=mesh.material[group.materialIndex].name;
    for(let i=group.start;i<group.start+group.count;i+=3){
      for(let k=0;k<3;k++)points[k].fromBufferAttribute(pos,i+k).applyMatrix4(local);
      const {x,y}=points[0],side=x>0?1:-1;
      const glass=sides[side];
      const window=name==='Parabrisa'?(Math.abs(x)>.92?glass.mirror:windshield)
        :name==='Vidro'?back:name==='Lanterna'?glass.tail
        :name==='Lente'||(name==='Cromo'&&points.every(p=>p.y<-2.1575&&p.z>.69&&Math.abs(p.x)>.572))?glass.lamp:null;
      if(window){
        window.faces.push(i);
        part.set(i,window);
      }else if(wheelMats.has(name)){
        const wheel=wheels[(side>0?2:0)+(y<0?0:1)];
        if(points.every(p=>p.x*side>.6&&(p.y-wheel.y)**2+(p.z-.347)**2<.358**2)){
          wheel.vertices.push(i,i+1,i+2);
          part.set(i,wheel);
        }
      }else if(name==='Lata'&&panel===-1&&points.every(p=>p.y>.29&&p.y<.365&&p.z>1.1)){
        panel=i;slot=group.materialIndex;
      }
    }
  }
  if(panel!==-1)windowFrame(mesh,panel,slot,windshield,part);
  return {part,wheels,panes};
}

export function createDamage(scene,pickup,invalidate=()=>{}){
  const {part,wheels,panes}=boundaries(pickup);
  const geo=pickup.geometry,pos=geo.attributes.position,normals=geo.attributes.normal;
  // Keep the rest state unmodified throughout every animation, even when a
  // second wheel is shot before the suspension settles from the first.
  const rest=new T.Float32BufferAttribute(new Float32Array(pos.count*3),3);
  const normal=normals?new T.Float32BufferAttribute(new Float32Array(pos.count*3),3):null;
  for(let i=0;i<pos.count;i++){
    rest.setXYZ(i,pos.getX(i),pos.getY(i),pos.getZ(i));
    if(normal)normal.setXYZ(i,normals.getX(i),normals.getY(i),normals.getZ(i));
  }
  const pieces=[];
  const p=new V(),n=new V();
  function changed(){
    pos.needsUpdate=true;if(normals)normals.needsUpdate=true;
    geo.boundingSphere=null;geo.boundingBox=null;
    pickup.updateMatrixWorld(true);
    invalidate();
  }
  changed();
  function hit(contact,direction){
    if(contact.object!==pickup||!contact.face)return null;
    const piece=part.get(contact.face.a);
    if(!piece)return null;
    contact.skipMark=true;
    if(piece.vertices){
      const name=pickup.material[contact.face.materialIndex].name;
      // The black vent holes in the metal hub are not part of the tire.
      if(name!=='Pneu'||piece.flat||Math.abs(p.fromBufferAttribute(rest,contact.face.a).applyMatrix4(local).x)>.87)return null;
      piece.flat=true;
      return 'tire';
    }
    if(piece.broken)return null;
    piece.broken=true;
    const toCab=pickup.matrixWorld.clone().invert().premultiply(local);
    const point=contact.point.clone().applyMatrix4(toCab);
    pieces.push(glassBurst(pickup,piece,point,direction.clone().transformDirection(toCab)));
    // Remove the actual triangles immediately, including both sides and any
    // lens fluting. A second shot in this frame can already reach the seat.
    for(const i of piece.faces){
      p.fromBufferAttribute(rest,i);
      pos.setXYZ(i+1,p.x,p.y,p.z);pos.setXYZ(i+2,p.x,p.y,p.z);
    }
    changed();
    return 'glass';
  }
  function settle(){
    const [lf,lb,rf,rb]=wheels.map(w=>w.travel);
    // Least-squares plane through the four spring heights, with the unused
    // diagonal component absorbed by suspension articulation.
    const dx=(lf+lb-rf-rb)/2/track;
    const dy=(lf+rf-lb-rb)/2/(rear-front);
    const tilt=new V(-dx*c+dy*s,-dx*s-dy*c,1).normalize();
    pickup.quaternion.setFromUnitVectors(new V(0,0,1),tilt);
    pickup.position.copy(middle).applyQuaternion(pickup.quaternion).negate().add(middle);
    pickup.position.z-=(lf+lb+rf+rb)*.25;
    pickup.updateMatrix();
    const inverse=pickup.matrix.clone().invert(),untwist=pickup.quaternion.clone().invert();
    for(const wheel of wheels){
      const squash=wheel.travel/drop;
      for(const i of wheel.vertices){
        p.fromBufferAttribute(rest,i);
        // Keep the rim circular, compress only the lower rubber and displace
        // the sidewalls laterally into a wider footprint at the road.
        const z=p.z;
        p.z=Math.max(-.006,z-wheel.travel);
        if(z<.25&&squash){
          const lateral=(p.x-origin.x)*c+(p.y-origin.y)*s;
          // Keep the tire bead tucked under the chrome lip. The tread
          // widens, but neither the wheel nor the lug nuts are stretched.
          const axial=Math.abs(lateral);
          const bead=1-T.MathUtils.smoothstep(axial,.847,.868);
          const spread=T.MathUtils.clamp((axial-.737)*12,-1,1)*wheel.side*bead;
          const patch=1-T.MathUtils.smoothstep(z,.061,.249);
          const swell=squash*patch*(.028+.029*Math.sin(Math.max(0,z)*14))*spread;
          p.x+=c*swell;p.y+=s*swell;
        }
        p.applyMatrix4(inverse);
        pos.setXYZ(i,p.x,p.y,p.z);
        if(normal){
          n.fromBufferAttribute(normal,i).applyQuaternion(untwist);
          normals.setXYZ(i,n.x,n.y,n.z);
        }
      }
    }
    changed();
  }
  function advance(dt){
    let dirty=false;
    for(const piece of pieces)if(piece.step(dt))dirty=true;
    let moving=false;
    for(const wheel of wheels){
      if(!wheel.flat||wheel.time>=downTime)continue;
      wheel.time=Math.min(downTime,wheel.time+dt);
      const t=wheel.time/downTime;
      wheel.travel=drop*(1-(1-t)**2.1);
      moving=true;
    }
    if(moving)settle();
    return moving||dirty;
  }
  function clear(){
    const damaged=pieces.length||wheels.some(w=>w.flat);
    for(const pane of panes)pane.broken=false;
    for(const piece of pieces)piece.dispose();
    pieces.length=0;
    for(const wheel of wheels){
      wheel.time=wheel.travel=0;wheel.flat=false;
    }
    if(!damaged)return;
    pickup.position.set(0,0,0);
    pickup.quaternion.identity();
    for(let i=0;i<pos.count;i++){
      pos.setXYZ(i,rest.getX(i),rest.getY(i),rest.getZ(i));
      if(normal)normals.setXYZ(i,normal.getX(i),normal.getY(i),normal.getZ(i));
    }
    changed();
  }
  clear();
  return {hit,advance,clear};
}
