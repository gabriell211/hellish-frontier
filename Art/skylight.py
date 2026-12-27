"""Diffuse skylight visibility on a sparse grid along the open street."""
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from embreex import rtcore_scene
from embreex.mesh_construction import TriangleMesh

LOW = np.array([-7., -7., .036],np.float32)
STEP = .25
SIZE = (57, 177, 45)


def probe(mesh):
    # How much light reaches each point from a broad overcast sky? Smooth the
    # visibility field so plate glass, ivy and the spaces between roof tiles do
    # not produce noisy specks of light across the shaded façades.
    scene = rtcore_scene.EmbreeScene()
    surfaces = [mesh[k][:,:3] for k in ('Village','Pickup','Palms','Outpost')]
    geometry = TriangleMesh(scene,np.ascontiguousarray(np.concatenate(surfaces).reshape(-1,3,3)))
    origins = np.indices(SIZE,dtype='f').reshape(3,-1).T
    points = np.ascontiguousarray(LOW + STEP*origins)
    values = np.zeros(len(points),dtype='f')
    rays = 52
    direction = np.empty_like(points)
    for i in range(rays):
        z = np.sqrt((i+.5)/rays)
        r = np.sqrt(1-z*z)
        a = i*2.399963
        direction[:] = [r*np.cos(a), r*np.sin(a), z]
        dist = scene.run(points,direction,query='DISTANCE')
        # Bright nearby surfaces return a portion of the indirect illumination.
        values += np.minimum(dist/14.,1.)**.73
    return gaussian_filter(values.reshape(SIZE)/rays,sigma=(1.11,1.11,.89),mode='nearest')


def sample(field,points):
    pos = (points-LOW)/STEP
    return map_coordinates(field,pos.T,order=1,mode='nearest')


def modulate(field, key, data, colours):
    # Move out of the surface to avoid interpolating interior (dark) samples.
    limit = .29 if key=='Village' else .13
    sky = sample(field,data[:,:3]+data[:,3:6]*limit)
    weight = np.clip((.81-sky)*1.31,0,1)
    levels = np.array([.62,.583,.536],np.float32)
    if key=='Palms': levels*=.68
    colours *= 1.055-weight[:,None]*levels


def ground(field,ppm,size):
    y,x = np.indices(size[::-1],dtype='f').reshape(2,-1)
    points = np.stack((x/ppm-8,y/ppm-7,np.full_like(x,.12)),axis=-1)
    sky = sample(field,points).reshape(size[::-1])
    return np.clip(.44+.84*sky,.46,1.)
