"""Graphite receiver finish and olive ripstop, tiled on the first-person mesh.

Run python Art/patina.py to regenerate the four D/N files. The material
multipliers are intentionally neutral, preserving the individual part colours.
"""
import numpy as np


def edge_wear(data):
    """Strength of wear at each corner of an unindexed Nx8 triangle mesh.

    Match geometrically shared edges, even across UV and normal splits. Test
    the other face's third point against this face to exclude concave joins.
    The falloff suppresses smearing highlights across big uncut flat panels.
    Only NumPy is required for use by the occlusion baker.
    """
    n = len(data)
    if not n:
        return np.zeros(0, np.float32)
    p = np.ascontiguousarray(data[:, :3], dtype=np.float32)
    tri = p.reshape(-1, 3, 3)
    normal = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    area = np.linalg.norm(normal, axis=1)
    normal /= np.maximum(area[:, None], 1.e-16)
    _, idx = np.unique(np.rint(p*1.e6).astype(np.int32), axis=0, return_inverse=True)
    idx = idx.ravel().astype(np.int64)
    after = np.arange(n, dtype=np.int32).reshape(-1, 3)[:, [1, 2, 0]].ravel()
    key = np.minimum(idx, idx[after])*n + np.maximum(idx, idx[after])
    order = np.argsort(key)
    paired = np.flatnonzero(key[order[1:]] == key[order[:-1]])
    a, b = order[paired], order[paired+1]
    ia, ib = a//3, b//3
    dot = np.einsum('ij,ij->i', normal[ia], normal[ib])
    side = np.einsum('ij,ij->i', normal[ia], p[after[after[b]]] - p[a])
    turn = np.clip((.988-dot)*2.7, 0., 1.) * (side < -1.e-7)
    length = np.linalg.norm(p[a] - p[after[a]], axis=1)
    wear = np.zeros(n, np.float32)
    for corners, faces in ((a,ia),(b,ib)):
        width = area[faces]/np.maximum(length,1.e-9)
        strength = turn/(1 + (width/.006)**1.2)
        np.maximum.at(wear, corners, strength)
        np.maximum.at(wear, after[corners], strength)
    # Patchy rubbing rather than a uniformly polished wireframe.
    x, y, z = p.T*1000
    pattern = .72+.24*np.sin(.19*x+.39*y-.63*z)+.18*np.sin(1.77*x-1.14*y+.37*z)
    return np.clip(wear*pattern, 0, 1).astype(np.float32)


def scratches(rng, size):
    """Sparse, tapered abrasions and grouped rub marks spanning tile edges."""
    mask = np.zeros((size, size), dtype=np.float32)
    for _ in range(230):
        x, y = rng.uniform(0, size, 2)
        theta = rng.normal(.11, .36) if rng.random()<.68 else rng.uniform(0,np.pi)
        for _ in range(rng.choice([1,1,1,1,2,3,5])):
            length = rng.uniform(6, 104)*rng.uniform(.24,1)
            a = theta+rng.normal(0,.046)
            ca, sa = np.cos(a), np.sin(a)
            u, v = x+rng.normal(0,5), y+rng.normal(0,5)
            radius = int(length*.5+5)
            j, i = np.mgrid[-radius:radius+1,-radius:radius+1]
            dx, dy = i-(u%1), j-(v%1)
            t = (dx*ca+dy*sa)/(length*.5)
            gap = abs(dy*ca-dx*sa + rng.normal(0,.46)*t*t)
            w = rng.uniform(.48,1.97)
            line = np.clip((1-t*t)*w+.36-gap,0,1)*np.clip(1-t*t,0,1)
            grid = ((j+int(v))%size, (i+int(u))%size)
            mask[grid] = np.maximum(mask[grid],line*rng.uniform(.29,1.0))
    return mask


def graphite(s):
    size = 1024
    s.rng = np.random.default_rng(132071)
    s.grid(size)
    noise, sat, grain = s.noise, s.sat, s.grain
    # Sprayed graphite over brushed metal, recessed grit and burnished spots.
    bed = .43*noise(7)+.225*noise(17)+.12*noise(43)
    brushing = noise(5,411)*.59+noise(11,173)*.29
    grainy = .58*noise(288)+.64*grain
    pits = sat(2.6*(grainy+.32*noise(96)-1.67))
    scuffs = scratches(s.rng,size)
    rubbed = sat(.78*noise(11)+.41*noise(33)+.2*noise(137)+.27*grainy-.71)
    blemish = noise(76)+.54*noise(158)+.31*grainy+bed
    chip = sat((blemish-2)*3.7)
    rim = sat((blemish-1.36)*2.4)*(1-chip)
    oil = sat(.56*noise(5,9)+.23*noise(27)+.13*noise(88)+.11*grainy-.22)
    sand = sat(3.23*(.67*noise(408)+.53*grain+bed-1.97))
    tone = (.794+.074*bed+.026*brushing+.034*grainy-.115*pits+.092*rubbed+
            .33*scuffs+.25*chip-.121*rim-.129*oil+.13*sand)
    rough = (.423+.083*bed+.038*brushing+.038*grainy-.19*oil+
             .089*pits-.212*scuffs-.114*rubbed-.17*chip+.135*rim+.17*sand)
    # Relative height in millimetres before the normal-map conversion.
    depth = (.0052*grainy+.0037*brushing-.024*pits-.033*scuffs-
             .039*chip+.0092*rim+.019*sand)
    s.save('Grafite',tone,depth,np.clip(rough,.118,.9),size/(2*172),
           (1+.08*rim+.11*sand,1-.022*rim,1-.103*rim-.17*sand))


def canvas(s):
    size = 1024
    s.rng = np.random.default_rng(822400)
    s.grid(size)
    noise, sat, grain = s.noise, s.sat, s.grain
    x, y = s.x, s.y
    # Unevenly tensioned yarn with a heavier warp and alternating crossings.
    u = x*144+.28*noise(5)+.118*noise(14)+.043*noise(65)
    v = y*136+.26*noise(6)+.137*noise(17)+.054*noise(44)
    warp = np.abs(np.cos(u*np.pi))**.84
    weft = np.abs(np.cos(v*np.pi))**.9
    over = .5+.5*np.cos(u*np.pi)*np.cos(v*np.pi)
    braid = over*warp+(1-over)*weft
    ply = np.cos((u*2-v)*np.pi*2)*over+np.cos((v*2+u)*np.pi*2)*(1-over)
    # Twin reinforcing threads repeat at 9-10 mm intervals.
    rip = np.maximum(sat(1.31-abs((u+6)%12-6)),
                     sat(1.31-abs((v+8.5)%17-8.5)))
    patch = .8*noise(4,6)+.44*noise(12)+.22*noise(25)+.075*noise(89)
    faded = sat((patch-.16)*5)
    olive = sat((-patch-.57)*5)
    dirt = sat(noise(9)+.35*noise(22)+.12*noise(154)-.76)
    fuzz = sat(.48*noise(242)+.49*grain-1.18)
    worn = sat(.48*noise(16)+.27*noise(49)+.18*grain+.36*patch-.24)
    thread = (braid-.5)*(.308-.125*worn)+.049*ply+.041*grain
    tone = .733+thread+.089*rip+.102*faded-.17*olive-.153*dirt+.178*fuzz+.135*worn
    height = (.124*braid+.017*ply+.041*rip+.013*grain+.032*fuzz+
              .137*noise(11)+.032*noise(64))*(1-.18*worn)
    rough = .803+.062*grain+.062*rip+.048*ply-.15*worn-.13*dirt+.09*fuzz
    s.save('Lona',tone,height,rough,size/(2*133),
           (1+.037*faded-.091*olive+.057*dirt,1-.046*dirt,1-.08*dirt-.077*olive))


if __name__ == '__main__':
    import surfaces
    graphite(surfaces)
    canvas(surfaces)
