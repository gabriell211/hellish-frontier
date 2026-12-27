"""Cocos nucifera detailing for the village. Run with Python to build the maps.

The Blender functions are called from serra.garden. In the cylindrical UVs
each leaf-scar interval occupies one eighth of the vertically repeating bark.
"""
from math import cos, sin, tau, exp, pi
from random import Random


def stem(m, uvs, path, height, rotation):
    """Sweep the stem along the existing leaning centreline.

    Geometry and growth use their own random stream to keep fronds and all
    other plants in their original positions.
    """
    from mathutils import Vector
    base = path(0)
    rng = Random(round(plane_hash(base, rotation)))
    rand = rng.uniform
    up = Vector((0, 0, 1))

    def radial(a):
        return Vector((cos(a), sin(a), 0))

    close = base.y < 21 and abs(base.x) < 6.5
    far = base.y > 34
    sections = 22 if close else (10 if far else 16)
    count = round(height / (.149 if close else .173))
    # Old scars are compressed near the foot and at the crown. Irregular
    # intervals prevent the trunk from looking like a stack of equal tubes.
    lengths = [rand(.83, 1.2) * (.75+.37*sin(pi*i/count)) for i in range(count)]
    scale = (height+.055)/sum(lengths)
    levels = [-.055]
    for length in lengths:
        levels.append(levels[-1] + scale*length)
    width = rand(.941, 1.105)
    seam = (pi if base.x<0 else 0) + rand(-.24,.24)
    u0 = rand(0, 1)
    v0 = rng.randrange(8)
    pts, tex, faces = [], [], []

    def radius(z, a):
        t = z/height
        # Basal swelling, longitudinal ribs and a swollen crown shaft.
        w = (.148-.052*t+.055*exp(-3.47*z)+.062*exp(-8.8*z)
             + .031*exp(-((t-.97)*11)**2))
        flute = .024*cos(3*a+1.07*z)+.016*sin(7*a+z*2.1)+.009*cos(11*a-z*5.1)
        root = .033*exp(-z*5.6)*(1+.63*sin(7*a)+.44*sin(4*a+rotation))
        return width*w*(1+flute+.023*sin(z*3+rotation)) + root

    # The projecting upper lip, compressed scar and adjoining surface share
    # vertices. The duplicated seam falls on the side facing away from the road.
    profile = ((0,-.0026),(.069,.0067),(.214,.002),(.84,-.001))
    if far:
        profile = ((0,-.002),(.105,.006),(.74,0))
    for i, z0 in enumerate(levels):
        scar_depth = rand(.54,1.17)
        for s, relief in (profile if i<count else ((0,0),)):
            z = z0 + (levels[i+1]-z0)*s if s else z0
            index = len(pts)
            for j in range(sections+1):
                f = j/sections
                a = seam+tau*f
                # A collar follows the asymmetric sag of its old petiole.
                lift = (.013*sin(a*2+2.7*z+rotation)+.005*sin(5*a-4*z)
                        +.0027*cos(9*a+z*6.1)+.008*sin(a+.88*z))
                d = relief*scar_depth*(.82+.31*cos(3*a+z)+.174*sin(6*a-z*4))
                w = radius(z,a)+d
                pts.append(path(z/height)+radial(a)*w+up*lift)
                tex.append((u0+f+.03*z+.015*sin(z*1.47),-(i+s+v0)/8))
                if index and j:
                    b = index+j
                    faces.append((b-sections-2,b-sections-1,b,b-1))
    m.emit('Coqueiro',pts,faces)
    uvs.setdefault('Coqueiro',[]).extend(tex)

    if far:
        return
    # Adventitious roots leave the flared foot in tight clusters. A few run
    # horizontally along the damp paving before disappearing into a joint.
    for k in range(47 if close else 29):
        a = seam+k*2.39996+rand(-.15,.15)
        r = radial(a)
        along = up.cross(r)
        start = rand(.065,.318)
        end = rand(.314,.539)
        x = radius(start,a)-.024
        curl = rand(-.058,.058)
        w = rand(.007,.024)
        knots = [(x,start), (x+.036,start*.73), (.296,start*.29),
                 (end*.73+.092,rand(.005,.028)), (end,-.025)]
        points = [path(z/height)+r*d+along*(curl*i*.25) for i,(d,z) in enumerate(knots)]
        m.curve(rng.choice(('Casca','Casca','Madeira','Limo')),points,w,5)
    # Small frayed strips hanging from old frond bases. Visibility is strongly
    # clustered in the upper metre, with a few remnants lower down.
    for _ in range(22 if close else 12):
        i = rng.randint(4,count-2)
        if rng.random()<.74:
            i = rng.randint(count-8,count-1)
        z = levels[i]
        a = rand(0,tau)
        d = radial(a)
        t = up.cross(d)
        p = path(z/height)+d*(radius(z,a)-.009)
        length = rand(.035,.122)
        bristle = rng.choice(('Casca','Madeira','Madeira','Limo'))
        for j in range(3):
            v = p+t*rand(-.012,.012)
            m.curve(bristle,[v, v+d*.022+up*.004,
                             v+d*.027-up*.027+t*rand(-.007,.007),
                             v+d*rand(.021,.058)-up*length*rand(.73,1.18)+t*rand(-.017,.017)],
                    rand(.0009,.0026),3)
    crown = path(1)
    for k in range(10):
        d = radial(rotation+k*2.39996)
        a = crown + d*.048-up*rand(.19,.35)
        b = crown + d*rand(.11,.19)-up*rand(.049,.14)
        c = b + d*rand(.058,.166)+up*rand(.05,.12)
        m.rod(rng.choice(('Casca','Madeira')),a,b,.049,5,.068)
        m.rod(rng.choice(('Limo','Casca')),b,c,.067,5,.021)


def plane_hash(p, seed):
    return 173187*p.x + 715911*p.y + 963137*seed


def fruit(m, p, crown, tone):
    """An asymmetrical, slightly three-lobed husk and a small stalk."""
    from mathutils import Vector
    axis = (p - crown)
    axis.z = 0
    axis.normalize()
    up = Vector((0,0,1))
    turn = axis.cross(up)
    scale = .93+.14*sin(plane_hash(p,1.0))
    pts, faces = [], []
    bands = ((-.005,.014),(.028,.066),(.083,.091),(.14,.081),(.181,.042),(.19,.014))
    for i,(z,r) in enumerate(bands):
        center = p + up*z*scale-axis*(.26*z)
        for j in range(9):
            a = j*tau/9
            pts.append(center + scale*r*(1+.081*cos(3*a+p.x))*(axis*cos(a)+turn*sin(a)))
            if i:
                b = (i-1)*9+j
                c = (i-1)*9+(j+1)%9
                faces.append((b,b+9,c+9,c))
    faces += [tuple(range(9)), tuple(reversed(range(len(pts)-9,len(pts))))]
    m.emit(tone,pts,faces)
    m.rod('Limo',center,crown+up*.09,.018,5,.01)


def bark():
    """Create a repeatable bark atlas, including raised lips and eroded fibres."""
    import numpy as np
    import surfaces as s
    s.rng = np.random.default_rng(71291)
    size = 2048
    s.grid(size)
    x,y,g = s.x,s.y,s.grain
    noise,sat = s.noise,s.sat
    # Six scales of damage from broad stress to individual vascular bundles.
    mottling = .55*noise(6,4)+.37*noise(12,9)+.28*noise(36,16)
    hair = .72*noise(372,33)+.31*noise(716,99)
    flakes = .62*noise(103,49)+.52*noise(41,82)+.36*noise(255,119)
    cork = .68*noise(302,214)+.4*g+.32*hair
    warped = .019*noise(7,7)+.009*noise(18,13)+.005*flakes+.0018*cork
    phase = (y*8+warped+.5)%1-.5
    # Dark cut, an irregular lip of pale scar tissue below it, then old cork.
    cut = np.exp(-(phase/.023)**2)
    lip = np.exp(-((phase+.063+.009*flakes)/.041)**2)
    worn = sat(.73+.41*noise(18,8)+.12*flakes)
    rings = .61*noise(9,117)+.31*noise(18,235)+.23*noise(54,378)
    strings = sat(1.25*(noise(246,29)+.41*hair+.42*mottling-1.28))
    stipple = sat((.63*noise(487,324)+.47*g+.43*flakes-1.52)*2.6)
    splits = sat(1.25-14*abs(noise(59,10)+.115*flakes+.033*cork))
    splits *= sat(.91*noise(32,43)+.25*cork+.44*mottling)
    # Lichen edges are rough and brighter than the centres of older colonies.
    patina = noise(9,10)+.58*noise(26)+.41*noise(68)+.17*flakes+.135*cork
    lichen = sat((patina-1.56)*3.47)
    border = sat((patina-1.32)*4.21)*(1-lichen)
    moss = sat((-patina+.5*noise(17,7)-1.4)*1.51)
    mineral = .73+.071*mottling+.051*flakes+.049*cork+.038*hair+.058*rings
    albedo = (mineral-.289*cut+.112*lip*worn-.125*strings-.178*splits
              -.124*stipple+.091*lichen+.115*border-.159*moss)
    relief = (1.4*mottling+.45*flakes+.14*cork+.12*hair+.31*rings
              -2.81*cut+1.54*lip*worn-.37*strings-.73*splits-.35*stipple
              +.19*lichen+.31*border+.31*moss)
    rough = (.74+.054*mottling+.052*cork-.098*cut+.083*lip
             -.096*moss+.071*lichen+.041*strings)
    warm = .036*noise(18,9)+.019*hair
    s.save('Coqueiro',albedo,relief,rough,size/(2*1160),
           (1.014+warm-.089*lichen-.192*moss,
            .967-.3*warm+.024*lichen+.082*moss,
            .924-warm+.029*lichen-.124*moss+.063*border))


if __name__=='__main__':
    bark()
