"""Build the independent armory asset pack from the repository root.

blender -b --python-exit-code 1 -P Art/armory.py
python Art/armory.py --shade

Pass -- --reload-parts to Blender and --reload-parts to the shading step
to rebuild only first-person articulated pieces in an existing asset pack.
Use --gear the same way to rebuild only the equipment meshes.

Materials, coordinate system and eight-float corner layout match Art/bake.py.
Ambient occlusion is packed as uncompressed RGB8, like Art/occlusion.py.
"""
import json
import sys
import zlib
from pathlib import Path

import numpy as np

sys.dont_write_bytecode = True
here = Path(__file__).resolve().parent
sys.path.insert(0, str(here))
field = here.parent / 'Field'
out = field / 'Armory'
palette = json.loads((field / 'scene.json').read_text())['materials']
gear_only = '--gear' in sys.argv
kit_names = {'Vest', 'Medkit', 'Knife', 'KnifeHand', 'Grenade', 'GrenadeHand', 'ThrowHand'}
reload_only = '--reload-parts' in sys.argv
single = 'Workshop' if '--workshop' in sys.argv else 'Bot' if '--bot' in sys.argv else None


def moving_piece(name):
    return name.startswith(('Body', 'Mag')) or name in ('Support', 'Grip', 'Silencer')


def export_mesh(name, create):
    import bpy
    create()
    bpy.context.view_layer.update()
    groups = {}
    for obj in list(bpy.context.scene.objects):
        me = obj.data
        assert obj.type == 'MESH' and not me.validate()
        me.transform(obj.matrix_world)
        me.calc_loop_triangles()

        def fetch(items, prop, k, dtype=np.float32):
            arr = np.empty(len(items)*k, dtype=dtype)
            items.foreach_get(prop, arr)
            return arr.reshape(-1, k)

        idx = fetch(me.loop_triangles, 'vertices', 3, np.int32)
        loops = fetch(me.loop_triangles, 'loops', 3, np.int32)
        faces = fetch(me.loop_triangles, 'normal', 3)
        area = fetch(me.loop_triangles, 'area', 1).ravel()
        slots = fetch(me.loop_triangles, 'material_index', 1, np.int32).ravel()
        xyz = fetch(me.vertices, 'co', 3)[idx]
        normals = fetch(me.corner_normals, 'vector', 3)[loops]
        dominant = abs(faces).argmax(axis=1)
        uv = xyz[:, :, [0, 2]].copy()
        uv[dominant == 0] = xyz[dominant == 0][:, :, [1, 2]]
        uv[dominant == 2] = xyz[dominant == 2][:, :, [0, 1]]
        uv[:, :, 1] *= -1
        for i, mat in enumerate(me.materials):
            mask = (area > 1.e-10) & (slots == i)
            if not mask.any():
                continue
            scale = palette[mat.name]['scale']
            data = np.concatenate((xyz[mask], normals[mask], uv[mask]/scale), axis=2)
            groups.setdefault(mat.name, []).append(data.reshape(-1,8))
        bpy.data.objects.remove(obj,do_unlink=True)

    sections, raw = [], bytearray()
    for mat, parts in sorted(groups.items()):
        packed = np.concatenate(parts, axis=0).astype('<f4')
        assert np.isfinite(packed).all()
        assert np.allclose(np.linalg.norm(packed[:, 3:6],axis=1),1,atol=.003)
        sections.append({'material':mat, 'vertices':len(packed)})
        raw.extend(packed.tobytes())
    (out / (name+'.hfm')).write_bytes(zlib.compress(raw, 6))
    print(name, len(raw)//96, 'triangles', flush=True)
    return dict(bytes=len(raw),sections=sections)


def build():
    import bpy
    import novo_armas, novo_drone, novo_oficina, novo_reload, fieldkit
    out.mkdir(exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for key, values in palette.items():
        mat = bpy.data.materials.new(key)
        mat.diffuse_color = (*values['tint'],1)
        mat.metallic, mat.roughness = values['metal'], values['rough']
    models = {'SMG':novo_armas.smg, 'Marksman':novo_armas.marksman,
              'Silencer':novo_armas.silencer, 'Bot':novo_drone.build,
              'Workshop':novo_oficina.build}
    models.update(novo_reload.models())
    models.update(fieldkit.models())
    manifest = json.loads((out/'arms.json').read_text())['meshes'] if reload_only or single or gear_only else {}
    for name,create in models.items():
        if gear_only and name not in kit_names:continue
        if single and name!=single:continue
        if not reload_only or moving_piece(name):
            manifest[name] = export_mesh(name,create)
    (out/'arms.json').write_text(json.dumps({'meshes':manifest},indent=2)+'\n')


def shade():
    from embreex import rtcore_scene
    from embreex.mesh_construction import TriangleMesh
    from occlusion import visibility
    from patina import edge_wear
    for name,spec in json.loads((out/'arms.json').read_text())['meshes'].items():
        if gear_only and name not in kit_names:continue
        if single and name!=single:continue
        if reload_only and not moving_piece(name):
            continue
        raw = zlib.decompress((out/(name+'.hfm')).read_bytes())
        assert len(raw)==spec['bytes']
        mesh = np.frombuffer(raw, '<f4').reshape(-1,8)
        soup = np.ascontiguousarray(mesh[:,:3]).reshape(-1,3,3)
        scene = rtcore_scene.EmbreeScene()
        topology = TriangleMesh(scene,soup)
        # Test rays through the open optics and the full three-lane fire line.
        if name in ('SMG','Marksman','Body07','Body09','Body12'):
            # Ring samples at the optical window, plus the exact sight axis.
            radius = .064 if name in ('Marksman','Body12') else .065
            starts = np.zeros((17,3),np.float32)
            rays = np.array([(0,1,0)]+[(radius*np.cos(a),1,radius*np.sin(a))
                                      for a in np.arange(16)*np.pi/8],np.float32)
            assert np.all(scene.run(starts,rays,query='DISTANCE')>1), name
        if name.startswith('Mag'):
            assert np.max(abs(mesh[:,0]))<.028 and mesh[:,2].max() < -.130
        if name=='Workshop':
            assert np.all(np.max(abs(mesh[:,:3]),axis=0)<[8.2,8.3,4.5])
            pairs = [((x,y,1.64),(t,5.4,1.6)) for x in (-1.,0,1.)
                     for y in (-1.,0,1.) for t in (2.25,3.4,4.55)]
            pairs.extend(((x,-6,z),(x,8,z)) for x in (-1.,0.,1.) for z in (.21,1.72))
            start,end = np.array(pairs,np.float32).transpose(1,0,2).copy()
            direction = end-start
            length = np.linalg.norm(direction,axis=1)
            hits = scene.run(start,direction/length[:,None],query='DISTANCE')
            assert np.all(hits>length-.001), [pairs[i] for i in np.where(hits<=length-.001)[0]]
        if name=='Bot':
            assert abs(np.ptp(mesh[:,0])-.94)<.002
            assert abs(mesh[:,2].min())<.001 and abs(mesh[:,2].max()-1.85)<.001
        reach,bias = ((1.1,.0015) if name=='Workshop' else
                      (.37,.00055) if name=='Bot' else (.16,.00015))
        shade = np.concatenate([visibility(scene,mesh[i:i+75000],28,reach,bias)
                                for i in range(0,len(mesh),75000)])
        wear = edge_wear(mesh) if name!='Workshop' else None
        value = .32+.68*shade**1.32
        i = 0
        for section in spec['sections']:
            key = section['material']
            j = i+section['vertices']
            if key in ('Luz','Alvo'):
                value[i:j] = 1
            elif wear is not None and palette[key]['surface']=='Grafite':
                value[i:j] *= .85+.5*wear[i:j]
            i = j
        assert i==len(mesh) and np.isfinite(value).all()
        colour = np.repeat(np.rint(np.clip(value,0,1)*255).astype(np.uint8),3)
        colour.tofile(out/(name+'_AO.hfm'))
        print(name,len(mesh),'corners shaded and validated',flush=True)
        del topology,scene


if __name__=='__main__':
    if '--shade' in sys.argv:
        shade()
    else:
        build()
