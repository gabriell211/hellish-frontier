"""Bake runoff paths from the actual training meshes. Run after shelter.py and roofs.py."""
import json
from pathlib import Path
import zlib

from embreex import rtcore_scene
from embreex.mesh_construction import TriangleMesh
import numpy as np
from PIL import Image

FIELD = Path(__file__).resolve().parents[1]/'Field'
TEX = FIELD/'Textures'
WIND = np.array([.16,.05,-1.])
AREAS = ('Village','Urban','Range','Course')


class Collider:
    def __init__(self, triangles):
        self.scene = rtcore_scene.EmbreeScene()
        self.mesh = TriangleMesh(self.scene,np.ascontiguousarray(np.concatenate(triangles)))

    def cast(self, p, direction):
        d = np.broadcast_to(direction,p.shape)
        return self.scene.run(np.ascontiguousarray(p,'f'),d.astype('f',copy=True),query='DISTANCE')


def canopy(leaves):
    """Add palm crowns and understory to the existing wind-projected static heightfield."""
    cover = np.asarray(Image.open(TEX/'Abrigo.png'))
    y,x = np.indices(cover.shape,dtype='f').reshape(2,-1)
    base = np.column_stack(((x+.5)/32-8,(y+.5)/32-7,x*0))
    height = 22-Collider(leaves).cast(base-WIND*22,WIND)
    values = np.uint8(255*np.sqrt(np.clip(height/16,0,1))+.5).reshape(cover.shape)
    combined = np.maximum(cover,values)
    assert np.count_nonzero(combined>cover)>10000
    Image.fromarray(combined).save(TEX/'Canopy.png')


def parking():
    """First rain contact under the pickup, without the deformable vehicle."""
    triangles = []
    for name in ('Village', 'Outpost', 'Palms'):
        raw = zlib.decompress((FIELD/'Meshes'/(name+'.hfm')).read_bytes())
        triangles.append(np.frombuffer(raw,'<f4').reshape(-1,3,8)[:,:,:3])
    # Texel origin (96,480) in the wind-projected village map.
    y,x = np.indices((184,116),dtype='f').reshape(2,-1)
    base = np.column_stack(((x+96.5)/32-8,(y+480.5)/32-7,x*0))
    height = 22-Collider(triangles).cast(base-WIND*22,WIND)
    values = np.uint8(255*np.sqrt(np.clip(height/16,0,1))+.5)
    Image.fromarray(values.reshape(184,116)).save(TEX/'Parking.png')


def in_bounds(p):
    projected = p[:,:2]+p[:,2:3]*WIND[:2]
    return ((abs(projected[:,0])<7.94)&(projected[:,1]>-6.98)&
            (projected[:,1]<36.9)&(p[:,2]>.125)&(p[:,2]<13.85))


def gutters(faces, scene, rng):
    # Each long sloping pan has a triangle with its two lowest vertices at
    # the eave. Scan this edge for the actual open valleys between barrel tiles.
    for tri in faces:
        n = np.cross(tri[1]-tri[0],tri[2]-tri[0])
        if n[2]<1.5: continue
        left,right,high = tri[np.argsort(tri[:,2])]
        if abs(left[2]-right[2])>.001 or high[2]-left[2]<.18: continue
        downhill = n[:2]/np.linalg.norm(n[:2])
        slope = np.r_[downhill,-np.linalg.norm(n[:2])/n[2]]
        length = np.linalg.norm(right-left)
        edge = np.linspace(left,right,int(length*125))
        sample = edge-.047*slope
        gap = scene.cast(sample+[0,0,.19],[0,0,-1])
        clear = (gap>.177)&(gap<.202)
        starts,stops = np.flatnonzero(np.diff(np.r_[False,clear,False])).reshape(-1,2).T
        for i,j in zip(starts,stops):
            if j-i<2: continue
            end = edge[(i+j-1)//2]+slope*.017+[0,0,.006]
            reach = min((high[2]-left[2])/(-slope[2])*.92,rng.uniform(.66,2.65))
            yield end-slope*(reach+.017),end


def tips(part, dedicated):
    # In the garden, UV.v increases along the blade toward its terminal point.
    # Pots and campus plants use box mapping, so find local downward extrema.
    xyz = part[:,:,:3]
    if dedicated:
        xyz = xyz[part[:,:,7].max(1)>.992]
    k = xyz[:,:,2].argmin(1)
    b = xyz[np.arange(len(k)),k]
    a = xyz.mean(1)
    lowest = (b[:,2]+.006<a[:,2])&in_bounds(b)
    return np.stack((a[lowest],b[lowest]),axis=1)


def landing(scene, start, end, leaf):
    # Water leaves sloping clay with tangential speed. The wind acts on
    # falling water in the same direction as the rain. Follow the parabola
    # in short chords so a balcony, cart, shrub or step can catch it first.
    delta = end-start
    velocity = delta/np.linalg.norm(delta,axis=1)[:,None]*(.04 if leaf else .53)
    def at(t):
        return end+t*velocity+4.905*t*t*WIND
    hit = np.full_like(end,np.nan)
    active = np.arange(len(end))
    previous = at(.012)
    for t in np.arange(.06,1.86,.06):
        current = at(t)
        step = (current-previous)[active]
        ray = previous[active]
        distance = scene.cast(ray,step)
        landed = distance<=1
        hit[active[landed]] = ray[landed]+step[landed]*distance[landed,None]
        previous = current
        active = active[~landed]
        if not len(active):break
    return hit


def bake(area, rng):
    village = area=='Village'
    folder = 'Meshes' if village else 'Campus'
    source = FIELD/('scene.json' if village else 'Campus/areas.json')
    meshes = json.loads(source.read_text())['meshes']
    solids,foliage,roof,drips = [],[],[],[]
    for name in (('Village','Outpost','Pickup','Palms') if village else (area,)):
        data = np.frombuffer(zlib.decompress((FIELD/folder/(name+'.hfm')).read_bytes()),'<f4')
        data = data.reshape(-1,3,8)
        offset = 0
        for part in meshes[name]['sections']:
            n = part['vertices']//3
            mat = part['material']
            section = data[offset:offset+n]
            offset += n
            triangles = section[:,:,:3]
            if mat=='Telha':roof.append(triangles)
            if mat.startswith('Bot_') or mat in ('Flor','Carmim','Petala'):
                foliage.append(triangles)
                if mat.startswith('Bot_'):drips.append(tips(section,name=='Palms'))
            else:solids.append(triangles)
    if village:canopy(foliage)
    static = Collider(solids)
    scene = Collider(solids+foliage)
    for leaf in (False,True):
        if leaf:
            pairs = np.concatenate(drips)
            # One release point per spatial cell. Prioritize tips near the
            # camera over a large number of indistinguishable high fronds.
            rng.shuffle(pairs)
            step = np.where(pairs[:,1,2]>3,.95,.405)
            _,selected = np.unique(np.floor(pairs[:,1]/step[:,None]),axis=0,return_index=True)
            pairs = pairs[selected]
        else:
            if not roof:continue
            pairs = np.array(list(gutters(np.concatenate(roof),static,rng)))
        a,b = pairs[:,0],pairs[:,1]
        source = a if leaf else b+.17*(a-b)
        exposed = static.cast(source-.018*WIND,-WIND)>16
        keep = exposed&in_bounds(b)
        a,b = a[keep],b[keep]
        if not len(b):continue
        c = landing(scene,a,b,leaf)
        keep = (b[:,2]-c[:,2]>(.07 if leaf else .19))&(c[:,2]>-.15)
        a,b,c = a[keep],b[keep],c[keep]
        print(area,'leaf' if leaf else 'clay',len(a),'paths,',
              int((c[:,2]>.12).sum()),'contacts above ground')
        if not leaf:assert len(a)>20
        # Three signed metric anchors at 1 mm precision, RGB high and low
        # bytes on successive pixels. Last pixel identifies area and emitter.
        metric = np.rint((np.stack([a,b,c],1)+[16,8,1])*1000)
        assert np.all((metric>=0)&(metric<65536))
        block = np.zeros((len(metric),7,3),'uint8')
        block[:,0:6:2] = metric//256
        block[:,1:6:2] = metric%256
        block[:,6,:2] = [AREAS.index(area),int(leaf)]
        block[:,6,2] = rng.integers(0,256,len(a))
        yield block


if __name__=='__main__':
    parking()
    rng = np.random.default_rng(314159)
    image = np.concatenate([rows for area in AREAS for rows in bake(area,rng)])
    assert len(image)<4096
    Image.fromarray(image).save(TEX/'Runoff.png')
