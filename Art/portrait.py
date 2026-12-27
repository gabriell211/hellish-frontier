"""Offline Cycles portrait of the actual baked scene. No runtime HUD or targets.

Run from the project root with Blender's bpy module. For example,
    python Art/portrait.py Serra-Cycles.png 1600 12
The positional arguments are output path, image width and sample count.
"""
import json
from math import pi, radians
from pathlib import Path
import sys
import zlib

import bpy
from mathutils import Vector, Matrix
import numpy as np

field = Path(__file__).resolve().parents[1] / "Field"
data = json.loads((field / "scene.json").read_text())
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
argv = sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else sys.argv[1:]
output = Path(argv[0] if argv else "Serra-Cycles.png").resolve()
width = int(argv[1]) if len(argv)>1 else 1600
samples = int(argv[2]) if len(argv)>2 else 12

def texture(file, nodes, normal=False):
    node = nodes.new('ShaderNodeTexImage')
    image = bpy.data.images.load(str(field / "Textures" / (file + ".png")), check_existing=True)
    if normal:
        image.colorspace_settings.name = "Non-Color"
    image.alpha_mode = 'CHANNEL_PACKED'
    node.image = image
    return node


def surface(name, spec):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    connect = mat.node_tree.links.new
    p = nodes.get('Principled BSDF')
    if name == "Vista":
        sky = texture('Mantiqueira', nodes)
        sky.extension = 'EXTEND'
        glow = nodes.new('ShaderNodeEmission')
        glow.inputs[1].default_value = 3.5
        connect(sky.outputs[0], glow.inputs[0])
        connect(glow.outputs[0], nodes.get('Material Output').inputs[0])
        return mat

    tint = (*spec['tint'],1)
    p.inputs['Base Color'].default_value = tint
    p.inputs['Metallic'].default_value = spec['metal']
    p.inputs['Roughness'].default_value = spec['rough']
    if spec['glow']:
        p.inputs['Emission Color'].default_value = tint
        p.inputs['Emission Strength'].default_value = spec['glow']
    else:
        # Colour the atmospheric perspective with the warm sunlit haze.
        depth = nodes.new('ShaderNodeCameraData')
        haze = nodes.new('ShaderNodeMath')
        haze.operation = 'MULTIPLY'
        haze.inputs[1].default_value = .0018
        connect(depth.outputs['View Distance'],haze.inputs[0])
        p.inputs['Emission Color'].default_value = (1,.73,.48,1)
        connect(haze.outputs[0],p.inputs['Emission Strength'])
    tile = spec['surface']
    if tile:
        albedo = texture(tile+'_D', nodes)
        mix = nodes.new('ShaderNodeMixRGB')
        mix.blend_type = 'MULTIPLY'
        mix.inputs[0].default_value = 1
        mix.inputs[2].default_value = tint
        connect(albedo.outputs[0],mix.inputs[1])
        connect(mix.outputs[0],p.inputs['Base Color'])
        connect(albedo.outputs[1],p.inputs['Roughness'])
        normal = texture(tile+'_N', nodes, True)
        # Convert DirectX tangent-space normals to Blender's +Y convention.
        conv = nodes.new('ShaderNodeVectorMath')
        conv.operation = 'MULTIPLY_ADD'
        conv.inputs[1].default_value = (1,-1,1)
        conv.inputs[2].default_value = (0,1,0)
        connect(normal.outputs[0],conv.inputs[0])
        bump = nodes.new('ShaderNodeNormalMap')
        bump.inputs['Strength'].default_value = .92 if name=='Rua' else .55
        connect(conv.outputs[0],bump.inputs[1])
        connect(bump.outputs[0],p.inputs['Normal'])
    if name in ('Car_Amber','Car_Optic','Car_Flare','Vidro'):
        p.inputs['Coat Weight'].default_value = .52
        p.inputs['Coat Roughness'].default_value = .075
    if name=='Rua':
        p.inputs['Coat Weight'].default_value = .23
        p.inputs['Coat Roughness'].default_value = .14
        connect(bump.outputs[0],p.inputs['Coat Normal'])
    return mat


def mesh(name, spec):
    raw = zlib.decompress((field/'Meshes'/f'{name}.hfm').read_bytes())
    assert len(raw)==spec['bytes']
    rows = np.frombuffer(raw,dtype='<f4').reshape((-1,8))
    count = len(rows)
    model = bpy.data.meshes.new(name)
    model.vertices.add(count)
    model.vertices.foreach_set("co",rows[:,:3].copy().ravel())
    model.loops.add(count)
    model.loops.foreach_set("vertex_index",np.arange(count,dtype=np.int32))
    model.polygons.add(count//3)
    model.polygons.foreach_set("loop_start",np.arange(0,count,3,dtype=np.int32))
    sections = spec['sections']
    for slot in sections:
        model.materials.append(materials[slot['material']])
    slots = np.repeat(np.arange(len(sections),dtype=np.int32),[v['vertices']//3 for v in sections])
    model.polygons.foreach_set("material_index",slots)
    model.update(calc_edges=True)
    uv = rows[:,6:].copy()
    uv[:,1] = 1 - uv[:,1]
    model.uv_layers.new(name='UVMap').data.foreach_set("uv",uv.ravel())
    if name in ('Carbine','Pickup','Outpost'):
        model.polygons.foreach_set("use_smooth",np.ones(count//3,dtype=bool))
        model.normals_split_custom_set_from_vertices(rows[:,3:6].copy())
    obj = bpy.data.objects.new(name,model)
    scene.collection.objects.link(obj)
    if name=='Hills':
        obj.visible_shadow = obj.visible_diffuse = False
    return obj


materials = {k:surface(k,v) for k,v in data['materials'].items()}
objects = {k:mesh(k,v) for k,v in data['meshes'].items() if k not in ('Plate','Stands')}
eye = Vector((0,0,1.64))
view = Matrix.Rotation(radians(4.2),4,'Z') @ Matrix.Rotation(radians(5.2),4,'X')
objects['Carbine'].matrix_world = (Matrix.Translation(eye) @ view @
    Matrix.Translation((.141,.049,-.064)) @ Matrix.Rotation(radians(6),4,'Z'))
cam = bpy.data.cameras.new("Scout")
cam.lens = 19.9
cam.clip_start = .008
cam.clip_end = 600
camera = bpy.data.objects.new("Scout",cam)
scene.collection.objects.link(camera)
camera.matrix_world = Matrix.Translation(eye) @ view @ Matrix.Rotation(pi*.5,4,'X')
scene.camera = camera

world = bpy.data.worlds.new('Dawn')
scene.world = world
world.use_nodes=True
world.node_tree.nodes.get('Background').inputs[0].default_value=(.78,1.02,1.52,1)
world.node_tree.nodes.get('Background').inputs[1].default_value=1.02
# Indirect fill along the street and cool, broad reflections on the metalwork.
for pos,energy,size,color in [
    ((-2.4,3.6,5),395,4,(1,.83,.66)),
    ((1.1,-2,3.4),215,5,(.68,.81,1)),
    ((.1,10,10),725,12,(.74,.87,1)),
]:
    light = bpy.data.lights.new("Sky bounce",type="AREA")
    light.shape = 'DISK'
    light.energy = energy
    light.color = color
    light.size = size
    ob = bpy.data.objects.new("Sky bounce",light)
    scene.collection.objects.link(ob)
    ob.location = pos
    ob.rotation_euler = (Vector(pos)-Vector((0,max(0,pos[1]-4),1.3))).to_track_quat('Z','Y').to_euler()

sun = bpy.data.lights.new("Sol", type='SUN')
sun.energy = 21
sun.angle = radians(1.1)
sun.color = (1,.675,.344)
lamp = bpy.data.objects.new('Sol',sun)
scene.collection.objects.link(lamp)
lamp.rotation_euler = Vector((-.298,1,.402)).to_track_quat('Z','Y').to_euler()


scene.render.engine='CYCLES'
scene.render.threads_mode='FIXED'
scene.render.threads=3
scene.cycles.device='CPU'
scene.cycles.samples=samples
scene.cycles.max_bounces=4
scene.cycles.diffuse_bounces=2
scene.cycles.glossy_bounces=2
scene.cycles.volume_bounces=1
scene.cycles.use_denoising=True
scene.cycles.use_adaptive_sampling=False
scene.render.resolution_x=width
scene.render.resolution_y=round(width*9/16)
scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.render.filepath=str(output)
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
bpy.ops.render.render(write_still=True)
