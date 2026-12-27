import * as T from '/node_modules/three/build/three.module.js';

// Project the current truck triangles onto the same wind-slanted texel
// centres as Art/runoff.py. This also removes the shadow of broken panes.
export function projectTruck(mesh,heights,width,height){
  const positions=mesh.geometry.attributes.position;
  const a=new T.Vector3(),b=new T.Vector3(),c=new T.Vector3();
  function project(p,i){
    p.fromBufferAttribute(positions,i).applyMatrix4(mesh.matrix);
    p.x=(p.x+.16*p.z+8)*32-.5;
    p.y=(p.y+.05*p.z+7)*32-.5;
  }
  for(let i=0;i<positions.count;i+=3){
    project(a,i);project(b,i+1);project(c,i+2);
    const left=Math.max(0,Math.ceil(Math.min(a.x,b.x,c.x)));
    const right=Math.min(width-1,Math.floor(Math.max(a.x,b.x,c.x)));
    if(left>right)continue;
    const top=Math.max(0,Math.ceil(Math.min(a.y,b.y,c.y)));
    const bottom=Math.min(height-1,Math.floor(Math.max(a.y,b.y,c.y)));
    if(top>bottom)continue;
    b.sub(a);c.sub(a);
    const area=b.x*c.y-b.y*c.x;
    if(Math.abs(area)<1e-8)continue;
    for(let y=top;y<=bottom;y++)for(let x=left;x<=right;x++){
      const u=((x-a.x)*c.y-(y-a.y)*c.x)/area;
      const v=((y-a.y)*b.x-(x-a.x)*b.y)/area;
      if(u<0||v<0||u+v>1)continue;
      const z=a.z+u*b.z+v*c.z;
      const k=y*width+x;
      if(z>0)heights[k]=Math.max(heights[k],Math.round(255*Math.sqrt(z/16)));
    }
  }
}

function channel(image){
  const canvas=document.createElement('canvas');
  canvas.width=image.width;canvas.height=image.height;
  const ctx=canvas.getContext('2d');
  ctx.drawImage(image,0,0);
  const rgba=ctx.getImageData(0,0,image.width,image.height).data;
  const red=new Uint8Array(image.width*image.height);
  for(let i=0;i<red.length;i++)red[i]=rgba[4*i];
  return red;
}

export function movableCover(mesh,canopy,parking){
  const {width,height}=canopy.image;
  const patch=channel(parking.image),stride=parking.image.width;
  const data=channel(canopy.image);
  const cover=new T.DataTexture(data,width,height,T.RedFormat);
  return ()=>{
    // Restore just the parking bay before projecting the new pose.
    for(let i=0;i<patch.length;i+=stride)
      data.set(patch.subarray(i,i+stride),(480+i/stride)*width+96);
    projectTruck(mesh,data,width,height);
    cover.needsUpdate=true;
    return cover;
  };
}
