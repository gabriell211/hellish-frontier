"""Bake the browser ground's soft contact shadows after Art/bake.py.

The map is linear ambient visibility on z=0. Columns run west to east
(-8..8 m), rows from the gate towards the chapel (-7..37 m).
Called by occlusion.py. Run with Python 3, NumPy, Pillow, SciPy and embreex.
"""
from pathlib import Path
import json
import zlib

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter

FIELD = Path(__file__).resolve().parent.parent / 'Field'
PPM = 64
SIZE = (16 * PPM, 44 * PPM)
ORIGIN = np.array([-8., -7.], dtype=np.float32)
SAMPLES = 128
RADIUS = 2.05  # visibility fades to unoccluded beyond this distance (metres)


def occluders():
    """Collect scenery with a chance of contacting the road, excluding the road itself."""
    description = json.loads((FIELD / 'scene.json').read_text())
    triangles = []
    for name in ('Village', 'Outpost', 'Pickup', 'Palms'):
        raw = zlib.decompress((FIELD / 'Meshes' / (name + '.hfm')).read_bytes())
        spec = description['meshes'][name]
        assert len(raw) == spec['bytes']
        xyz = np.frombuffer(raw, '<f4').reshape(-1, 8)[:, :3]
        offset = 0
        for section in spec['sections']:
            end = offset + section['vertices']
            if section['material'] != 'Rua':
                triangles.append(xyz[offset:end].reshape(-1, 3, 3))
            offset = end
        assert offset == len(xyz)
    xyz = np.concatenate(triangles)
    z = xyz[:, :, 2]
    return xyz[(z.max(axis=1) > 0) & (z.min(axis=1) < RADIUS)]


def clipped(tris, height, below=True):
    """Intersect with a horizontal half-space; split any resulting quads."""
    inside = tris[:, :, 2] <= height if below else tris[:, :, 2] >= height
    count = inside.sum(axis=1)
    pieces = [tris[count == 3]]
    for n in (1, 2):
        mask = count == n
        sub = tris[mask]
        if len(sub) == 0:
            continue
        # A is the one vertex on the opposite side from B and C.
        j = np.argmax(inside[mask] == (n == 1), axis=1)
        k = np.arange(len(sub))
        a, b, c = (sub[k, (j+i) % 3] for i in range(3))

        def edge(v):
            return a + (v-a) * ((height-a[:, 2:3]) / (v[:, 2:3]-a[:, 2:3]))

        ab, ac = edge(b), edge(c)
        if n == 1:
            pieces.append(np.stack((a, ab, ac), axis=1))
        else:
            pieces.append(np.stack((b, c, ac), axis=1))
            pieces.append(np.stack((b, ac, ab), axis=1))
    return np.concatenate(pieces)


def bake(sky):
    import skylight
    tris = clipped(occluders(), 0., below=False)
    blocked = np.zeros(SIZE[::-1], np.uint16)
    # Cosine-weighted hemisphere. Each sample is a parallel projection of
    # the geometry onto the ground. One binary mask per sample gives the
    # union of shadows instead of counting overlapping surfaces twice.
    rng = np.random.default_rng(169)
    distance = (rng.permutation(SAMPLES) + .5) * (RADIUS / SAMPLES)
    jitter = rng.random((SAMPLES, 2), dtype=np.float32) - .5
    for i in range(SAMPLES):
        u = (i + .5) / SAMPLES
        phi = i * 2.399963229728653
        direction = np.array([np.cos(phi), np.sin(phi)], np.float32) * np.float32(np.sqrt(u / (1-u)))
        # Stratified end distances yield a linear falloff with ray length.
        vertices = clipped(tris, float(distance[i] * np.sqrt(1-u)))
        projected = vertices[:, :, :2] - vertices[:, :, 2:3] * direction
        pixels = np.floor((projected - ORIGIN) * PPM + jitter[i]).astype(np.int32)
        mask = Image.new('L', SIZE)
        polygon = ImageDraw.Draw(mask).polygon
        for tri in pixels.reshape(-1, 6).tolist():
            polygon(tri, fill=1)
        blocked += np.asarray(mask)
    occlusion = gaussian_filter(blocked.astype(np.float32) / SAMPLES, sigma=1.15)
    pixels = np.rint(255 * (1 - .94 * occlusion)).astype(np.uint8)
    pixels = np.uint8(skylight.ground(sky,PPM,SIZE)*pixels+.5)
    result = FIELD / 'Textures' / 'Contact.png'
    Image.fromarray(pixels).save(result, optimize=True)
    print(f'{result.name} {SIZE[0]}x{SIZE[1]} • {len(tris)} input triangles, {SAMPLES} samples')


if __name__ == '__main__':
    import skylight
    from occlusion import mesh
    bake(skylight.probe(mesh))
