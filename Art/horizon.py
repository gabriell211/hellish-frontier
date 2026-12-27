"""Map the sunset to viewing angles. Mesh axes are right, forward, up."""
from pathlib import Path
import zlib
import numpy as np

# The picture covers the forward valley. Its sun belongs to one direction,
# irrespective of where the player stands on the street.
SUN_U, SUN_V = 588/1774, 319/887
AZIMUTH, ALTITUDE = np.deg2rad([-11.70, 22.55])
SPAN = 2.42
ASPECT = 1774/887

def mercator(angle):
    return np.arcsinh(np.tan(angle))

def horizon_uv(points):
    x,y,z = np.moveaxis(points.astype(np.float64),-1,0)
    radius = np.hypot(x,y)
    center = AZIMUTH+(.5-SUN_U)*SPAN
    angle = (np.arctan2(x,y)-center+np.pi)%(2*np.pi)-np.pi
    # Only the forward valley uses the sunset. Clamp the borders past
    # the blend to the other side of the range instead of mirroring the sun.
    u = np.clip(.5+angle/SPAN,0,1)
    # d(mercator)/d(latitude) = 1/cos(latitude). This cancels the
    # shortening of the horizontal circles, so local aspect is preserved.
    v = SUN_V+ASPECT/SPAN*(mercator(ALTITUDE)-np.arcsinh(z/np.maximum(radius,.001)))
    # The sky material blends to a planar cloud layer before the pole.
    return np.stack((u,np.clip(v,0,1)),axis=-1).astype('<f4')

if __name__ == '__main__':
    # Refresh only the horizon on an existing bake, leaving all other meshes intact.
    path = Path(__file__).resolve().parents[1]/'Field/Meshes/Hills.hfm'
    vertices = np.frombuffer(zlib.decompress(path.read_bytes()),dtype='<f4').reshape(-1,8).copy()
    vertices[:,6:] = horizon_uv(vertices[:,:3])
    path.write_bytes(zlib.compress(vertices.tobytes(),5))
