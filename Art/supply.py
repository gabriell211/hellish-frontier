"""Masonry helpers for the route's original stores. Run directly for the PBR maps."""
from math import cos, sin, tau

FINISHES = {
    'Juta': ((.56, .396, .218), 'Juta', .316),
    'JutaGasta': ((.424, .334, .211), 'Juta', .397),
    'JutaClara': ((.677, .543, .336), 'Juta', .342),
    'Cordao': ((.345, .23, .12), 'Juta', .135),
    'CaixaVerde': ((.83, .867, .712), 'OlivaCaixa', .84),
    'CaixaGasta': ((.65, .644, .487), 'OlivaCaixa', .938),
    'CaixaClara': ((.97, .932, .737), 'OlivaCaixa', .891),
    'Cinta': ((.144, .151, .137), 'Liga', .32, .72, .55),
    'Rebite': ((.358, .325, .268), 'Liga', .154, .82, .37),
    'Marca': ((.94, .806, .466), 'Tabua', .32)
}


def surfaces():
    import numpy as np
    import surfaces as s
    s.rng = np.random.default_rng(323)
    s.grid(1024)
    # Pulled alternating yarn over and under the warp, with coarse knotted slubs.
    u = 52*tau*s.x+.72*s.noise(17, 7)+.32*s.noise(72, 20)
    v = 47*tau*s.y+.81*s.noise(8, 18)+.36*s.noise(23, 63)
    knot = np.cos(u)*np.cos(v)
    strand = np.cos(2*u)+np.cos(2*v)+.21*np.cos(6*u)+.21*np.cos(6*v)
    weave = .57*knot+.43*strand
    mud = s.sat(.34*s.noise(7)+.19*s.noise(19)+.12*s.noise(59))
    twill = s.noise(160, 10)+s.noise(12, 155)
    fold = np.exp(-abs(s.noise(10, 4)+.16*s.noise(13, 9)) * 6)
    s.save('Juta',.794+.083*weave+.034*twill+.041*s.grain-.127*mud-.052*fold,
           .143*weave+.042*s.grain+.041*twill-.32*fold,
           .826+.036*weave+.049*s.grain-.084*mud,.94,(1, .982, .927))
    # Flaking olive paint exposes honey-coloured wood and oxidised knots.
    line = s.noise(8, 79)+.47*s.noise(13, 238)+.31*s.noise(39, 410)
    ripple = np.sin(s.y*131*tau+2.6*s.noise(3, 21)+.36*line)
    pores = s.sat((-line+.55*s.grain-1.55)*2)
    cut = s.sat((s.noise(5, 355)+.44*s.noise(26, 135)-1.9)*3)
    peel = s.sat((s.noise(23)+.67*s.noise(61)+.42*s.noise(142)
                  +.36*line+.19*s.grain-1.41)*4+cut)
    grime = s.sat(.28*s.noise(12, 4)+.28*s.noise(27, 8)+.11*line)
    value=.77+.037*line+.021*ripple+.027*s.grain-.089*pores-.19*grime
    s.save('OlivaCaixa',value,.027*line+.012*ripple-.08*peel-.095*cut-.042*pores+.012*s.grain,
           .512+.045*line+.063*s.grain+.165*peel+.12*grime,1.88,
           (.514+.338*peel, .552+.078*peel, .362+.043*peel))


if __name__ == '__main__':
    surfaces()


def sandbag(m, x, y, row, edge):
    rng = m.rng
    m.frame(x, y)
    theta = rng.uniform(-.075, .075)
    m.c, m.s = cos(theta), sin(theta)
    n = 24
    phase = rng.random()*tau
    bulge = rng.uniform(.21, .234)
    z = .109 + .196*row
    pts, seam = [], []
    rings = [(-.116,.61),(-.09,.853),(-.062,.955),(-.023,1),(.004,.983),
             (.021,1),(.057,.955),(.091,.83),(.111,.51)]
    for j,(h,k) in enumerate(rings):
        for i in range(n):
            t = tau*i/n
            a,b = cos(t),sin(t)
            r = (abs(a)**3.6+abs(b)**3.6)**(-1/3.6)
            fold = sin(7*t+phase+9*h)+.68*sin(11*t-phase-4*h)
            thickness = k+.016*fold+.011*cos(3*t+phase)
            u = .306*a*r*thickness
            v = bulge*b*r*thickness
            lift = sin(3*t+phase)*.006+cos(t-phase)*.008+fold*.0034
            w = z+h+lift
            if j==0 and row==0: w=-.004
            pts.append((u,v,w))
            if j==4:
                seam.append((u*1.025,v*1.025,w))
    faces=[]
    for j in range(len(rings)-1):
        for i in range(n):
            p, q=j*n+i, j*n+(i+1)%n
            faces.append((p,q,q+n,p+n))
    faces += [tuple(reversed(range(n))),tuple(range(len(pts)-n,len(pts)))]
    fabric = rng.choice(['Juta','Juta','JutaGasta','JutaClara'])
    m.emit(fabric,pts,faces)
    m.curve('Cordao',seam+[seam[0]],.0038,3)
    # A puckered, knotted end protrudes from the outermost sacks.
    if edge:
        m.rod(fabric,(.265*edge,0,z+.02),(.307*edge,0,z+.047),.07,9,.019)
        m.rod('Cordao',(.301*edge,0,z+.044),(.314*edge,0,z+.052),.024,7,.022)
        m.rod(fabric,(.31*edge,0,z+.049),(.324*edge,.016,z+.081),.016,8,.038)
        m.curve('Cordao',[(.308*edge,0,z+.05),(.32*edge,-.024,z+.031),
                           (.318*edge,-.046,z-.012),(.308*edge,-.069,z-.022)],.004,4)


GLYPHS = {
    'H':(5,5,7,5,5), 'F':(7,4,6,4,4), '-':(0,0,7,0,0),
    '1':(2,6,2,2,7), '2':(7,1,7,4,7), '3':(7,1,7,1,7),
    '4':(5,5,7,1,1), '5':(7,4,7,1,7), '6':(7,4,7,5,7),
    '7':(7,1,2,2,2), '8':(7,5,7,5,7), '9':(7,5,7,1,7)
}


def stencil(m, text, side, distance, z, pitch):
    for k,letter in enumerate(text):
        for j,mask in enumerate(GLYPHS[letter]):
            for i in range(3):
                if not mask & (4>>i):continue
                cx = -side*(4*(k-len(text)/2)+i+.5)*pitch
                h = z+(2-j)*pitch
                w = pitch*.486
                pts=[(cx+a*w,side*distance,h+b*w) for a,b in [(-1,-1),(1,-1),(1,1),(-1,1)]]
                m.emit('Marca',pts,[(0,1,2,3) if side<0 else (3,2,1,0)])


def crate(m, x, y, row, serial):
    m.frame(x,y)
    z=.3675+.735*row
    finish = lambda: m.rng.choice(['CaixaVerde','CaixaVerde','CaixaGasta','CaixaClara'])
    signs=(-1,1)
    # Recessed wood under individual boards provides real shadow in the gaps.
    m.box('Madeira',0,0,z,.741,.69,.655)
    for lane in range(-2,3):
        m.box(finish(),0,lane*.143,z+.339,.802,.139,.024)
    for s in signs:
        for lane in range(-2,3):
            m.box(finish(),0,s*.36,z+lane*.11,.767,.032,.106)
            m.box(finish(),s*.384,0,z+lane*.11,.031,.722,.104)
        # Stamped face, storage code, dark metal clasp and sliding pin.
        stencil(m,'HF-'+str(1+serial%9),s,.3778,z,.0163)
        stencil(m,str(11+serial%8),s,.378,z-.111,.009)
        m.box('Ferro',0,s*.386,z+.228,.089,.023,.151)
        m.box('Cinta',0,s*.401,z+.208,.06,.01,.092)
        m.rod('Rebite',(-.047,s*.409,z+.245),(.047,s*.409,z+.245),.011,7)
        m.box('Rebite',0,s*.412,z+.186,.031,.013,.022)
        # Strap iron and the turned-over protective bands on the lid.
        for d in signs:
            m.box('CaixaGasta',0,s*.395,z+d*.317,.858,.043,.095)
            m.box('CaixaVerde',s*.401,0,z+d*.316,.048,.741,.092)
            m.box('Cinta',s*.235,0,z+d*.359,.041,.831,.017)
            m.box('Cinta',d*.235,s*.417,z,.041,.012,.712)
            m.box('Ferro',d*.235,s*.393,z,.033,.036,.539)
            m.box('CaixaGasta',d*.393,s*.382,z,.072,.064,.54)
            for end in signs:
                dz = z+end*.314
                m.box('Cinta',d*.386,s*.419,dz,.101,.008,.082)
                m.box('Cinta',d*.431,s*.374,dz,.009,.095,.085)
                for dx in (.236,.359,.408):
                    m.rod('Rebite',(d*dx,s*.42,dz),(d*dx,s*.426,dz),.0095,5,.0067)
                m.rod('Rebite',(d*.433,s*.362,dz),(d*.438,s*.362,dz),.009,5,.006)
            m.box('Cinta',s*.403,d*.111,z+.058,.012,.049,.094)
        # U-shaped bail resting against the short face.
        m.curve('Rebite',[(s*.407,-.111,z+.076),(s*.428,-.111,z+.076),
                  (s*.429,-.098,z-.018),(s*.43,-.077,z-.034),
                  (s*.43,.077,z-.034),(s*.429,.098,z-.018),
                  (s*.428,.111,z+.076),(s*.407,.111,z+.076)],.008,6)
        m.rod('Ferro',(s*.43,-.068,z-.034),(s*.43,.068,z-.034),.011,7)
        m.box('CaixaVerde',0,s*.367,z+.303,.795,.055,.092)
        m.box('CaixaGasta',0,s*.367,z-.303,.795,.055,.092)
