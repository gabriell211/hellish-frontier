"""Bake local sky visibility, aging and diffuse colour variation at mesh corners.
Run after bake.py. Requires embreex, SciPy, Pillow and NumPy. No image source required.
"""
import skylight
import zlib
import json
from pathlib import Path
import numpy as np
from embreex import rtcore_scene
from embreex.mesh_construction import TriangleMesh

root = Path(__file__).resolve().parents[1] / 'Field'
scene = json.loads((root/'scene.json').read_text())
folder = root/'Meshes'
mesh = {name: np.frombuffer(zlib.decompress((folder/(name+'.hfm')).read_bytes()),'<f4').reshape(-1,8)
        for name in scene['meshes']}
rng = np.random.default_rng(5563)


def visibility(accel, data, count, reach, bias):
    # Origins are offset into the face to avoid leaks along sharp edges.
    q = data[:,:3]
    center = np.repeat(q.reshape(-1,3,3).mean(axis=1),3,axis=0)
    n = data[:,3:6].copy()
    pts = q + (center-q)*.071 + n*bias
    f = np.zeros(len(data),np.float32)
    for i in range(count):
        a = i*2.399963
        z = np.float32((i+.5)/count*2-1)
        r = np.sqrt(1-z*z)
        v = np.array([r*np.sin(a),r*np.cos(a),z],np.float32)
        d = n + v
        length = np.linalg.norm(d,axis=1)
        d /= np.maximum(length,.001)[:,None]
        t = accel.run(pts,d,query='DISTANCE')
        # Near contacts remove more light than an obstruction across the street.
        f += np.minimum(1, t/reach)**.45
    return f/count


def bake(targets,reach,bias,samples,sky=None):
    bvh=rtcore_scene.EmbreeScene()
    soup=np.ascontiguousarray(np.concatenate([mesh[key][:,:3] for key in targets]).reshape(-1,3,3))
    geom=TriangleMesh(bvh,soup)
    for key in targets:
        data=mesh[key]
        ao=np.concatenate([visibility(bvh,data[j:j+90000],samples,reach,bias)
                           for j in range(0,len(data),90000)])
        if key=='Palms': ao=.59+.41*ao
        shade=np.tile((.25+.75*ao**1.38)[:,None],(1,3))
        if key=='Carbine':
            from patina import edge_wear
            wear=edge_wear(data)
        offset=0
        for sec in scene['meshes'][key]['sections']:
            end=offset+sec['vertices']
            rgb=shade[offset:end]
            x,y,z=data[offset:end,:3].T
            mat=sec['material']
            if mat in ('Rua','Vista','Luz'):rgb[:]=1
            if mat in ('Pedra','Azul','Ocre','Cal','Indigo','Reparo','Barro','PortaAzul','PortaCedro'):
                # Rain splash, rising damp and run-off from upper cornices.
                u=x+y
                m=np.sin(u*2.33)+.65*np.cos(u*7)+.43*np.cos(u*14.7)+.19*np.sin(u*32)
                damp=np.clip((1.22+.24*m-z)*1.23,0,1)
                tide=np.clip(.4+.4*np.sin(u*6.5)+.17*np.sin(u*27.7),0,1)
                rgb *= 1-damp[:,None]*np.array([.49,.42,.56])
                if mat not in ('Indigo','PortaAzul','PortaCedro'):
                    rgb *= 1-.23*tide[:,None]*np.clip((z%3.34-.5)*.43,0,1)[:,None]
            elif key=='Carbine' and scene['materials'][mat]['surface']=='Grafite':
                rgb *= .83+.49*wear[offset:end,None]
            elif key=='Palms':
                v=np.sin(x*5+y*1.3)+np.sin(z*8+x)
                rgb *= 1+v[:,None]*np.array([.117,.077,.037])
            offset=end
        local = np.uint8(np.clip(shade,0,1)*255+.5)
        if sky is not None:
            colours = local.astype(np.float32)/255
            skylight.modulate(sky,key,data,colours)
            offset = 0
            for sec in scene['meshes'][key]['sections']:
                end = offset+sec['vertices']
                # The road uses a texture to retain shadows between distant vertices.
                if sec['material']=='Rua':
                    colours[offset:end]=1
                offset=end
            local = np.uint8(np.clip(colours,0,1)*255+.5)
        local.tofile(folder/(key+'_AO.hfm'))
        print(key,len(ao)*samples,'rays',flush=True)


if __name__=='__main__':
    import ground
    sky = skylight.probe(mesh)
    bake(['Village','Pickup','Outpost','Palms','Stands'],1.85,.0045,28,sky)
    bake(['Carbine'],.17,.00016,36)
    ground.bake(sky)
