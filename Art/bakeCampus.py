"""Build the three annexes in two passes from the project root.

blender -b --python-exit-code 1 -P Art/bakeCampus.py
python Art/bakeCampus.py

The second command needs numpy and embreex. To rebuild just one area,
append -- Urban (or Range, Course or Door) to both commands.
"""
from pathlib import Path
import json
import sys
import zlib
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
FIELD = HERE.parent / 'Field'
BASE = FIELD / 'Campus'
MANIFEST = BASE / 'areas.json'
MATERIALS = json.loads((FIELD/'scene.json').read_text())['materials']
NAMES = ('Urban','Door','Range','Course','Plaza','Arena')
SELECTED = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else NAMES
assert SELECTED and set(SELECTED) <= set(NAMES)


def export(name,manifest):
    import bpy
    from campus import Site, urban, door
    if name in ('Plaza','Arena'):
        import promenade
        build = promenade.plaza if name=='Plaza' else promenade.arena
    elif name in ('Urban','Door'):
        build = urban if name=='Urban' else door
    else:
        import complexo
        build = complexo.firing_range if name=='Range' else complexo.course
    m = Site()
    build(m)
    if name=='Urban':
        manifest['walls']=m.walls
    sections=[]
    packed=bytearray()
    rng=np.random.default_rng(48249)
    for mat,(verts,faces) in sorted(m.batches.items()):
        assert mat in MATERIALS and mat!='Rua',mat
        me=bpy.data.meshes.new(name+'_'+mat)
        me.from_pydata(verts,[],faces)
        if mat.startswith('Bot_') or mat=='Coqueiro':
            me.polygons.foreach_set('use_smooth',np.ones(len(me.polygons),dtype='?'))
        me.update()
        assert not me.validate(),(name,mat)
        me.calc_loop_triangles()
        def values(coll,attrib,dtype,channels):
            out=np.empty(len(coll)*channels,dtype=dtype)
            coll.foreach_get(attrib,out)
            return out.reshape((-1,channels))
        idx=values(me.loop_triangles,'vertices','i',3)
        loops=values(me.loop_triangles,'loops','i',3)
        xyz=values(me.vertices,'co','f',3)[idx]
        normals=values(me.corner_normals,'vector','f',3)[loops]
        direction=values(me.loop_triangles,'normal','f',3)
        area=values(me.loop_triangles,'area','f',1).ravel()
        axis=abs(direction).argmax(axis=1)
        uv=xyz[:,:,[0,2]].copy()
        uv[axis==0]=xyz[axis==0][:,:,[1,2]]
        uv[axis==2]=xyz[axis==2][:,:,[0,1]]
        uv[:,:,1]*=-1
        uv/=MATERIALS[mat]['scale']
        if mat in ('PortaCedro','PortaAzul','Madeira','Pedra'):
            # Boards use the longest side for their grain. Vary the stone tile
            # origin from block to block without changing the texel density.
            labels=np.arange(len(verts))
            for _ in range(12):
                prev=labels.copy()
                np.minimum.at(labels,idx,labels[idx].min(axis=1)[:,None])
                labels=labels[labels]
                if np.array_equal(prev,labels):
                    break
            _,piece=np.unique(labels[idx[:,0]],return_inverse=True)
            extent=np.full((piece.max()+1,3),-np.inf)
            origin=-extent.copy()
            np.maximum.at(extent,piece,xyz.max(axis=1))
            np.minimum.at(origin,piece,xyz.min(axis=1))
            if mat!='Pedra':
                along=(extent-origin).argmax(axis=1)[piece]
                swap=(along!=2)&(axis!=along)&(axis!=2)
                uv[swap]=uv[swap,:,::-1]
            uv+=rng.random((len(extent),1,2))[piece]
        # Ignore microscopic triangles in the tessellation of decorative lettering.
        keep=(area>1.e-10)&(np.linalg.norm(normals,axis=2).min(axis=1)>.97)
        records=np.concatenate((xyz,normals,uv),axis=2)[keep].reshape(-1,8)
        assert len(records) and np.isfinite(records).all()
        sections.append(dict(material=mat,vertices=len(records)))
        packed.extend(records.astype('<f4').tobytes())
        bpy.data.meshes.remove(me)
    manifest['meshes'][name]={'bytes':len(packed),'sections':sections}
    (BASE/(name+'.hfm')).write_bytes(zlib.compress(packed,5))
    print(name,len(packed)//96,'triangles',flush=True)


def validate(name,data,walls,tree):
    assert np.isfinite(data).all()
    assert np.allclose(np.linalg.norm(data[:,3:6],axis=1),1,atol=.01)
    if name=='Door':
        xyz=data[:,:3]
        assert np.allclose(xyz.min(axis=0)[[0,2]],[0,0],atol=.002)
        assert np.allclose(xyz.max(axis=0)[[0,2]],[1.6,2.55],atol=.002)
        return
    def cast(origin,delta):
        return tree.run(np.array([origin],'f'),np.array([delta],'f'),query='DISTANCE')[0]
    def clear(eye,target):
        delta=np.subtract(target,eye)
        distance=np.linalg.norm(delta)
        assert cast(eye,delta/distance)>distance-.01,(name,eye,target)
    if name=='Plaza':
        for z in (.11,1.64):
            for y in (-19.88,-15,-10,-6.11):
                clear((-80,y,z),(60,y,z))
            for x in (-74,-44,-20,0,24,54):
                clear((x,-19,z),(x,-5,z))
        return
    if name=='Arena':
        for x in (-2.66,0,2.66):
            clear((x,0,1.6),(x,31.62,1.6))
        for s in (-1,1):
            for x,y,h in ((4.2,6,1.25),(5.4,16,1.9),(4.2,25,1.25)):
                assert abs(cast((s*x,y,2.5),(0,0,-1))-(2.5-h))<.01
        return
    for z in (.13,1.64):
        clear((0,-6,z),(0,0,z))
    if name=='Urban':
        assert len(walls)>12
        for center in (-3,3):
            for x,y,w,d in walls:
                assert w>0 and d>0
                if 5.4<y<12.:
                    assert abs(x-center)-w*.5>.4,(x,y,w,d)
            for offset in (-.38,0,.38):
                clear((center+offset,4.25,1.64),(center+offset,10.11,1.64))
            for sign in (-1,1):
                clear((center,8.03,1.64),(center+1.1*sign,11.,1.44))
    elif name=='Range':
        for x in (-5.94,-2.25,0,2.25,5.94):
            for d in (9,15,21,27,40,70,100):
                clear((0,0,1.64),(x,d,1.42))
    else:
        for x in (-2.,0.,2.):
            for y,z in ((5,.69),(11,1.65)):
                assert abs(3.-cast((x,y,3.),(0,0,-1))-z)<.025
            clear((x,16,.995),(x,20,.995))
            assert abs(cast((x,18,.51),(0,0,1))-.57)<.012


def ambient(name,manifest):
    from embreex import rtcore_scene
    from embreex.mesh_construction import TriangleMesh
    desc=manifest['meshes'][name]
    raw=zlib.decompress((BASE/(name+'.hfm')).read_bytes())
    assert len(raw)==desc['bytes']
    data=np.frombuffer(raw,'<f4').reshape(-1,8)
    assert len(data)==sum(s['vertices'] for s in desc['sections'])
    tree=rtcore_scene.EmbreeScene()
    geometry=TriangleMesh(tree,np.ascontiguousarray(data[:,:3].reshape(-1,3,3)))
    validate(name,data,manifest['walls'],tree)
    weights=[]
    samples=28
    for start in range(0,len(data),90000):
        s=data[start:start+90000]
        p,n=s[:,:3],s[:,3:6]
        center=np.repeat(p.reshape(-1,3,3).mean(axis=1),3,axis=0)
        origins=np.ascontiguousarray(p+.08*(center-p)+n*.004)
        light=np.zeros(len(s),'f')
        for i in range(samples):
            z=(i+.5)*2/samples-1
            t=i*2.3999632
            r=np.sqrt(1-z*z)
            d=n+np.array([r*np.cos(t),r*np.sin(t),z],'f')
            d/=np.linalg.norm(d,axis=1)[:,None].clip(.0001)
            distance=tree.run(origins,d,query='DISTANCE')
            light+=np.clip(distance/(.28 if name=='Door' else 1.85),0,1)**.5
        weights.append(.303+.697*(light/samples)**1.44)
    rgb=np.repeat(np.concatenate(weights)[:,None],3,axis=1)
    offset=0
    for sec in desc['sections']:
        end=offset+sec['vertices']
        color=rgb[offset:end]
        x,y,z=data[offset:end,:3].T
        mat=sec['material']
        if mat in ('Cal','Azul','Ocre','Reparo','Pedra','PortaCedro','PortaAzul'):
            damp=np.clip((.76+.17*np.sin((x+y)*4.71)-z)*1.247,0,1)
            # Keep the paving readable while darkening the footings.
            if mat=='Pedra':
                damp*=.46
            color*=1.-damp[:,None]*np.array([.32,.26,.39])
        if mat.startswith('Bot_') or mat in ('Mata','Verde','Musgo','Oliva','Jade'):
            color[:]=.28+.72*color
            color*=1+.087*np.sin(x*4.3+z*1.4+y)[:,None]
        if mat in ('Luz','Giz','Alvo'):
            color[:]=1
        offset=end
    ao=np.uint8(np.clip(rgb,0,1)*255+.5)
    assert ao.min()<170 and ao.max()>225
    ao.tofile(BASE/(name+'_AO.hfm'))
    print(name,'OK,',samples*len(data),'occlusion rays',flush=True)


if __name__=='__main__':
    if 'bpy' in sys.modules:
        BASE.mkdir(exist_ok=True)
        result=json.loads(MANIFEST.read_text()) if MANIFEST.exists() else {'meshes':{},'walls':[]}
        for key in SELECTED:
            export(key,result)
        MANIFEST.write_text(json.dumps(result,indent=2)+'\n')
    else:
        result=json.loads(MANIFEST.read_text())
        for key in SELECTED:
            ambient(key,result)
