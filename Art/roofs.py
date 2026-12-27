"""Bake the wind-projected shelter for each detached training area (32 px/m)."""
from pathlib import Path
import zlib
import numpy as np
from PIL import Image
from embreex import rtcore_scene
from embreex.mesh_construction import TriangleMesh

root=Path(__file__).resolve().parents[1]/'Field'
for name in ['Urban','Range','Course','Workshop']:
    folder=root/('Armory' if name=='Workshop' else 'Campus')
    path=folder/(name+'.hfm')
    if not path.is_file(): continue
    mesh=np.frombuffer(zlib.decompress(path.read_bytes()),'<f4').reshape(-1,8)[:,:3]
    scene=rtcore_scene.EmbreeScene()
    geom=TriangleMesh(scene,np.ascontiguousarray(mesh.reshape(-1,3,3)))
    y,x=np.indices((1408,512),dtype='f').reshape(2,-1)
    direction=np.array([.16,.05,-1],dtype='f')
    source=np.stack(((x+.5)/32-8,(y+.5)/32-7,y*0),axis=-1)-22*direction
    height=22-scene.run(source,np.broadcast_to(direction,source.shape).copy(),query='DISTANCE')
    image=np.uint8(255*np.sqrt(np.clip(height/16,0,1))+.5).reshape(1408,512)
    Image.fromarray(image).save(root/'Textures'/('Cover'+name+'.png'))
    print(name, 'roof pixels', (image>92).sum())
