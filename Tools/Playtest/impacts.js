import * as T from '/node_modules/three/build/three.module.js';

const V=T.Vector3, up=new V(0,1,0), random=Math.random, tau=Math.PI*2;
const between=(a,b)=>a+(b-a)*random();
const ignore=()=>{};
const kinds=new Map();
for(const [kind,names] of Object.entries({
  glass:'Parabrisa Vidro Luz Lanterna Lente Car_Optic',
  rubber:'Pneu Car_Carbon Car_Polymer',
  cloth:'Banco Cordao Juta JutaClara JutaGasta Car_Glove Car_Webbing Car_Sleeve',
  wood:'Indigo Madeira Marca PortaAzul PortaCedro Coqueiro Casca CaixaVerde CaixaClara CaixaGasta',
  stone:'Azul Cal Pedra Barro Reparo Ocre Telha Rua',
  earth:'Limo Areia',
  leaf:'Carmim Jade Lima Mata Musgo Oliva Flor Petala Verde',
  metal:'Ferro Cinta Rebite Ouro Ferrugem Cromo Lata Alvo Giz'
}))for(const n of names.split(' '))kinds.set(n,kind);

function surface(name,obj,normal,rain,uv,point){
  if(name==='Vista'||obj.name==='Hills')return null;
  if(name==='Reparo'&&obj.name==='Range'&&point.y<.14&&normal.y>.75)return 'earth';
  if((name==='Musgo'||name==='Mata')&&point.y<.03&&normal.y>.85)return 'earth';
  if(name.startsWith('Bot_'))return 'leaf';
  if(obj.name==='Bot'&&name==='CaixaGasta')return 'metal';
  if(obj.name==='Pickup'&&(name==='Ocre'||name==='Telha'))return 'metal';
  if(name==='Rua'&&normal.y>.72){
    // Same broad wetness field as the street shader. More paving gets
    // covered as the showers intensify. The underside always stays dry.
    const x=uv?.x||0,y=uv?.y||0;
    const soak=.45+.31*Math.sin(x*3.78+y*1.71)+.17*Math.cos(y*2.41-x*2.19);
    if(rain>.12&&soak<rain+.13)return 'water';
  }
  return kinds.get(name)||(name.startsWith('Car_')?'metal':null);
}

// Work in the hit's tangent plane, keeping relief as the third component.
// Exported surfaces use triangle soup. The other half of a quad and adjoining
// facets are close in its material section, even on the half-million-face trees.
function receivers(hit,basis,radius,masonry){
  const {object,face,faceIndex}=hit,geo=object.geometry;
  const positions=geo.attributes.position,index=geo.index;
  const transform=basis.clone().invert().multiply(object.matrixWorld);
  const point=i=>new V().fromBufferAttribute(positions,i).applyMatrix4(transform);
  const triangles=[];
  let interior=false;
  function add(a,b,c,primary){
    if(!primary&&(Math.min(a.x,b.x,c.x)>radius||Math.max(a.x,b.x,c.x)<-radius||
      Math.min(a.y,b.y,c.y)>radius||Math.max(a.y,b.y,c.y)<-radius))return;
    const n=new V().crossVectors(b.clone().sub(a),c.clone().sub(a)).normalize();
    if(Math.abs(n.z)<.95)return;
    const z=n.dot(a)/n.z;
    if(!primary&&Math.abs(z)>.002)return;
    const corners=n.z<0?[a,c,b]:[a,b,c],edges=[];
    let nearest=Infinity;
    for(let i=0;i<3;i++){
      const p=corners[i],q=corners[(i+1)%3],x=p.y-q.y,y=q.x-p.x;
      const d=-x*p.x-y*p.y;
      const span=d/Math.hypot(x,y);
      if(span < -radius)return;
      nearest=Math.min(nearest,span);
      edges.push({x,y,d});
    }
    if(primary&&nearest>=radius)interior=true;
    triangles.push({edges,z,dx:-n.x/n.z,dy:-n.y/n.z,
      minX:Math.min(a.x,b.x,c.x),maxX:Math.max(a.x,b.x,c.x),
      minY:Math.min(a.y,b.y,c.y),maxY:Math.max(a.y,b.y,c.y)});
  }
  add(point(face.a),point(face.b),point(face.c),true);
  if(!interior&&Number.isInteger(faceIndex)){
    const offset=faceIndex*3;
    const group=geo.groups.find(g=>offset>=g.start&&offset<g.start+g.count);
    const first=group?.start||0,last=group?first+group.count:(index||positions).count;
    const corner=i=>point(index?index.getX(i):i);
    if(masonry){
      // Facade grid rows can be hundreds of triangles apart. Search the
      // whole material, projecting just the faces near the impact.
      const bound=new T.Box3(new V(-radius,-radius,-.025),new V(radius,radius,.025));
      bound.applyMatrix4(transform.clone().invert());
      const box=new T.Box3(),p=new V();
      for(let j=first;j+2<last&&triangles.length<96;j+=3){
        if(j===offset)continue;
        box.makeEmpty();
        for(let k=j;k<j+3;k++)box.expandByPoint(p.fromBufferAttribute(positions,index?index.getX(k):k));
        if(bound.intersectsBox(box))add(corner(j),corner(j+1),corner(j+2),false);
      }
    }else{
      for(let k=3;k<=288&&triangles.length<16;k+=3){
        for(const j of [offset-k,offset+k]){
          if(j>=first&&j+2<last)add(corner(j),corner(j+1),corner(j+2),false);
        }
      }
    }
  }
  return {triangles,interior};
}

function clip(poly,edges){
  for(const edge of edges){
    const inside=p=>edge.x*p.x+edge.y*p.y+edge.d;
    const out=[];
    let a=poly[poly.length-1],da=inside(a);
    for(const b of poly){
      const db=inside(b);
      if((da<0)!==(db<0))out.push(a.clone().lerp(b,da/(da-db)));
      if(db>=0)out.push(b);
      a=b;da=db;
    }
    if(out.length<3)return [];
    poly=out;
  }
  return poly;
}

// Exposed mortar has irregular dark patches and a fine chalky rim. Generate
// the mottling once, then mipmap it so distant marks do not shimmer.
function aggregate(){
  const width=320,pixels=new Uint8Array(width*width*4);
  const grid=Float32Array.from({length:256*256},()=>random()-.5);
  const sample=(i,j)=>grid[(i&255)+((j&255)<<8)];
  function grain(x,y){
    const i=Math.floor(x),j=Math.floor(y),u=x-i,v=y-j;
    return (1-v)*((1-u)*sample(i,j)+u*sample(i+1,j))+
      v*((1-u)*sample(i,j+1)+u*sample(i+1,j+1));
  }
  for(let i=0;i<width*width;i++){
    const x=3.4*((i%width+.5)/width-.5),y=3.4*((Math.floor(i/width)+.5)/width-.5);
    const r=Math.sqrt(x*x+y*y);
    const coarse=grain(x*4,y*4),fine=grain(x*26,y*26),dust=random()-.5;
    const depth=r+.38*coarse+.28*grain(x*11,y*11)+.19*fine+.084*dust;
    // Broken aggregate between the shadowed core and the outer chalk.
    const scatter=.93+.38*fine+.51*dust;
    const mortar=depth<.27?12:depth<.39?43:depth<.57?91:depth<.81?151:244;
    const value=Math.min(255,Math.round(mortar*scatter));
    pixels[i*4]=pixels[i*4+1]=pixels[i*4+2]=value;
    pixels[i*4+3]=depth<1.12?255:0;
  }
  // Untextured fracture lines and isolated paint flakes use this corner.
  for(let i=0;i<40;i++)pixels.fill(255,4*i*width,4*(i*width+40));
  const tex=new T.DataTexture(pixels,width,width);
  tex.colorSpace=T.SRGBColorSpace;
  tex.minFilter=T.LinearMipmapLinearFilter;
  tex.magFilter=T.LinearFilter;
  tex.generateMipmaps=true;
  tex.needsUpdate=true;
  return tex;
}

// A chipped wall is built up from the dark bore, aggregate, broken render
// and torn top coat. Its lip stands a few millimetres proud of the wall.
// Each facet, including the narrow branches, is clipped to receiving faces.
function crater(radial,facet,brick,granite){
  const clay=brick?0xca7857:granite?0xc2bbb2:0xd7c0a6;
  const chalk=brick?0xdb895f:granite?0xd3cec4:0xfdf2dd;
  const center=new V(),steps=30,ring=[];
  const phase=random()*tau;
  for(let i=0;i<steps;i++){
    const a=tau*(i+between(-.26,.26))/steps;
    const shape=1+.14*Math.cos(3*a+phase)+.11*Math.sin(5*a-phase);
    const bore=between(.17,.32)*shape;
    const cut=between(.34,.67)*shape;
    const shoulder=between(.68,.91)*shape;
    const edge=shoulder+between(.14,.31);
    ring.push({a,edge,
      hole:radial(a,bore,.003),
      inner:radial(a,cut,between(.006,.022)),
      rim:radial(a,shoulder,between(.027,.085)),
      flake:radial(a,edge,.002)});
  }
  for(let i=0;i<steps;i++){
    const p=ring[i],q=ring[(i+1)%steps];
    facet(center,p.hole,q.hole,clay,.46,true);
    facet(p.hole,p.inner,q.inner,clay,.81,true);
    facet(p.hole,q.inner,q.hole,clay,.66,true);
    facet(p.inner,p.rim,q.rim,clay,between(.79,1.15),true);
    facet(p.inner,q.rim,q.inner,clay,between(.71,.98),true);
    facet(p.rim,p.flake,q.rim,chalk,between(.82,1.07),true);
    facet(p.flake,q.flake,q.rim,chalk,between(.77,1.06),true);
    if(random()<.42){
      const r=p.edge+between(.06,.31);
      facet(radial(p.a,r),radial(p.a,r+between(.036,.17)),
        radial(p.a+.08,r+.063,.015),chalk,between(.47,1.3));
    }
  }
  function split(angle,start,reach,count,width){
    let a=angle,prev=radial(a,start,.005);
    for(let i=0;i<count;i++){
      const t=(i+1)/count,r=start+reach*t;
      a+=between(-.082,.082);
      const next=radial(a,r,.005);
      const edge=radial(a+Math.PI*.5,width*(1-.86*t));
      const p=prev.clone().add(edge),q=next.clone().add(edge);
      facet(prev,p,q,0x38291e);
      facet(prev,q,next,0x271e18);
      if(i<2)facet(prev,next,prev.clone().sub(edge),chalk,.89);
      if(count>3&&i===1&&random()<.5)split(a,r,reach*.47,3,width*.58);
      prev=next;
    }
  }
  for(let i=0;i<6;i++){
    const p=ring[5*i+Math.floor(random()*5)];
    split(p.a,p.edge-.05,between(.36,1.72),5,between(.027,.051));
  }
}

const rims={stone:0xc5b695,wood:0xcf985d,metal:0xaab0b1,glass:0xd3eff4,
  cloth:0xb49a71,rubber:0x50494a,earth:0x765233};
function stamp(hit,n,kind,tile,power,material,masonry,direction){
  const {object,point}=hit;
  const wood=kind==='wood',glass=kind==='glass',metal=kind==='metal';
  const scale=masonry?power:power*between(.88,1.09);
  const size=scale*({stone:masonry ? .052 : .032,wood:.021,metal:.024,glass:.03,
    cloth:.016,rubber:.015,earth:.035})[kind];
  const u=new V().crossVectors(Math.abs(n.y)<.96?up:new V(0,0,1),n).normalize();
  u.applyAxisAngle(n,wood?between(-.16,.16):tau*random());
  // Grazing hits chip a longer oval in the direction of travel.
  let stretch=1;
  if(masonry&&direction.dot(n)>-.93){
    u.copy(direction).projectOnPlane(n).normalize();
    stretch+=.47*(1+direction.dot(n));
  }
  const v=new V().crossVectors(n,u);
  const frame=new T.Matrix4().makeBasis(u,v,n).setPosition(point);
  const local=object.matrixWorld.clone().invert().multiply(frame);
  const {triangles,interior}=receivers(hit,frame,size*(masonry?3.4*stretch:glass?6:wood?3.9:1.9),masonry);
  const coords=[],colors=[],uv=[],col=new T.Color();
  const rim=tile?0xbd6c44:rims[kind];
  const emit=(p,f,texture)=>{
    const position=new V(p.x,p.y,p.z+.00016+f.z+p.x*f.dx+p.y*f.dy).applyMatrix4(local);
    coords.push(position.x,position.y,position.z);
    colors.push(col.r,col.g,col.b);
    if(texture)uv.push(.5+p.x/(3.4*size*stretch),.5+p.y/(3.4*size));
    else if(masonry)uv.push(0,0);
  };
  function facet(a,b,c,tint,value=1,texture=false){
    if(coords.length>=9*1500)return;
    col.setHex(tint).multiplyScalar(value);
    const minX=Math.min(a.x,b.x,c.x),maxX=Math.max(a.x,b.x,c.x);
    const minY=Math.min(a.y,b.y,c.y),maxY=Math.max(a.y,b.y,c.y);
    for(const f of triangles){
      if(f.minX>maxX||f.maxX<minX||f.minY>maxY||f.maxY<minY)continue;
      const poly=interior?[a,b,c]:clip([a,b,c],f.edges);
      for(let j=2;j<poly.length;j++){
        emit(poly[0],f,texture);emit(poly[j-1],f,texture);emit(poly[j],f,texture);
      }
    }
  }
  const steps=glass?15:metal?22:18;
  const axis=wood?1.68:1;
  const radial=(angle,r,h=0)=>new V(size*stretch*r*Math.cos(angle),size*axis*r*Math.sin(angle),h*size);
  if(masonry){
    crater(radial,facet,tile,masonry==='Pedra');
  }else{
    const bore=[],wall=[],lip=[],outer=[];
    for(let i=0;i<steps;i++){
      const a=i*tau/steps;
      const variation=metal?between(.9,1.09):between(.7,1.29);
      bore.push(radial(a,.29*variation,.004));
      wall.push(radial(a,.43*variation,.035));
      lip.push(radial(a,.60*variation,between(.067,.176)));
      outer.push(radial(a,variation*between(.9,1.13)));
    }
    // Small raised lip, torn paint, shadowed throat and a jagged inner bevel.
    const origin=new V();
    for(let i=0;i<steps;i++){
      const j=(i+1)%steps;
      facet(origin,bore[i],bore[j],0x080605);
      facet(bore[i],wall[i],wall[j],0x191411);
      facet(bore[i],wall[j],bore[j],0x100e0c);
      facet(wall[i],lip[i],lip[j],rim,between(.13,.39));
      facet(wall[i],lip[j],wall[j],rim,between(.1,.21));
      if(metal||glass||random()>.15){
        facet(lip[i],outer[i],lip[j],rim,between(.45,1.25));
        facet(outer[i],outer[j],lip[j],rim,between(.24,.8));
      }
      if(glass||random()<(wood ? .45 : .22)){
        const angle=wood?(i%2?Math.PI*.5:-Math.PI*.5)+between(-.31,.31):i*tau/steps;
        const reach=glass?between(2.25,5.7):between(1.05,wood?2.12:1.65);
        let prev=radial(angle,.64,.04);
        const segments=glass?6:2;
        for(let k=1;k<=segments;k++){
          const r=.64+(reach-.64)*k/segments;
          const next=radial(angle+between(-.095,.095),r,.009);
          const width=size*(glass ? .046 : .088)*(1-.72*k/segments);
          const edge=new V(-Math.sin(angle),Math.cos(angle),0).multiplyScalar(width);
          const p=prev.clone().add(edge),q=next.clone().add(edge);
          facet(prev,p,q,glass?0xe2f8ff:rim,.91);
          facet(prev,q,next,glass?0x92c7d4:rim,.64);
          if(glass&&k===2)facet(p,prev,radial(angle+.31,r*1.34,.009),0xb5d2da);
          prev=next;
        }
      }
    }
  }
  if(!coords.length)return null;
  const geo=new T.BufferGeometry();
  geo.setAttribute('position',new T.Float32BufferAttribute(coords,3));
  geo.setAttribute('color',new T.Float32BufferAttribute(colors,3));
  if(masonry)geo.setAttribute('uv',new T.Float32BufferAttribute(uv,2));
  geo.computeVertexNormals();
  const mark=new T.Mesh(geo,material);
  mark.raycast=ignore;
  mark.name='Impact';
  mark.renderOrder=1;
  object.add(mark);
  return mark;
}

// One camera-facing batch for the expanding dust and steam. Horizontal
// rings share its buffer but expand in world XZ on the wet paving.
function plumes(scene,limit){
  const geo=new T.InstancedBufferGeometry();
  geo.setAttribute('position',new T.Float32BufferAttribute([-1,-1,0,1,-1,0,1,1,0,-1,1,0],3));
  geo.setIndex([0,1,2,0,2,3]);
  for(const key of ['center','pigment','phase']){
    const field=new T.InstancedBufferAttribute(new Float32Array(limit*4),4);
    field.setUsage(T.DynamicDrawUsage);
    geo.setAttribute(key,field);
  }
  const mat=new T.ShaderMaterial({
    transparent:true,side:T.DoubleSide,depthWrite:false,forceSinglePass:true,
    vertexShader:`
      attribute vec4 center,pigment,phase;
      varying vec4 ink;
      varying vec3 shape;
      void main(){
        vec2 p=position.xy*center.w;
        vec4 mv=viewMatrix*vec4(center.xyz,1.);
        if(phase.z>.5)mv+=viewMatrix*vec4(p.x,0.,p.y,0.);
        else mv.xy+=p;
        shape=vec3(mat2(phase.x,phase.y,-phase.y,phase.x)*position.xy,phase.z);
        ink=pigment;
        gl_Position=projectionMatrix*mv;
      }`,
    fragmentShader:`
      varying vec4 ink;
      varying vec3 shape;
      float hash(vec2 p){return fract(sin(dot(p,vec2(121.7,36.1)))*43124.512);}
      float mist(vec2 p){
        vec2 i=floor(p),t=fract(p);
        t=t*t*(3.-2.*t);
        return mix(mix(hash(i),hash(i+vec2(1,0)),t.x),
                   mix(hash(i+vec2(0,1)),hash(i+vec2(1)),t.x),t.y);
      }
      void main(){
        float r=length(shape.xy);
        if(r>=1.)discard;
        float opacity;
        if(shape.z>.5){
          opacity=(1.-smoothstep(.008,.026,abs(r-.93)))+
               .36*(1.-smoothstep(.015,.052,abs(r-.71)));
        }else{
          float f=.62*mist(shape.xy*3.7)+.26*mist(shape.xy*9.8)+.12*mist(shape.xy*21.);
          opacity=max(0.,1.-r*r)*(1.-smoothstep(.44,1.,r))*smoothstep(.13,.79,f);
        }
        gl_FragColor=vec4(ink.rgb,ink.a*opacity);
        #include <tonemapping_fragment>
        #include <colorspace_fragment>
      }`
  });
  const mesh=new T.Mesh(geo,mat);
  mesh.raycast=ignore;mesh.frustumCulled=false;mesh.visible=false;mesh.renderOrder=3;
  scene.add(mesh);
  return (list)=>{
    mesh.visible=!!list.length;
    geo.instanceCount=list.length;
    if(!mesh.visible)return;
    const {center,pigment,phase}=geo.attributes;
    for(let i=0;i<list.length;i++){
      const p=list[i],t=p.age/p.life,c=p.col;
      center.setXYZW(i,p.at.x,p.at.y,p.at.z,p.size*(.14+.86*Math.sqrt(t)));
      pigment.setXYZW(i,c.r,c.g,c.b,p.opacity*(1-t)*(1-t));
      phase.setXYZW(i,Math.cos(p.angle),Math.sin(p.angle),+p.ring,0);
    }
    center.needsUpdate=pigment.needsUpdate=phase.needsUpdate=true;
  };
}

const profiles={
  // Count, base colour, typical fragment radius, length ratio, speed.
  stone:[13,0xbba88f,.009,1.4,2.75],
  metal:[6,0x90939a,.006,2.1,3.2],
  glass:[17,0xc1e6f3,.006,2.8,3.4],
  wood:[13,0xb8864f,.005,4.4,2.6],
  rubber:[7,0x393632,.006,1.6,2.1],
  cloth:[8,0xb39a74,.0025,5,1.45],
  leaf:[7,0x638035,.012,1.7,1.85],
  earth:[17,0x71573a,.012,1.25,2.5],
  water:[23,0xa7dbe7,.005,2.1,3.55]
};
const limits={bits:240,streaks:144,smoke:80,marks:56,walls:128};
function instanced(scene,geo,mat,limit){
  const batch=new T.InstancedMesh(geo,mat,limit);
  batch.raycast=ignore;batch.frustumCulled=false;batch.visible=false;
  batch.instanceMatrix.setUsage(T.DynamicDrawUsage);
  batch.count=0;
  scene.add(batch);
  return batch;
}

function remove(mark){
  mark.removeFromParent();
  mark.geometry.dispose();
}

export function createImpacts(scene){
  const marks=[],walls=[],bits=[],streaks=[],smoke=[];
  const common={vertexColors:true,flatShading:true,side:T.DoubleSide,
    polygonOffset:true,polygonOffsetFactor:-1,polygonOffsetUnits:-1};
  const matte=new T.MeshStandardMaterial({...common,roughness:.92});
  const plaster=new T.MeshStandardMaterial({...common,roughness:1,map:aggregate(),alphaTest:.47});
  const dent=new T.MeshStandardMaterial({...common,roughness:.46,metalness:.59});
  const crack=new T.MeshStandardMaterial({...common,roughness:.17,metalness:.18});
  const chips=instanced(scene,new T.OctahedronGeometry(1),
    new T.MeshStandardMaterial({roughness:.62,flatShading:true}),limits.bits);
  const sparks=instanced(scene,new T.OctahedronGeometry(1),
    new T.MeshBasicMaterial({transparent:true,depthWrite:false,blending:T.AdditiveBlending}),limits.streaks);
  sparks.renderOrder=4;
  const drawSmoke=plumes(scene,limits.smoke);
  const tmp=new T.Object3D(),axis=new V(),color=new T.Color();
  const store=(list,max,p)=>{if(list.length===max)list.shift();list.push(p)};
  let dirty=false;

  function hit(contact,direction,rain=0,gun=0,damage=null){
    if(!contact?.face||!contact.object?.geometry||!direction)return null;
    const {object,point,face}=contact;
    const mat=Array.isArray(object.material)?object.material[face.materialIndex]:object.material;
    const name=mat?.name||'';
    const n=face.normal.clone().applyNormalMatrix(new T.Matrix3().getNormalMatrix(object.matrixWorld));
    if(n.lengthSq()<.9)return null;
    if(n.dot(direction)>0)n.negate();
    // Chrome highlights model the fine fluting on the breakable lenses.
    const kind=damage==='glass'?'glass':surface(name,object,n,rain,contact.uv,point);
    if(!kind)return null;
    const tile=kind==='stone'&&(name==='Telha'||name==='Barro');
    const metal=kind==='metal',glass=kind==='glass',water=kind==='water';
    const power=[1,.82,1.36][gun]??1;
    const masonry=kind==='stone'&&Math.abs(n.y)<.62&&name!=='Telha'&&name!=='Rua'?name:null;
    if(!contact.skipMark&&kind!=='leaf'&&!water&&object.name!=='Bot'&&object.name!=='Plate'){
      const pool=masonry?walls:marks,limit=masonry?limits.walls:limits.marks;
      // A second hit in the same bore widens the spall. Replace the old
      // surface instead of stacking coplanar fragments that fight for depth.
      const old=masonry?walls.find(m=>m.parent===object&&m.userData.center.distanceToSquared(point)<.000049):null;
      const force=old?Math.min(1.8,Math.max(power,old.userData.force)+.14):power;
      const material=masonry?plaster:metal?dent:glass?crack:matte;
      const mark=stamp(contact,n,kind,tile,force,material,masonry,direction);
      if(mark){
        if(old)remove(walls.splice(walls.indexOf(old),1)[0]);
        if(masonry){
          mark.userData.center=point.clone();
          mark.userData.force=force;
          mark.receiveShadow=true;
        }
        if(pool.length===limit)remove(pool.shift());
        pool.push(mark);
      }
    }

    const reflection=direction.clone().reflect(n);
    const tangent=new V().crossVectors(n,Math.abs(n.y)<.95?up:new V(1,0,0)).normalize();
    const binormal=new V().crossVectors(n,tangent);
    // The oblique component survives on hard surfaces. No chip starts
    // behind the face, including hits against a double-sided door pane.
    function launch(speed,scatter,ricochet){
      const a=random()*tau;
      return n.clone().multiplyScalar(between(.34,1.05))
        .addScaledVector(tangent,Math.cos(a)*scatter)
        .addScaledVector(binormal,Math.sin(a)*scatter)
        .addScaledVector(reflection,ricochet).normalize().multiplyScalar(speed);
    }
    const [amount,base,radius,length,speed]=profiles[kind];
    const tint=tile?0xbf6741:masonry?(name==='Pedra'?0x9f978a:0xe8d9bc):base;
    const start=point.clone().addScaledVector(n,.006);
    for(let j=0;j<Math.round((amount+(masonry?7:0))*power);j++){
      const velocity=launch(speed*between(.31,1.43),between(.16,1.14),water ? .22 : .57);
      const tumbled=new V().randomDirection();
      const col=new T.Color(tint);
      if(mat?.color&&!glass&&!water)col.lerp(mat.color,masonry&&j%3===0 ? .91 : between(.1,.45));
      col.multiplyScalar(between(.52,1.26));
      store(bits,limits.bits,{at:start.clone(),velocity,age:0,life:between(.27,.69),
        size:radius*between(.49,1.4)*power,length:length*between(.74,1.32),
        spin:between(7,32),axis:tumbled,angle:random()*tau,col,water,
        drag:kind==='leaf'||kind==='cloth'?4.8:.77,normal:n,origin:point});
    }
    if(metal||glass){
      for(let j=0;j<(metal?16:4)*power;j++){
        const velocity=launch(between(2,9),between(.29,1.6),1.04);
        store(streaks,limits.streaks,{at:start.clone(),velocity,age:0,
          life:between(.063,.238),size:between(.0014,.0038),glass});
      }
    }
    function plume(ring,size,opacity,life){
      const at=start.clone(),velocity=ring?new V():launch(between(.35,1.29),between(.1,1.6),.36);
      if(ring)at.y-=.004;
      const col=new T.Color(ring||water?0xc5e0eb:metal?0x898278:tint);
      store(smoke,limits.smoke,{at,velocity,age:0,life,size,opacity,col,
        angle:random()*tau,ring});
    }
    if(water)plume(true,.49*power,.83,.59);
    const density=({stone:.8,earth:.74,wood:.55,water:.5,leaf:0})[kind]??.28;
    const dry=water?1:1-.42*rain;
    if(density)for(let i=0;i<7;i++){
      plume(false,between(.17,.43)*power*dry,density*dry,between(.29,.76));
    }
    dirty=true;
    return kind;
  }

  function draw(list,batch,glow){
    batch.count=list.length;
    batch.visible=!!list.length;
    if(!list.length)return;
    for(let i=0;i<list.length;i++){
      const p=list[i],t=p.age/p.life,r=p.size*Math.min(1,(1-t)*3);
      tmp.position.copy(p.at);
      if(glow||p.water){
        axis.copy(p.velocity).normalize();
        tmp.quaternion.setFromUnitVectors(up,axis);
      }else tmp.quaternion.setFromAxisAngle(p.axis,p.angle+p.age*p.spin);
      if(glow){
        tmp.scale.set(r,r+.008*p.velocity.length(),r);
        if(p.glass)color.setRGB(1.3,1.8,2.2);
        else color.setRGB(7,2.3*(1-t)+.15,.61*(1-t));
        color.multiplyScalar((1-t)*(1-t));
      }else{
        tmp.scale.set(r,r*p.length,r*.58);
        color.copy(p.col);
      }
      tmp.updateMatrix();
      batch.setMatrixAt(i,tmp.matrix);
      batch.setColorAt(i,color);
    }
    batch.instanceMatrix.needsUpdate=batch.instanceColor.needsUpdate=true;
  }

  function advance(dt){
    if(!dirty&&!bits.length&&!streaks.length&&!smoke.length)return false;
    dirty=false;
    const delta=Number.isFinite(dt)?Math.max(0,dt):0;
    for(const list of [bits,streaks,smoke]){
      for(let i=list.length-1;i>=0;i--){
        const p=list[i];
        // The shot occurred during the current frame. On a slow device
        // its first draw must still include the initial shower of sparks.
        const step=p.age===0&&delta<=.2?Math.min(.024,delta):delta;
        p.age+=step;
        if(p.age>=p.life){list.splice(i,1);continue}
        if(p.ring)continue;
        const haze=list===smoke;
        const drag=Math.exp(-(haze ? 4 : p.drag??1.9)*step);
        p.at.addScaledVector(p.velocity,step*(1+drag)*.5);
        p.velocity.multiplyScalar(drag);
        p.velocity.y+=(haze ? .55 : -9.81)*step;
        if(haze)p.angle+=step*.62;
        if(list===bits){
          const height=axis.subVectors(p.at,p.origin).dot(p.normal);
          if(height<0||p.at.y<-.035){
            if(p.water||p.bounced){list.splice(i,1);continue}
            const bounce=height<0?p.normal:up;
            p.at.addScaledVector(bounce,height<0?-height:-p.at.y);
            p.velocity.reflect(bounce).multiplyScalar(.29);
            p.bounced=true;
          }
        }
      }
    }
    draw(bits,chips,false);
    draw(streaks,sparks,true);
    drawSmoke(smoke);
    return true;
  }
  function clear(){
    for(const mark of marks)remove(mark);
    for(const scar of walls)remove(scar);
    walls.length=marks.length=0;
    clearDebris();
  }
  function clearDebris(){
    bits.length=streaks.length=smoke.length=0;
    chips.visible=sparks.visible=false;
    chips.count=sparks.count=0;
    drawSmoke(smoke);
    dirty=true;
  }
  return {hit,advance,clear,clearDebris};
}
