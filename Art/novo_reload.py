"""Articulated first-person models for the reloading sequence.

Coordinates authored in mm. The export bakes each part into the same camera
space (metres) as the corresponding complete weapon. No runtime skinning.
"""
from functools import partial
from math import cos, sin, tau

from mathutils import Matrix
import carbine
import novo_armas
from novo_model import Model, X, Y, Z, V, mat, rot


# Accessory centres in mm, X tilt in radians, half length and half depth.
MOUNTS = {
    '07': ((0, 302, -212), .240, 52, 34),
    '09': ((0, 276.3, -238.5), -.055, 67, 24),
    '12': ((0, 283, -216), .160, 45, 33),
}

BLACK = 'Car_Carbon'
STEEL = 'Car_Steel'
GUN = 'Car_Barrel'
EDGE = 'Car_Edge'
PAINT = 'Car_White'
GLOVE = 'Car_Glove'
WEB = 'Car_Webbing'
FABRIC = 'Car_Sleeve'
ACCENT = {'07':'Car_Polymer', '09':'Car_Flare', '12':'Car_Brass'}


def place(part, center, tilt):
    obj = part.commit()
    obj.matrix_world = Matrix.Translation(V(center)*.001) @ Matrix.Rotation(tilt,4,'X')


def magazine(code):
    center, tilt, h, d = MOUNTS[code]
    p = Model('Mag'+code)
    accent = ACCENT[code]
    # Sealed dummy insert, raised shoulders and a scuffed rubber heel.
    p.box(GUN, (0,0,0), (42,2*d,h*2-3), 4, steps=2)
    p.box(STEEL, (0,0,h-6), (43,2*d+1,10), 2.2)
    p.box(BLACK, (0,0,h-.5), (37,2*d-4,3), 1.3)
    p.box(STEEL, (0,0,h+.65), (17,2*d-13,1.7), .75)
    for side in (-1,1):
        p.box(EDGE, (side*14,0,h+.8), (2.5,2*d-17,1.5), .65)
    p.box(BLACK, (0,0,-h+5), (48,2*d+5,15), 3.5, steps=2)
    p.box(STEEL, (0,0,-h+13), (46,2*d+4,3), .9)
    p.box(accent, (0,0,-h+16), (45,2*d+2,3), .9)
    p.box(GUN, (0,0,-h-2), (43,2*d,4), 1.4)
    for j in range(-2,3):
        p.box(BLACK, (0,j*7,-h-4), (31,3,2), .7)
    # Grip ridges, stamped facets and two recessed fasteners.
    for side in (-1,1):
        for j in range(-1,2):
            y = j*(d-8)
            p.box(BLACK, (side*21,y,1), (1.8,10,2*h-32), .72)
            p.box(STEEL, (side*22,y,1), (2.2,7,2*h-35), .87)
            p.box(EDGE, (side*23.1,y-2.6,4), (.24,.77,h-18))
        for j in range(5):
            p.box(GUN, (side*23.65,0,-h+20+6*j), (2.8,2*d-10,3.2), .92)
        p.box(BLACK, (side*23.2,0,h-23), (2,2*d-14,15), .75)
        p.box(accent, (side*24.25,0,h-28), (.4,2*d-19,1.5))
        p.text(PAINT,'HF-'+code,(side*24.38,0,h-21.5),side*Y,Z,6,.8)
        p.screw((side*23.6,0,-h+5),side*X,3)
        p.box(accent, (side*17,-d,-1), (2.4,1.5,2*h-38), .48)
    # The compact shell has an overmoulded sleeve under the palm.
    if code=='09':
        p.box(GUN,(0,0,-7),(44,59,79),5)
        for j in range(7):
            p.box(BLACK,(0,0,-40+10*j),(45,62,5),2)
    rear = 31 if code=='09' else d
    p.box(BLACK, (0,-rear-.35,-1), (28,3.6,41), 1.3)
    p.text(PAINT,code,(0,-rear-2.28,9),X,Z,9,1.1)
    for j in range(3):
        p.box(accent, (0,-rear-2.25,-3-j*5), (16-j*4,.7,2), .23)
    for j in range(5):
        p.box(GUN, (-12+j*6,-d-2.5,-h+5), (2.7,1.6,7), .4,rot(.27,'Y'))
    place(p,center,tilt)


def cuff(p, side):
    # Wrist is local to the object being held. The far sleeve tapers back
    # below the camera. Fine geometry is concentrated around the wrist.
    s = side
    # The compact HF-09 tips the hand back another 17 degrees. Drop the
    # left elbow so the sleeve passes below the lens in all three stances.
    v = V((.61,.285,.75) if s<0 else (-.69,.65,.31)).normalized()
    at = V((-108,-49,-51) if s<0 else (103,-64,-33))
    elbow = V((-21,50,-28) if s<0 else (-17,-42,-51))
    axis = v.cross(Z).normalized()
    upper = axis.cross(v)
    data = []
    for dist,w,h in ((332,73,71),(259,68,66),(228,72,69),(199,63,61),
                     (180,67,65),(142,57,58),(122,61,59),(110,58,52),
                     (87,53,52),(67,58,56),(56,50,49),(46,54,55),
                     (30,49,47),(19,51,49),(6,45,44),(-21,40,38)):
        bend = (dist/330)**2
        pos = at-v*dist + elbow*bend
        data.append((*pos,w,h))
    p.sweep(mat(FABRIC),data,sides=22,wrinkled=True,seams=[(3,mat(WEB)),(8,mat(GLOVE))])
    p.lathe(mat(GLOVE),at,v,[(-12,44),(-8,49),(12,48),(23,46),(28,40)],26)
    p.lathe(mat(WEB),at,v,[(-6,48),(-4,50),(17,48),(20,46)],26)
    for t in (-4,17):
        p.pin(GLOVE,at+v*t,v,50-t*.072,2.4,26,.53)
        for j in range(28):
            a = j*tau/28
            n = axis*cos(a)+upper*sin(a)
            p.box(FABRIC,at+v*(t*.72)+n*(50-t*.07),(1.5,5.7,1.5),
                  turn=Matrix((v,n.cross(v),n)).transposed())
    n = (axis*(-s*.77)+upper*.66).normalized()
    turn = Matrix((v,n.cross(v),n)).transposed()
    p.box(GLOVE,at+v*6+n*47,(36,48,9),2.7,turn)
    p.box(WEB,at+v*6+n*52,(29,41,4),1.5,turn)
    for j in (-1,0,1):
        p.box(GLOVE,at+v*6+n*54+n.cross(v)*j*10,(14,4,2),.5,turn)


def grasp(p, side):
    s = side
    def cloth(key, path, up=Z, sides=14, detail=2, trim=False):
        seams = [(2,mat(WEB)),(5,mat(GLOVE))] if trim else []
        p.sweep(mat(key),[(s*x,y,z,w,h) for x,y,z,w,h in path],
                sides=sides,detail=detail,up=up,wrinkled=trim,seams=seams)

    cuff(p,s)
    # Curved palm, reinforced back and stitching toward the knuckles.
    cloth(GLOVE,[(105,-65,-32,36,37),(82,-46,-25,40,40),
                 (65,-32,-17,38,40),(49,-12,-13,29,43),
                 (41,7,-11,22,41),(37,26,-11,17,38),(33,31,-11,12,33)],
          sides=20,detail=3,trim=True)
    cloth(WEB,[(89,-42,-27,20,29),(81,-26,-20,20,33),
               (68,-5,-14,14,36),(57,14,-11,12,35),(49,24,-10,9,27)],
          sides=16,trim=True)
    for j in range(4):
        z = 15-18*j
        cloth(GLOVE,[(81,-27,z-5,7,3),(80,-10,z-3,6,5),(69,6,z,6,4),
                     (60,18,z,4,2)],up=X,sides=8)
    # Left fingertips curl around the forward edge. The right index instead
    # rests on the outside of the receiver, above the guard.
    for j in range(4):
        z = 15-18*j
        if side>0 and j==0:
            cloth(GLOVE,[(46,8,19,12,12),(39,24,26,12,12),
                         (38,42,32,11,11),(37,67,37,10,10),
                         (35,87,40,9,9),(34,99,40,6,6),(34,101,40,3,3)],
                  sides=16,detail=3,trim=True)
            cloth(WEB,[(44,47,38,6,4),(44,57,43,7,4),
                       (42,69,44,7,5),(41,74,43,5,3)],sides=10)
            continue
        reach = 4 if j==3 else 0
        d = 30 if side>0 else 34
        cloth(GLOVE,[(44,6,z,11,10),(40,23,z,12,11),(32,d+2,z,11,10),
                     (21,d+8,z+1,10,9.8),(3,d+10,z+1,10,10),
                     (-14,d+8,z+1,10,9),(-26+reach,d+4,z,9,9),
                     (-31+reach,d-4,z-1,9,8),(-32+reach,d-12,z-1,7,7),
                     (-32+reach,d-16,z-2,3,3)],sides=14,detail=3)
        cloth(WEB,[(47,16,z,6,6),(45,28,z,9,7),
                   (35,d+8,z,7,7),(26,d+14,z,4,5)],sides=10)
        cloth(WEB,[(18,d+16,z+1,4,5),(9,d+18,z+1,5,6),
                   (1,d+18,z+1,5,6),(-7,d+16,z+1,4,4)],sides=10)
        for at in (20,15):
            cloth(BLACK,[(at,d+16,z-5,1.3,1),(at,d+18,z+1,1.3,.95),
                         (at,d+16,z+7,1.3,1)],up=X,sides=6)
    # Thenar pad, thumb and a strip of rubber at its distal joint.
    cloth(GLOVE,[(76,-40,-21,19,20),(59,-44,-11,21,21),
                 (38,-46,-2,19,19),(17,-46,5,16,15),(-5,-46,10,15,14),
                 (-23,-42,12,14,14),(-32,-32,14,12,12),
                 (-35,-21,14,10,11),(-34,-15,14,5,6)],sides=18,detail=3,trim=True)
    cloth(WEB,[(75,-51,-21,8,10),(57,-56,-10,10,12),
               (43,-58,-3,9,11),(31,-58,0,6,8)],sides=12)
    cloth(WEB,[(12,-57,6,5,8),(-6,-58,11,6,10),
               (-21,-55,13,6,9),(-29,-50,14,4,6)],sides=12)
    for j in range(3):
        cloth(GLOVE,[(29+j*4,-61,-8,1.4,1.5),(29+j*4,-63,-2,1.7,1.3),
                     (29+j*4,-61,5,1.4,1.5)],up=X,sides=7)


def grip():
    p = Model('Grip')
    grasp(p,-1)
    place(p,*MOUNTS['07'][:2])


def support():
    carbine.hands(*(mat(key) for key in (GLOVE,WEB,BLACK,FABRIC)))


def pad(p,code):
    # The normally hidden end of the stock turns towards the camera during
    # reload. Keep the trailing edge above the near plane when aiming.
    y,z = (20,-99) if code=='07' else (24,-106)
    p.body(mat(STEEL),[(y-2,27,30,9,0),(y+3,27,30,9,0)],z,.7)
    p.body(mat(BLACK),[(y-7,24,27,8,0),(y-5,26,29,9,0),
                       (y-1.5,26,29,9,0)],z,.7)
    for side in (-1,1):
        p.screw((0,y-7,z+side*19),-Y,3.5)
        for k in range(-4,5):
            length = 19 - max(0,abs(k)-2)*2.6
            x = side*(21-.5*length)
            p.box(GUN,(x,y-7,z+4.8*k),(length,2.6,2.7),.8,rot(side*.14,'Y'))
        p.box(ACCENT[code],(side*26.4,y-.3,z+4),(2.2,2,16),.7)


def body(code):
    if code=='07':
        carbine.build(split=True)
    else:
        novo_armas.weapon(code=='12',split=True)
    p = Model('Socket')
    pad(p,code)
    y,z = (289,-180.5) if code=='07' else (278,-182.5)
    p.box(BLACK,(0,y,z),(47,71,2),.65)
    for s in (-1,1):
        p.box(GUN,(s*24,y,z),(4,72,4),.87)
        p.box(GUN,(0,y+s*36,z),(49,4,4),.87)
        p.box(EDGE,(s*26,y,z+2),(1,54,2),.33)
    p.commit()
    p = Model('Right')
    grasp(p,1)
    place(p,(0,147,-195),-.29)


def models():
    pieces = {'Support':support, 'Grip':grip}
    for code in MOUNTS:
        pieces['Body'+code] = partial(body,code)
        pieces['Mag'+code] = partial(magazine,code)
    return pieces
