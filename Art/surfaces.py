"""Seamless material maps for Serra do Sino. NumPy, SciPy and Pillow."""
import numpy as np
from scipy.ndimage import map_coordinates
from PIL import Image
from pathlib import Path

dest = Path(__file__).resolve().parents[1] / 'Field' / 'Textures'
dest.mkdir(exist_ok=True, parents=True)
rng = np.random.default_rng(78511)


def noise(n, ny=None):
    ny = ny or n
    return map_coordinates(rng.standard_normal((ny, n), dtype=np.float32), [y*ny, x*n],
                           mode='grid-wrap', order=3)


def sat(t):
    return np.clip(t, 0, 1)


def save(name, value, relief, rough, strength, hue=(1, 1, 1)):
    # Albedo and perceptual roughness in alpha; normal file uses DirectX Y.
    albedo = sat(value[..., None]*np.stack(np.broadcast_arrays(*hue), axis=-1))
    rgba = np.dstack([albedo, sat(rough)])
    grad = np.stack([(np.roll(relief, 1, axis=i)-np.roll(relief, -1, axis=i))*strength
                     for i in (1, 0)] + [np.ones_like(x)], axis=-1)
    norm = grad/np.linalg.norm(grad, axis=-1, keepdims=True)
    for suffix, data in [('D', rgba), ('N', .5+.5*norm)]:
        Image.fromarray((sat(data)*255+.5).astype(np.uint8)).save(dest / f'{name}_{suffix}.png')


def grid(size):
    global x, y, grain
    y, x = np.indices((size, size), dtype=np.float32)/size
    grain = rng.standard_normal(x.shape, dtype=np.float32)


def courses(count, variation):
    # One complete periodic set of individually sized stones.
    widths = rng.uniform(1-variation, 1+variation, count)
    boundaries = np.r_[0., widths.cumsum()]
    boundaries /= boundaries[-1]
    return boundaries.astype(np.float32)


def street():
    global rng
    rng = np.random.default_rng(88982)
    size, metres = 2048, 3.3
    grid(size)
    # Units below are millimetres, including normal-map height.
    mm = metres * 1000
    rows = courses(17, .27)
    v = (y + .006*noise(4) + .0027*noise(12) + .00135*noise(33)
         + .00065*noise(117) + .00031*noise(400)) % 1
    u = (x + .005*noise(7) + .0024*noise(20) + .0016*noise(48)
         + .00062*noise(144) + .00028*noise(460)) % 1
    # A tiny negative float32 rounds to exactly one after the remainder.
    v[v >= 1] = 0
    # Rounded, chipped setts with individual radii, rotations and surface tilts.
    d, tone, tint, level, joint = np.empty((5, size, size), np.float32)
    row = np.searchsorted(rows, v, side='right')-1
    for j, height in enumerate(np.diff(rows)):
        mask = row == j
        borders = courses(int(rng.integers(10, 15)), .39)
        a = (u[mask]+rng.uniform()) % 1
        a[a >= 1] = 0
        i = np.searchsorted(borders, a, side='right')-1
        w = np.diff(borders)[i]
        dx = (a - borders[i] - .5*w)*mm
        dy = (v[mask] - rows[j] - .5*height)*mm
        def per_stone():
            return rng.standard_normal(len(borders)-1, dtype=np.float32)[i]
        r = np.clip(27+per_stone()*9, 11, 48)
        skew = .041*per_stone()
        gap = np.clip(4.3+1.9*per_stone(), 2.5, 9)
        p = abs(dx+dy*skew) - w*(.5*mm) + r + gap
        q = abs(dy-dx*skew*.55) - height*(.5*mm) + r + gap
        d[mask] = r - np.hypot(np.maximum(p, 0), np.maximum(q, 0)) - np.minimum(np.maximum(p,q),0)
        tone[mask], tint[mask] = per_stone(), per_stone()
        level[mask] = 3.8*per_stone()+.026*dx*per_stone()+.026*dy*per_stone()
        joint[mask] = np.clip(14+5*per_stone(), 8, 24)
    del row,u,v
    slab = noise(21)
    grit = noise(389)
    chip = noise(96) + .48*noise(236) + .29*grit + .19*grain
    d -= 9*sat(chip-.68)+1.45*chip
    edge = sat((d+3)/8)
    crown = np.sqrt(sat(d/joint))
    wear = sat((14-d)/19)
    fissure = sat(1.2 - 14*abs(noise(15)+.18*noise(54)+.036*chip)) * sat(chip*.4+slab)
    grit_vein = noise(68)+.47*noise(151)+.21*grit
    pits = sat((grit+.5*grain - 1.65)*2)
    stone = (9+level+10*crown+6*sat(d/59)+1.52*slab+.76*grit_vein
             +.33*grit+.14*grain-.56*pits-2.7*fissure-2.7*wear*chip)
    soil = 1.55*chip+1.08*grit+1.1*grain
    relief = soil+(stone-soil)*edge
    # Depressions in the road fill to one common plane. Water replaces, rather
    # than follows, the normal of every submerged stone and mortar channel.
    bed = 14*noise(3) + 5*noise(6)+1.6*noise(12)
    water = 9 - bed
    depth = water - relief
    pool = sat(.5 + depth*.39)
    wet = sat(.72 + depth*.018 + .16*slab + .059*grit_vein)
    rough = (.62-.40*wet+.17*(1-edge)+.045*grit_vein+.045*grain)*(1-pool)+pool*.069
    albedo = (.686+.081*tone+.022*slab+.037*grit_vein+.031*grit
              +.036*grain-.069*pits-.15*fissure)
    albedo *= (.49+.51*edge)*(.82+.18*crown)
    albedo += (1-edge)*(.06*grain+.06*grit+.05*chip+.085)
    albedo *= (1-.18*wet-.12*pool)
    moss = sat(.44*noise(8)+.25*chip+.14*grain-.16)*(1-sat(d/25))
    ochre = (1-edge)*.11 + tint*.051 + .027*grit_vein
    save('Laje', albedo, np.maximum(relief+bed, 9), rough, size/(2*mm),
         (1+ochre-.16*moss, 1-.2*ochre+.14*moss, 1-ochre-.53*moss))


def wall():
    global rng
    rng = np.random.default_rng(79859)
    size = 2048
    grid(size)
    # Wind, capillary moisture and water running down lime render leave many
    # small marks with no large, high-contrast island on the repeating tile.
    wave = .52*noise(6)+.32*noise(13)+.23*noise(27)+.15*noise(57)
    pores = noise(277)+.54*noise(631)+.42*grain
    sand = noise(123)+.47*pores
    flecks = sat((pores-1.48)*1.62)
    drip = sat(.39*noise(62, 6)+.18*noise(177, 9)+.12*noise(327, 8)+.17*wave-.23)
    scar = .59*noise(24)+.37*noise(51)+.22*noise(118)+.12*pores+.08*grain
    chip = sat((scar+.59*wave-1.15)*4.1)
    exposed = sat((scar+.59*wave-1.37)*3.5)
    crack_field = noise(9)+.235*noise(21)+.076*noise(67)+.019*sand
    hairline = sat(1.04-37*abs(crack_field))*sat(.74*noise(7)+.22*scar)
    # Diffuse dirt stays within the same neutral palette so the underlying
    # blue, ochre and ivory paints keep their identity at a distance.
    base = (.839+.037*wave+.016*scar+.013*sand+.018*grain-.026*flecks
            -.118*drip-.046*chip-.043*exposed-.22*hairline)
    relief = (1.53*noise(7)+.86*wave+.28*noise(57)+.135*sand+.085*pores
              +.053*grain-.18*flecks-.45*chip-.53*exposed-.7*hairline)
    rough = .81-.14*drip+.046*wave+.029*sand+.052*exposed
    save('Reboco',base,relief,rough,size/7200,
         (1+.037*exposed-.038*drip,1-.013*exposed,1-.072*exposed-.08*drip))


def details():
    global rng
    rng = np.random.default_rng(78511)
    grid(512)
    # Bands bend with the growth rings, water has lifted the top coat.
    swirl = noise(9, 3)+.27*noise(29, 4)
    rings = np.sin(x*2*np.pi*78+swirl*2.9+noise(118,5)*.36)
    grainline = noise(171, 7)*.67+.51*noise(38, 3)+.21*rings+.31*noise(253,17)
    hairline = sat((-grainline-1.6)*3.8)
    chip = sat((noise(52,17)+.35*noise(87,41)+.33*grain+noise(22,13)*.57-1.54)*3.2)
    fleck = sat((noise(134,113)+grain*.39-1.98)*1.7)
    save('Tabua',.806+.069*grainline+.024*grain-.199*hairline+.067*chip+.104*fleck,
         .018*grainline+.009*grain+.034*chip+.018*fleck-.045*hairline,
         .549+.056*grainline+.158*chip+.12*fleck,1.1,(1,.99,.955))
    pits = sat((noise(78)+.4*noise(210)+.25*grain-1.7)*2)
    scratch = sat((noise(5, 253)+.22*grain-1.84)*3)
    alloy = .83+.048*noise(8)+.031*grain+.13*scratch-.18*pits
    save('Liga', alloy, .019*grain+.032*pits-.044*scratch,
         .42+.063*grain+.12*noise(14)+.11*pits, .76)
    weave = np.sin(x*2*np.pi*105)*np.sin(y*2*np.pi*105)
    save('Trama', .79+.094*weave+.033*grain+.062*noise(12), weave*.099+.036*grain,
         .86+.033*grain, 1.2)
    rock = .43*noise(7)+.18*noise(15)+.12*noise(31)+.096*noise(60)+.086*noise(121)+.083*noise(249)+.053*grain
    save('Mineral', .735+.22*rock, rock, .66+.11*rock, .87)


if __name__ == '__main__':
    # Use the same long-wave water level for both masks and height.
    street()
    wall()
    details()
