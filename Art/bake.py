"""Run in Blender 4.3 via 'blender -b -t 4 -P Art/bake.py'."""
import bpy
import sys, json, zlib
import numpy as np
from pathlib import Path

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from serra import *
import village, carbine, pickup
base = here.parent / 'Field'
bpy.ops.wm.read_factory_settings(use_empty=True)
for key, spec in PALETTE.items():
    m=bpy.data.materials.new(key)
    m.diffuse_color=(*spec[0],1)
    if len(spec)>3:m.metallic,m.roughness=spec[3:5]

info={'version':1, 'materials':{},'meshes':{},'plates':PLATES,'boxes':CRATES,'bags':BAGS}

def material(m):
    name=m.name
    if name in info['materials']:return info['materials'][name]
    tile,size='Liga',.45
    if name in PALETTE: tile,size=PALETTE[name][1:3]
    elif name in ['Car_Glove','Car_Sleeve','Car_Webbing']:tile,size='Lona',(.176 if name=='Car_Sleeve' else .133)
    elif name in ['Car_Steel','Car_Edge','Car_Barrel','Car_Polymer','Car_Carbon']:tile,size='Grafite',.172
    elif name in ['FolhaVaso','Car_Optic','Car_Flare','Car_Amber','Parabrisa']:tile=''
    # The diffuse multiplier preserves the artist's colour under the wear map.
    spec={'tint':[round(float(v),4) for v in m.diffuse_color[:3]], 'surface':tile, 'scale':size,
          'metal':round(m.metallic,3), 'rough':round(m.roughness,3),
          'glow':PALETTE[name][5] if len(PALETTE.get(name,[]))>5 else 0,
          'two':name in TWO_SIDED}
    info['materials'][name]=spec
    return spec


def timber_uv(uv, indices, points, face_axis):
    """Orient grain along the long axis of each connected rail, plank or stile."""
    n = int(indices.max())+1
    labels = np.arange(n)
    while True:
        before = labels.copy()
        np.minimum.at(labels,indices,labels[indices].min(axis=1)[:,None])
        labels = labels[labels]
        if np.array_equal(labels,before):
            break
    _, component = np.unique(labels[indices[:,0]],return_inverse=True)
    origin = np.full((component.max()+1,3),np.inf)
    extent = -origin.copy()
    np.minimum.at(origin,component,points.min(axis=1))
    np.maximum.at(extent,component,points.max(axis=1))
    span = extent-origin
    # Box UVs on end grain stay in their original projection.
    axis = span.argmax(axis=1)[component]
    horizontal = (axis!=2)&(face_axis!=axis)&(face_axis!=2)
    uv[horizontal] = uv[horizontal,:,::-1]
    # Each piece is sawn from a different length of the stock.
    shift = np.random.default_rng(4318).random((len(span),1,2))
    uv += shift[component]


def bake(name,fn):
    fn()
    bpy.context.view_layer.update()
    batches={}
    for obj in list(bpy.context.scene.objects):
        assert obj.type=='MESH'
        me=obj.data
        me.transform(obj.matrix_world)
        if name=='Palms' and (me.materials[0].name in BLADE_UV or me.materials[0].name=='Coqueiro'):
            me.polygons.foreach_set('use_smooth',np.ones(len(me.polygons),dtype=np.bool_))
            me.update()
        me.calc_loop_triangles()
        n=len(me.loop_triangles)
        def read(collection,attr,kind,k):
            out=np.empty(len(collection)*k,dtype=kind)
            collection.foreach_get(attr,out)
            return out.reshape((-1,k))
        idx=read(me.loop_triangles,'vertices',np.int32,3)
        loops=read(me.loop_triangles,'loops',np.int32,3)
        slots=read(me.loop_triangles,'material_index',np.int32,1).ravel()
        points=read(me.vertices,'co',np.float32,3)[idx]
        normals=read(me.corner_normals,'vector',np.float32,3)[loops]
        face=read(me.loop_triangles,'normal',np.float32,3)
        # Drop degenerate triangles before calculating tangent-space UVs.
        area=read(me.loop_triangles,'area',np.float32,1).ravel()
        a=np.argmax(abs(face),axis=1)
        uv=points[:,:,[0,2]].copy()
        uv[a==0]=points[a==0][:,:,[1,2]]
        uv[a==2]=points[a==2][:,:,[0,1]]
        uv[:,:,1]*=-1
        if name=='Palms' and me.materials[0].name in BLADE_UV:
            leaf=np.array(BLADE_UV[me.materials[0].name],dtype='<f4')
            assert len(leaf)==len(me.vertices)
            uv[:]=leaf[idx]
        if me.materials[0].name in ('PortaAzul','PortaCedro'):
            timber_uv(uv,idx,points,a)
        if name=='Hills':
            t=np.arctan2(points[:,:,0],points[:,:,1])
            t=np.where(t>np.pi-.005,-np.pi,t)
            t=np.where((t<0)&(np.max(t,axis=1)[:,None]>3),t+np.pi*2,t)
            # Main vista facing forward, mirrored back into the valley behind the houses.
            uv[:,:,0]=np.where(abs(t)<.91,.5+t/1.82,
                               np.where(t>0,1-(t-.91)*.5/(np.pi-.91),(-t-.91)*.5/(np.pi-.91)))
            cap=(np.hypot(points[:,:,0],points[:,:,1])<.001)
            uv[:,:,0]=np.where(cap,.5*(uv[:,0,0]+uv[:,1,0])[:,None],uv[:,:,0])
            uv[:,:,0]=np.maximum(0.,uv[:,:,0]-.059)
            # Compress the upper sky into a spherical cap instead of an open cylinder.
            horizontal=np.hypot(points[:,:,0],points[:,:,1])
            spread=1+.94*np.maximum(0,1-points[:,:,2]/180)
            uv[:,:,1]=.728-.728*np.arctan2(points[:,:,2],horizontal/spread)/(np.pi*.5)
        for i,m in enumerate(me.materials):
            spec=material(m)
            mask=(slots==i)&(area>1.e-10)
            if mask.any():
                data=np.concatenate([points[mask],normals[mask],uv[mask]/spec['scale']],axis=-1)
                assert np.isfinite(data).all()
                batches.setdefault(m.name,[]).append(data)
        bpy.data.objects.remove(obj,do_unlink=True)

    raw=bytearray()
    sections=[]
    for key,parts in sorted(batches.items()):
        data=np.concatenate(parts,axis=0).reshape((-1,8))
        sections.append({'material':key,'vertices':len(data)})
        raw.extend(data.astype('<f4').tobytes())
    info['meshes'][name]={'bytes':len(raw),'sections':sections}
    (base/'Meshes'/f'{name}.hfm').write_bytes(zlib.compress(raw,5))
    print(name,'triangles:',len(raw)//96,flush=True)

bake('Village',village.build)
bake('Outpost',training)
bake('Pickup',pickup.build)
bake('Stands',stands)
bake('Palms',garden)
bake('Hills',ridges)
bake('Plate',plate)
bake('Carbine',carbine.build)
(base/'scene.json').write_text(json.dumps(info,indent=2)+'\n')
# Store the six target transforms for native, packaged builds as well.
(here.parent/'Source/HellishFrontier/HFLayout.inl').write_text(
    '// Generated by Art/bake.py, Unreal centimetres.\n' +
    ''.join(f'FVector({y*100:.2f}, {x*100:.2f}, {z*100:.2f}),\n' for x,y,z in PLATES))
