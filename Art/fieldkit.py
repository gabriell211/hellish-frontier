"""Equipment for Serra do Sino. Author in mm, export in metres via armory.py.

The field kit, grenade and carrier face -Y. The knife's broad face also looks towards
-Y, point to +X.
KnifeHand, GrenadeHand and ThrowHand are eye-relative viewmodels.
"""
from math import cos, sin, tau, pi
from mathutils import Matrix
from novo_model import Model, V, X, Y, Z, mat, rot

CANVAS, TAPE, OLIVE = 'Car_Sleeve', 'Car_Webbing', 'Car_Glove'
RUBBER, STEEL, BLACK = 'Car_Carbon', 'Car_Steel', 'Car_Barrel'
BINDING, RED, WHITE = 'Car_Polymer', 'Alvo', 'Giz'
TAN, BRASS, RIM = 'Car_White', 'Car_Brass', 'Car_Edge'
SIDES = (-1,1)


def web(p, key, points, width, depth, n=12, across=X):
    """Ribbon with rolled edges, aligned by an explicit across-web axis."""
    coords=[]
    for i,point in enumerate(points):
        a=V(points[max(0,i-1)])
        b=V(points[min(len(points)-1,i+1)])
        v=across.cross(b-a).normalized()
        u=(b-a).cross(v).normalized()
        for j in range(n):
            t=(j+.5)*tau/n
            def flat(z):return (-1 if z<0 else 1)*abs(z)**.46
            coords.append(V(point)+width*.5*flat(cos(t))*u+depth*.5*flat(sin(t))*v)
    faces=[tuple(range(n)),tuple(range(len(coords)-n,len(coords)))]
    for i in range(len(points)-1):
        for j in range(n):
            a,b=i*n+j,i*n+(j+1)%n
            faces.append((a,b,b+n,a+n))
    p.make(mat(key),coords,faces,smooth=True)


def stitch(p,a,b,step=6,key=TAN):
    a,b=V(a),V(b)
    path=b-a
    u=path.normalized()
    v=u.cross(Y).normalized()
    turn=Matrix((u,v,u.cross(v))).transposed()
    count=max(1,round(path.length/step))
    for j in range(count):
        p.box(key,a+path*((j+.48)/count),(path.length/count*.55,.77,.76),turn=turn)


def buckle(p,x,y,z,width=42):
    scale=width/42
    p.box(RUBBER,(x,y,z),(width,13,33*scale),4,steps=2)
    for side in SIDES:
        p.box(BLACK,(x,y-6,z+side*11*scale),(width-5,4,5*scale),1.7)
        p.box(RIM,(x+side*14*scale,y-7,z),(width*.09,4,16*scale),1)
    p.box(BINDING,(x,y-8,z),(width*.51,5,16*scale),2)
    for j in (-1,0,1):
        p.box(RUBBER,(x,y-10.4,z+4*j*scale),(width*.35,1,1.6),.34)


def plate(p,front):
    """Curved ballistic insert under a separate bound textile envelope."""
    y=-75 if front else 96
    contour=[(-154,-205),(-168,-187),(-168,38),(-158,64),(-109,150),(-92,162),
             (-60,162),(-32,152),(0,150),(32,152),(60,162),(92,162),
             (109,150),(158,64),(168,38),(168,-187),(154,-205)]
    def bend(x,z):return (x/168)**2*36+(z/205)**2*5
    for key,offset,depth,shrink in ((RUBBER,11,46,.955),(CANVAS,0,35,1)):
        pts=[]
        for x,z in contour:
            for face in (-1,1):
                b=(bend(x,z)+offset+depth*.5*face)*(1 if front else -1)
                pts.append((x*shrink,y+b,z*shrink))
        n=len(pts)
        f=[tuple(range(0,n,2)),tuple(range(1,n,2))]
        for j in range(0,n,2):
            k=(j+2)%n
            f.append((j,k,k+1,j+1))
        p.make(mat(key),pts,f,bevel=4.4,steps=2)
    for i,(x,z) in enumerate(contour):
        u,h=contour[(i+1)%len(contour)]
        q=1 if front else -1
        p.pipe(OLIVE,(x,y+q*(bend(x,z)-13),z),(u,y+q*(bend(u,h)-13),h),4.6,9)


def vest():
    p=Model('Vest')
    plate(p,True)
    plate(p,False)
    for s in SIDES:
        side=[(s*x,y) for x,y in [(126,-60),(166,-53),(203,-37),(222,-10),
                                     (223,41),(203,68),(164,84),(136,85)]]
        web(p,OLIVE,[(x,y,-88) for x,y in side],157,22,16,Z)
        for z in (-150,-114,-78,-42,-9):
            web(p,TAPE,[(x+12*s,y-5,z) for x,y in side],24,7,12,Z)
        for y in (-16,19,53):
            p.box(CANVAS,(234*s,y,-82),(11,8,156),3)
        path=[(s*x,y,z) for x,y,z in [(108,-61,92),(112,-67,144),(118,-59,184),
             (120,-35,217),(122,0,231),(123,39,227),(123,66,214),
             (119,86,185),(114,92,139),(109,92,111)]]
        web(p,OLIVE,path,69,28,16)
        web(p,CANVAS,[(x,y,z+4) for x,y,z in path[1:-1]],65,26,16)
        web(p,TAPE,[(s*109,-89,99),(s*114,-86,138),(s*119,-75,189),
                    (s*122,-48,225),(s*123,-16,243),(s*123,10,247),
                    (s*123,49,239),(s*121,80,221),(s*120,104,157)],36,6)
        buckle(p,s*112,-92,142,52)
        for z,y in ((178,-80),(188,-78)):
            p.box(BLACK,(s*118,y,z),(49,7,5),2)
        p.box(TAPE,(s*117,-94,91),(39,10,53),3)
        stitch(p,(s*104,-99,74),(s*104,-99,111),key=OLIVE)
        p.ring(RIM,(s*166,-75,-57),Y,19,12,6,1.2,20)
        p.box(TAPE,(s*166,-74,-94),(23,8,55),3,rot(-.12*s,'Y'))
        p.pin(BLACK,(s*166,-80,-104),Y,5,4,16,.8)
        p.box(RUBBER,(s*172,-75,-11),(28,20,41),6,rot(s*.129,'Y'),2)
        p.box(RED,(s*173,-87,-18),(15,5,14),1.7)
    p.box(OLIVE,(0,-93,91),(190,12,88),6,steps=2)
    for i in range(6):
        p.box(TAPE,(0,-99,61+i*12),(176,4,8),1.8)
    p.box(BLACK,(0,-104,93),(137,7,54),4,steps=2)
    p.box(BINDING,(0,-108,93),(128,4,45),2)
    p.box(RUBBER,(0,-110,93),(122,3,39),1)
    p.text(TAN,'HF-03',(4,-111.78,93),X,Z,20,3)
    for i in range(2):
        p.box(RED,(-51+6*i,-111.9,93),(3.5,.8,23),turn=rot(.18,'Y'))
    for z in (18,-14,-173):
        points=[(x,-97+(x/166)**2*34,z) for x in range(-162,163,18)]
        web(p,TAPE,points,23,8,12,Z)
        for x in range(-150,151,35):
            y=-102+(x/166)**2*34
            p.box(OLIVE,(x,y,z),(6,5,26),1.6,rot(.0025*x,'Z'))
    for index,x in enumerate((-94,0,94)):
        y=-124+10*abs(index-1)
        p.box(OLIVE,(x,y,-90),(90,77,158),15,steps=3)
        p.box(CANVAS,(x,y-8,-105),(86,71,134),14,steps=3)
        p.box(RUBBER,(x,y+2,-15),(68,39,46),6,steps=2)
        p.box(BLACK,(x,y,-2),(73,47,17),5)
        for j in range(4):
            p.box(RIM,(x+16*j-24,y-23,-3),(7,3,13),1)
        p.box(TAPE,(x,y-44,-117),(86,6,26),2)
        for side in SIDES:
            p.box(OLIVE,(x+side*37,y-42,-100),(5,6,111),1.9)
            stitch(p,(x+side*30,y-47,-135),(x+side*30,y-47,-69),key=OLIVE)
        web(p,CANVAS,[(x,y+32,-36),(x,y+32,1),(x,y+15,13),
                      (x,y-19,13),(x,y-38,3),(x,y-44,-21),(x,y-45,-57)],81,8)
        web(p,TAPE,[(x,y+27,8),(x,y,21),(x,y-26,15),(x,y-48,-2),
                   (x,y-51,-29),(x,y-51,-71)],27,6)
        buckle(p,x,y-53,-70,32)
        p.box(TAPE,(x,y-51,-97),(21,6,31),2)
        p.pin(RIM,(x,y-44,-153),Y,5,4,14,.8)
        p.pin(RUBBER,(x,y-46,-153),Y,2.5,2,12)
    p.commit()


def medkit():
    p=Model('Medkit')
    p.box(OLIVE,(0,5,0),(162,79,184),21,steps=4)
    p.box(CANVAS,(0,-25,-4),(155,55,170),20,steps=4)
    p.box(OLIVE,(0,-46,-6),(138,26,141),12,steps=3)
    for s in SIDES:
        p.box(TAPE,(s*45,40,0),(37,18,165),6,steps=3)
        p.box(OLIVE,(s*45,52,-41),(41,11,41),4)
        p.pin(BLACK,(s*45,59,-44),Y,6,7,12,2)
        p.box(BLACK,(s*80,2,-3),(8,32,26),3)
        p.box(TAPE,(s*84,2,-3),(6,22,17),2)
    path=[(x,90) for x in range(-66,67,6)]
    for k in range(1,8):
        t=pi*.5*k/7
        path.append((66+14*sin(t),76+14*cos(t)))
    for z in range(70,-55,-6):
        path.append((80,z))
    path=[(-x,z) for x,z in reversed(path[23:])]+path
    for j,y in enumerate((-9,24)):
        web(p,BLACK,[(x,y,z) for x,z in path],8,5,8,Y)
        for k,(x,z) in enumerate(path):
            if k%2==0:
                p.box(RIM,(x,y,z),(5,5,7),.7)
        x=-32+j*59
        p.box(STEEL,(x,y,94),(14,10,8),2)
        p.ring(RIM,(x,y-5,97),Y,6,3.3,3,.8,16)
        p.sweep(mat(OLIVE),[(x,y-5,100,2,2),(x+10,y-13,101,2,2),
                 (x+16,-42,79,2,2),(x+22,-49,58,1.8,1.8)],up=X,sides=9)
        p.box(BINDING,(x+23,-50,56),(9,6,21),2,rot(-.21,'Y'),2)
    web(p,TAPE,[(-34,14,89),(-30,14,111),(-16,14,115),(19,14,115),
                (32,14,110),(35,14,89)],21,6,12,Y)
    for z in (-57,49):
        p.box(TAPE,(0,-56,z),(139,10,22),3)
        for s in SIDES:
            p.box(CANVAS,(s*46,-61,z),(9,7,22),1.4)
            stitch(p,(s*16,-62,z+6),(s*58,-62,z+6),key=OLIVE)
    p.box(RUBBER,(0,-60,0),(94,9,93),4,steps=2)
    p.box(RED,(0,-65,0),(86,7,85),3,steps=2)
    for s in SIDES:
        stitch(p,(s*38,-68.7,-36),(s*38,-68.7,36),key=TAN)
        stitch(p,(-36,-68.7,s*38),(36,-68.7,s*38),key=TAN)
    p.box(WHITE,(0,-69.5,0),(20,3,61),.75)
    for s in SIDES:
        p.box(WHITE,(s*20.05,-69.5,0),(20.25,3,20),.75)
    p.box(BLACK,(0,-58,-71),(66,5,15),1.5)
    p.text(TAN,'HF-01',(0,-60.72,-71),X,Z,8,1.2)
    p.commit()

# Grip axes of the unanimated first-person pose.
FIST=V((155,397,-126))
AXIS=V((-.756,.49,.434)).normalized()
SIDE=Z.cross(AXIS).normalized()
UP=AXIS.cross(SIDE)
POSE=Matrix((AXIS,SIDE,UP)).transposed()


def knife(held=False):
    p=Model('Knife')
    # Polished edge and dark spine share the same continuous swept profile.
    path=[(59,-16,16,3.5),(76,-17,16,3.5),(84,-20,18,3.4),
          (112,-19,18,3.3),(145,-19,18,3.3),(167,-18,18,3.1),
          (179,-17,16,2.9),(196,-13,11,2.3),(214,-7.8,7.5,1.6),
          (227,-2.7,4.7,.8),(235,1.82,2.13,.19)]
    pts=[]
    for x,b,t,d in path:
        h=t-b
        pts.extend([(x,y,z) for y,z in [(-d*.57,t),(d*.57,t),(d,t-.07*h),
                   (d,b+.51*h),(.31*d,b+.063*h),(.1*d,b),(-.1*d,b),
                   (-.31*d,b+.063*h),(-d,b+.51*h),(-d,t-.07*h)]])
    count=10
    faces=[tuple(range(count)),tuple(range(len(pts)-count,len(pts)))]
    before=len(p.mesh.faces)
    for i in range(len(path)-1):
        for j in range(count):
            a,b=count*i+j,count*i+(j+1)%count
            faces.append((a,b,b+count,a+count))
    p.make(mat(STEEL),pts,faces)
    materials=(RIM,'Rebite',STEEL,RIM,'Cromo',TAN,'Cromo',RIM,STEEL,'Rebite')
    for key in materials:
        if mat(key) not in p.mats:p.mats.append(mat(key))
    for i,face in enumerate(list(p.mesh.faces)[before+2:]):
        face.material_index=p.mats.index(mat(materials[i%count]))
    # Lapped fuller with a fine witness stripe, jimping and model code.
    for s in SIDES:
        p.box(BLACK,(131,3.34*s,10.1),(82,1,5.6),.49)
        p.box(RIM,(131,3.85*s,8.1),(76,.21,.37))
        p.text(TAN,'HF-01',(107,3.98*s,10.9),-s*X,Z,2.5,.39)
    for j in range(8):
        p.box(BLACK,(88+3*j,0,17.94),(1.41,6.44,.81),.29)
    # Full-length grip panels, black ferrule and asymmetric finger stop.
    p.box(STEEL,(-3,0,0),(132,13,28),4,steps=2)
    p.box(RUBBER,(-3,0,0),(119,25,32),9,steps=3)
    for i in range(11):
        x=-48+i*9.3
        p.box(BINDING,(x,0,0),(7.6,28.8,34+2*cos(x*.069)),3.13,rot(.124,'Y'),2)
    for s in SIDES:
        p.box(OLIVE,(-3,s*13.9,0),(99,4,18),1.87)
        for j in range(19):
            p.box(RUBBER,(j*4-39,s*16,0),(1.3,1.37,13),.44,rot(.42,'Y'))
        for x in (-43,38):
            p.screw((x,s*15.65,0),Y*s,4.8)
    p.box(BLACK,(58,0,-3.9),(9,29,60),3.9,rot(.076,'Y'),2)
    p.box(RIM,(59,0,20),(11,22,9),2.8,steps=2)
    p.box(RIM,(55,0,-31),(12,24,9),2.8,steps=2)
    p.box(RUBBER,(-61,0,0),(12,28,35),4,steps=2)
    p.box(BRASS,(-56,0,0),(2,29,36),.85)
    p.ring(STEEL,(-64,0,-10),Y,8,4.1,29,1.45,24)
    blade=p.commit()
    if held:
        blade.matrix_world=Matrix.Translation(.001*FIST)@POSE.to_4x4()


def knife_hand():
    knife(True)
    p=Model('KnifeHand')
    def place(x,y,z):return FIST+UP*x-SIDE*y+AXIS*z
    def cloth(key,path,trim=False):
        seams=[(3,mat(TAPE)),(9,mat(OLIVE))] if trim else []
        p.sweep(mat(key),[(*place(x,y,z),w,h) for x,y,z,w,h in path],
                up=AXIS,sides=16,detail=3,wrinkled=trim,seams=seams)
    # The palm narrows towards the heel. Finger pads curl under the grip,
    # with separate knuckle reinforcement and an opposing thumb.
    wrist=place(-7,-39,-65)
    cloth(OLIVE,[(-7,-39,-65,36,29),(13,-35,-46,37,39),(26,-20,-22,25,46),
           (28,-7,-11,20,43),(28,6,-6,19,44),(23,21,-4,14,41)],True)
    for i in range(4):
        z=33-i*21
        t=i==3
        cloth(OLIVE,[(32,-4,z-4,13,10),(27,13,z,12,11),(19,21,z,12,11),
              (4,25,z,11,10),(-12,22,z,11,10),(-20,13,z,10,10),
              (-22,0,z,10,9),(-20,-12+6*t,z,9,8),(-18,-17+6*t,z,5,5)])
        cloth(TAPE,[(38,0,z,5,7),(35,14,z,7,9),(24,25,z,6,8),(18,29,z,3,6)])
        cloth(RUBBER,[(40,-8,z-6,3,7),(43,3,z,4,7),(36,18,z,4,6)])
    cloth(OLIVE,[(23,-30,-32,19,20),(20,-33,-12,18,21),(11,-35,11,16,17),
           (2,-32,25,14,14),(-8,-27,33,14,14),(-16,-18,38,12,12),
           (-21,-10,39,10,11),(-23,-5,40,6,6)],True)
    cloth(TAPE,[(15,-46,9,7,9),(2,-44,25,6,10),(-11,-36,35,5,9),(-16,-30,41,4,7)])
    # Reinforced thumb and back-of-hand pads follow the closed grip.
    cloth(OLIVE,[(-7,-40,34,4,6),(2,-49,27,6,8),(12,-51,14,6,10),
                 (21,-54,3,5,9),(29,-53,-9,6,9),(39,-49,-24,5,8),
                 (42,-48,-35,3,5)])
    for i in range(3):
        a=5*i
        cloth(OLIVE,[(23+a,-38,10-a,1,3),(28+a,-42,12-a,3,4),(34+a,-43,14-a,4,5),
                    (38+a,-34,15-a,4,6),(40+a,-25,16-a,4,6),
                    (42+a,-15,15-a,3,4),(39+a,-8,11-a,2,3),(34+a,-7,8-a,1,3)])
    cloth(OLIVE,[(22,-62,-18,3,4),(29,-64,-27,4,8),(35,-64,-39,5,10),
                  (40,-55,-49,4,9),(44,-45,-53,3,6)])
    cloth(OLIVE,[(2,-69,-33,3,5),(12,-74,-39,4,8),(19,-74,-45,4,8),
                 (25,-70,-49,4,7),(31,-66,-56,3,4)])
    def hem(points):
        for a,b in zip(points,points[1:]):
            u=place(*a)
            v=place(*b)
            p.pipe(TAPE,u,v,.66,7)
            p.pipe(OLIVE,u,u.lerp(v,.62),.84,7)
    hem([(-5,-45,33),(2,-54,27),(9,-56,18),(16,-57,9),
         (22,-59,1),(28,-59,-8),(34,-57,-16),(39,-54,-24)])
    hem([(21,-65,-18),(26,-67,-23),(31,-69,-30),(35,-68,-39),
         (38,-64,-45),(41,-57,-50),(44,-48,-54)])
    sleeve(p,wrist)
    p.commit()


def sleeve(p,wrist):
    # Ribbed cuff and a gathered sleeve swept down and out of frame.
    arm=V((.57,-.704,-.417)).normalized()
    v=arm.cross(Z).normalized()
    n=v.cross(arm)
    turn=Matrix((arm,v,arm.cross(v))).transposed()
    widths=[(-9,38),(13,44),(36,47),(48,44),(57,52),(77,56),(99,52),
            (118,61),(137,58),(168,65),(198,62),(231,69),(294,73),(364,78)]
    p.sweep(mat(CANVAS),[(*(wrist+arm*d),w,w*.93) for d,w in widths],
            sides=25,detail=3,wrinkled=True,seams=[(3,mat(OLIVE)),(6,mat(TAPE))])
    p.lathe(mat(OLIVE),wrist,arm,[(-2,40),(3,45),(34,49),(43,49),(45,43)],30)
    p.lathe(mat(TAPE),wrist,arm,[(6,45.6),(9,47),(32,50),(36,49)],30)
    for d in (8,34):
        p.pin(OLIVE,wrist+d*arm,arm,47+d*.115,2,30,.59)
    center=wrist+arm*22+n*47
    p.box(RUBBER,center,(28,43,7),3,turn,2)
    p.box(OLIVE,center+n*4,(22,38,5),2,turn)
    for i in (-1,0,1):
        p.box(TAPE,center+n*7+v*(i*8),(14,4,1.5),.65,turn)


# Upright display prop and camera-space pose share the same shell.
THROW_CENTER=V((114,350,-85))
THROW_POSE=rot(-.27,'Z')@rot(-.21,'Y')@rot(-.10)


def grenade(held=False):
    """HF-04 training prop, with grooved grip tiles and a luminous game marker."""
    p=Model('Grenade')
    gold='Ouro'
    def wrap(key,profile):
        p.lathe(mat(key),(0,0,0),Z,profile,48)

    wrap(RUBBER,[(-68,18),(-66,23),(-59,28),(-48,32),(-37,34),
                 (-19,35),(3,34.8),(17,32.6),(27,28),(36,18),(37,13)])
    wrap(STEEL,[(-71,16),(-69,20),(-66,22),(-65,22),(-64,20)])
    wrap(RIM,[(-68,21),(-67,22.5),(-66,22)])
    # Slightly tapered panels wrap the curvature. Dark negative space
    # between rows and a pair of thin raised lips catch the rim lighting.
    rows=[(-65,-52,23,31),(-50,-34,31.8,36.5),(-32,-14,37,38),
          (-12,6,38,36.9),(20,28,34,30),(29.6,37,29,19)]
    divisions=12
    for j in range(divisions):
        theta=(j+.5)*tau/divisions
        for k,(bottom,top,r0,r1) in enumerate(rows):
            if k==3 and j in (0,divisions-1):continue
            tiles=[]
            for z,r in ((bottom,r0),(top,r1)):
                for i in range(5):
                    a=theta+(.5*i-1)*(pi/divisions-.027)+(.028 if k%2 else -.028)
                    for d in (r-4.2,r):
                        tiles.append((d*sin(a),-d*cos(a),z))
            faces=[(0,1,11,10),(8,9,19,18)]
            for i in range(0,8,2):
                faces.extend([(i,i+1,i+3,i+2),(i+10,i+11,i+13,i+12),
                              (i,i+2,i+12,i+10),(i+1,i+3,i+13,i+11)])
            p.make(mat(OLIVE if k in (0,5) else CANVAS),tiles,faces,.86)
        pose=rot(theta,'Z')
        for z,d in ((-42,34.5),(-23,37.4)):
            p.box(OLIVE,pose@V((0,-d,z)),(10,1.4,2.4),.61,
                  pose@rot(.29 if z==-23 else .23))
        p.box(BLACK,pose@V((0,-36.45,10.78)),(2.6,1.56,4.03),.38,pose@rot(.47,'Y'))
    wrap(BLACK,[(6.5,34.9),(7.5,36.4),(17.6,34.9),(19,33.1)])
    wrap(gold,[(7.9,36.4),(8.6,36.9),(17.2,35.6),(17.9,34.8)])
    wrap(RED,[(13.4,36.4),(15.8,35.97)])
    wrap(RIM,[(-13.7,35),(-13.4,36.7),(-13.1,36.7),(-12.7,35)])
    p.box(OLIVE,(0,-33.7,-3),(36.5,7.1,18),1.8,steps=2)
    p.box(BLACK,(0,-37.4,-3),(34,2,15),.88)
    p.text(WHITE,'HF-04',(0,-38.55,-2.6),X,Z,6.3,1.03)
    for s in SIDES:
        p.pin(RIM,(s*14.75,-38.58,-8.4),Y,.73,.55,10)
        p.box(gold,(s*8,-38.58,-8.5),(6,.29,.71),.1)
    # A compact overhanging top with a satin lever and a bright loop.
    wrap(BLACK,[(34,17),(36,21),(38.4,21),(40,18),(44,18),(45,15)])
    wrap(RIM,[(38.2,20),(38.7,21),(40,20)])
    wrap(gold,[(41,18.5),(42.8,18.5)])
    p.box(STEEL,(0,0,50),(33,28,19),4,steps=2)
    p.box(BLACK,(-2,0,54),(32,24,17),3,steps=2)
    p.box(OLIVE,(-.5,0,55),(30,28,10),1.4)
    for x in (-11,11):
        p.pin(RIM,(x,0,53),Y,5.5,31,20,.67)
        p.screw((x,-15.7,53),-Y,3.45)
    for x in (-4,0,4):
        p.box(gold,(x,-14.3,53),(1.5,1.1,5),.4,rot(.25,'Y'))
    strap=[(-20,57),(-19,64),(-14,67),(12,67),(17,64),(29,48),
           (39,26),(43,6),(43,-20),(42,-26)]
    web(p,RIM,[(x,0,z) for x,z in strap],19,5,12,Y)
    web(p,BLACK,[(x+.7,0,z+1) for x,z in strap],15,5,12,Y)
    p.box(STEEL,(0,0,69.85),(22,13,2),.92)
    for x in range(-7,9,4):
        p.box(RIM,(x,0,70.8),(1.7,10,.71),.27)
    p.box(gold,(44.9,0,-15),(2,17,10),.9)
    p.box(OLIVE,(44.6,0,-2),(2.4,17,14),.9)
    # Round-section steel loop with a small contrasting tag.
    p.ring(STEEL,(-18,-16,53),Y,5.8,3.1,5,.81,18)
    normal=V((-.24,-1,.10)).normalized()
    u=normal.cross(Z).normalized()
    v=normal.cross(u)
    center=V((-34,-20,48))
    p.lathe(mat('Cromo'),center,normal,[(1.83*cos(tau*i/8),16+1.83*sin(tau*i/8))
                                       for i in range(8)],32,True)
    p.box(RED,center+u*15.7,(5,5,11),1.7,Matrix((u,-normal,v)).transposed(),2)
    prop=p.commit()
    if held:
        prop.matrix_world=Matrix.Translation(.001*THROW_CENTER)@THROW_POSE.to_4x4()


def grenade_hand(released=False):
    """Both poses share the wrist and sleeve so release never jumps in space."""
    if not released:
        grenade(True)
    p=Model('ThrowHand' if released else 'GrenadeHand')
    def point(x,y,z):
        return THROW_CENTER+THROW_POSE@V((x,y,z))
    def pad(key,path,stitching=False):
        p.sweep(mat(key),[(*point(x,y,z),w,h) for x,y,z,w,h in path],
                up=THROW_POSE@Z,sides=14,detail=3,wrinkled=stitching,
                seams=[(4,mat(TAPE)),(11,mat(OLIVE))] if stitching else [])
    # Thumb nearest the camera, four finger pads curl around the far side.
    wrist=point(64,-37,-51)
    pad(OLIVE,[(64,-37,-51,38,31),(58,-25,-36,32,39),(55,-14,-23,24,45),
               (53,5,-18,20,46),(48,20,-16,18,42),(37,34,-17,14,38)],True)
    for i in range(4):
        z=10-20*i
        r=(.97,1,1,.82)[i]
        if released:
            spread=1.45-i
            reach=(1.08,1,.94,.77)[i]
            joints=[(51,9,12,11),(46,25,12,11),(35,39,11,11),
                    (16,56,11,10),(-7,69,10,10),(-26,74,9,9),(-34,74,6,6),(-36,73,3,3)]
            def open_digit(x,y):
                return (47+(x-47)*reach,15+(y-15)*reach+(i-1)*5,
                        z-2+(51-x)*spread*.16+(51-x)*(.38 if i==0 else 0))
            pad(OLIVE,[(*open_digit(x,y),w*r,h*r) for x,y,w,h in joints])
            pad(TAPE,[(*open_digit(x,y),w*r,h*r) for x,y,w,h in
                     [(25,41,4,5),(10,50,5,8),(-8,60,4,7),(-22,64,3,4)]])
            pad(OLIVE,[(*open_digit(x,y),w*r,h*r) for x,y,w,h in
                      [(-11,61,4,5),(-20,65,5,7),(-31,67,4,6),(-36,71,3,4)]])
        else:
            finger=[(51,9,12,11),(46,25,12,11),(33,39,12,11),(14,47,11,11),
                    (-7,48,11,10),(-25,41,10,10),(-39,28,10,10),
                    (-46,14,10,9),(-47,2,9,8),(-45,-4,6,6)]
            pad(OLIVE,[(x*r,y*r,z-abs(x)*.061,w*r,h*r) for x,y,w,h in finger])
            pad(TAPE,[(x*r,y*r,z-1,w*r,h*r) for x,y,w,h in
                     [(-40,37,4,5),(-49,23,4,8),(-53,13,4,7),(-53,6,3,4)]])
        pad(OLIVE,[(48,8,z,7,8),(52,23,z,9,9),(42,37,z,9,9),(32,45,z,6,8)])
    if released:
        pad(OLIVE,[(55,-27,-39,23,24),(44,-35,-21,22,19),(29,-37,-5,19,17),
                   (11,-36,12,15,14),(-5,-30,24,14,13),(-19,-22,32,13,12),
                   (-26,-16,39,10,10),(-31,-12,42,6,6)],True)
        pad(OLIVE,[(31,-51,-3,5,8),(18,-51,6,6,10),(6,-49,15,5,11),
                   (-6,-43,24,5,10),(-14,-38,28,3,7)])
        pad(TAPE,[(-9,-40,27,4,9),(-18,-34,32,4,8),(-26,-26,40,4,7),(-30,-19,42,3,4)])
        # Curved palm pads visible only in the open silhouette.
        for z in (-35,-15,5):
            pad(OLIVE,[(28,-6,z,5,7),(31,9,z,6,9),(32,22,z,6,8),(29,36,z,5,7)])
    else:
        pad(OLIVE,[(55,-27,-39,23,24),(45,-37,-26,22,19),(27,-45,-20,18,17),
                   (8,-49,-21,15,14),(-9,-48,-20,14,13),(-23,-43,-17,13,12),
                   (-33,-36,-15,11,11),(-39,-29,-14,6,7)],True)
        pad(OLIVE,[(27,-60,-21,5,8),(14,-63,-20,5,10),(0,-63,-20,5,11),
                  (-14,-58,-19,5,10),(-22,-55,-19,3,7)])
        for i in range(3):
            x=8*i
            ridge=[(x-12,-60,-11),(x-10,-68,-17),(x-9,-68,-23),(x-8,-62,-28)]
            p.sweep(mat(TAPE),[(*point(*v),2,2) for v in ridge],up=THROW_POSE@X,
                    sides=8,detail=3)
        pad(OLIVE,[(-39,-35,-14,2,4),(-34,-45,-16,3,7),(-27,-53,-18,3,8),
                   (-22,-54,-18,3,7)])
    pad(OLIVE,[(31,-57,-34,3,6),(43,-55,-29,5,13),(55,-47,-24,7,16),
               (66,-34,-20,7,19),(71,-19,-16,6,18),(73,-5,-12,4,9)])
    for z in (-24,-14,-4):
        pad(TAPE,[(55,-47,z,3,4),(62,-40,z,4,4),(69,-29,z,4,4),
                  (74,-18,z,4,4),(73,-11,z,3,4)])
    sleeve(p,wrist)
    p.commit()


def models():
    return {'Vest':vest,'Knife':knife,'Medkit':medkit,'KnifeHand':knife_hand,
            'Grenade':grenade,'GrenadeHand':grenade_hand,
            'ThrowHand':lambda:grenade_hand(True)}
