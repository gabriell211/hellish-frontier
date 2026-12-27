"""First impact height of wind-driven rain on the fixed scenery, for WebGL."""
from pathlib import Path
import zlib
import numpy as np
from PIL import Image
from embreex import rtcore_scene
from embreex.mesh_construction import TriangleMesh


def exposure(field):
    scene = rtcore_scene.EmbreeScene()
    triangles = []
    for key in ('Village', 'Outpost', 'Pickup'):
        packed = (field/'Meshes'/(key+'.hfm')).read_bytes()
        points = np.frombuffer(zlib.decompress(packed),'<f4').reshape(-1,8)
        triangles.append(points[:,:3])
    geom = TriangleMesh(scene,np.ascontiguousarray(np.vstack(triangles).reshape(-1,3,3)))
    # The field covers the same domain as Contact.png. Each site denotes the
    # point on z=0 reached by a drop if the street had no obstructions.
    w,h = 512,1408
    iy,ix = np.indices((h,w),dtype='f').reshape(2,-1)
    source = np.stack(((ix+.5)/32-8,(iy+.5)/32-7,np.full_like(ix,22)),axis=-1)
    drift = np.array([.16,.05,-1],dtype='f')
    source[:,:2] -= 22*drift[:2]
    distances = scene.run(source,np.broadcast_to(drift,source.shape).copy(),query='DISTANCE')
    height = np.clip(22-distances,0.,16.)
    # Keep the lowest 25 cm at a high precision for ground splashes.
    pixels = np.uint8(255*np.sqrt(height/16)+.5).reshape(h,w)
    # Sample the encoded map exactly as the nearest-filtered WebGL shader does.
    # One level of the square-root encoding spans about 8.6 cm at roof height.
    for x, y, expected, tolerance in [
        (0, 0, 0., .001), (0, 6.6, 0., .001),  # Open paving
        (-3.2, 9.4, 1.10, .035),               # Pickup hood
        (-4.8, 6., 7.55, .09),                 # Tiled roof
        (.3, 11.47, .80, .035),                # Sandbags
        (2.04, 16.96, .72, .03),               # Crate
    ]:
        code = pixels[int((y+7)*32), int((x+8)*32)]
        measured = 16 * (int(code)/255)**2
        assert abs(measured-expected) <= tolerance, (x, y, measured, expected)
    Image.fromarray(pixels).save(field/'Textures'/'Abrigo.png')


if __name__=='__main__':
    exposure(Path(__file__).resolve().parents[1]/'Field')
