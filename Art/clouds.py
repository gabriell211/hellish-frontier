"""Procedural cloud radiance for the overcast profile."""
from pathlib import Path
from PIL import Image
from scipy.ndimage import map_coordinates
import numpy as np

w=2048
rng=np.random.default_rng(202)
y,x=np.indices((w//2,w),dtype='f')/np.float32(w)
x=x-.5
y=(.5-y)*2
a=(.65+.76*y)**1.4
def sky(n):
    cloud=rng.standard_normal((n,n),dtype='f')
    return map_coordinates(cloud,[(3.4+1.52*y)*n,(3.2+1.72*x)*n],mode='grid-wrap',order=3)
field=sum(amp*sky(2**i) for i,amp in enumerate([.94,.65,.54,.32,.19,.11,.064,.031],start=2))
thick=np.clip(.39+.23*field,.0,1)
diff=np.clip(.5-.75*x,.2,.95)
intensity=.991+.044*diff-thick*.256-.028*y+.053*sky(12)
rgb=np.dstack([intensity-.081*thick,intensity-.039*thick,intensity+.023])
Image.fromarray(np.uint8(np.clip(rgb,0,1)*255)).save(Path(__file__).resolve().parents[1]/'Field/Textures/Nuvem.png')
