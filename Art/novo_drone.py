"""A sentry for the practice course. Local -Y faces the player, Z=0 at soles."""
from novo_model import Model, X, Y, Z, V, rot

BASE='Car_Barrel'
BLACK='Car_Carbon'
GREY='Cinta'
EDGE='Rebite'
SHELL='CaixaGasta'
IVORY='Lata'
ORANGE='Alvo'
GLOW='Luz'


def swivel(p, pos, radius, depth):
    pos=V(pos)
    p.pin(BLACK,pos,X,radius,depth,16)
    for side in (-1,1):
        p.pin(EDGE,pos+side*X*depth*.47,X,radius*.76,depth*.14,12)
        p.pin(GREY,pos+side*X*depth*.55,X,radius*.55,depth*.09,8)
        p.pin(BLACK,pos+side*X*depth*.60,X,radius*.28,depth*.04,6)


def leg(p,s):
    d=s*76
    # Broad articulated feet, separate toe and heel, narrow ankle joint.
    sole=rot(-s*.126,'Z')
    for x,y,z,w,l,h,m in [
            (182,-51,32,175,302,64,BLACK),(181,-49,69,166,291,49,GREY),
            (186,-135,96,174,138,66,SHELL),(181,29,115,146,133,107,BASE)]:
        p.box(m,(s*x,d+y,z),(w,l,h),15,sole)
    for i in range(3):
        p.box(BASE,(s*(182+3*i),d-186+25*i,120),(144,10,18),3,sole)
    ankle = V((s*179,d,156))
    knee = V((s*161,d*.6-81,520))
    hip = V((s*111,0,903))
    swivel(p,ankle,56,128)
    swivel(p,knee,87,154)
    p.rail(BASE,ankle,knee,104,114,13)
    p.rail(SHELL,ankle+V((0,-42,49)),knee+V((0,-42,-57)),153,98,21)
    for i in range(3):
        p.box(GREY,(s*174,d*.76-123,269+i*42),(110,26,18),4,rot(.17))
    p.box(IVORY,(s*163,d*.6-130,507),(154,97,134),29,rot(-.14))
    p.box(ORANGE,(s*163,d*.6-181,509),(108,8,20),3)
    # Contrasting suspension springs and pistons behind each calf.
    for j in (-1,1):
        a=ankle+V((j*45,52,11))
        b=knee+V((j*48,60,-17))
        p.pipe(EDGE,a,b,13,9)
        p.pipe(BLACK,a,a.lerp(b,.66),22,10)
        p.pipe(GREY,a.lerp(b,.22),a.lerp(b,.28),24,10)
    p.rail(GREY,knee,hip,136,152,18)
    p.rail(SHELL,knee.lerp(hip,.21)-Y*29,knee.lerp(hip,.78)-Y*29,167,154,26)
    p.rail(BASE,knee.lerp(hip,.29)-Y*103,knee.lerp(hip,.72)-Y*103,61,21,9)
    for j in (-1,1):
        p.pipe(EDGE,knee+V((j*81,17,0)),hip+V((j*71,30,0)),11,8)
    swivel(p,hip,92,160)


def chassis(p):
    p.box(GREY,(0,7,919),(325,248,168),43)
    p.box(SHELL,(0,-98,938),(239,81,113),18)
    p.box(ORANGE,(0,-138,942),(96,11,23),4)
    # Flexible waist ring, exposed cage and back-mounted power packs.
    p.pin(BASE,(0,0,1096),Z,108,257,14)
    for i in range(5):
        p.pin(GREY,(0,0,1019+i*39),Z,122,21,14)
    for s in (-1,1):
        p.pipe(EDGE,(s*115,-42,958),(s*165,-64,1247),23,9)
        p.pipe(BLACK,(s*145,-55,1122),(s*165,-64,1247),29,9)
        p.box(GREY,(s*119,167,1360),(166,148,361),24)
        p.box(IVORY,(s*122,225,1378),(131,58,257),13)
        p.box(ORANGE,(s*122,253,1443),(134,10,45),3)
        p.pipe(BASE,(s*104,158,1176),(s*115,106,979),27,10)
        p.box(SHELL,(s*105,-4,1367),(243,303,349),52,rot(s*.14,'Y'))
    p.box(GREY,(0,-7,1432),(546,241,178),38)
    p.box(BLACK,(0,-151,1353),(402,52,240),15)
    for s in (-1,1):
        angle = rot(s*.17,'Y')
        p.box(IVORY,(s*114,-177,1414),(214,44,135),19,angle)
        p.box(GREY,(s*112,-197,1402),(127,14,38),5,angle)
        for i in range(4):
            p.box(BLACK,(s*(67+28*i),-205,1409-4*i),(18,7,21),2,angle)
        p.box(SHELL,(s*132,-157,1298),(125,51,102),17,angle)
        for i in (-1,1):
            p.pin(EDGE,(s*(120+i*45),-185,1298),Y,7,9,6)
    p.box(GREY,(0,-175,1318),(133,52,158),19)
    p.pin(BLACK,(0,-207,1331),Y,51,16,12)
    p.pin(ORANGE,(0,-214,1331),Y,41,13,12)
    p.pin(GLOW,(0,-221,1331),Y,23,4,12)
    for i in range(3):
        p.box(EDGE,(0,-203,1248+i*11),(69,8,5))
    # Painted shoulder pauldrons give the drone its 94 cm silhouette.
    for s in (-1,1):
        swivel(p,(333*s,0,1433),105,181)
        p.box(SHELL,(s*352,0,1499),(219,272,146),34)
        p.box(IVORY,(s*438,0,1468),(64,247,161),20)
        p.box(ORANGE,(s*352,-133,1491),(163,23,54),8)
        for k in (-1,0,1):
            p.box(BASE,(s*350+k*38,-145,1490),(15,6,48),2,rot(.37,'Y'))
        p.pin(BLACK,(s*301,-7,1571),Z,27,11,9)
        p.pin(GLOW,(s*301,-7,1579),Z,18,7,9)


def sensor(p):
    p.pin(BASE,(0,0,1567),Z,73,167,16)
    p.pin(EDGE,(0,0,1563),Z,91,37,16)
    p.box(BASE,(0,-20,1702),(306,282,243),48)
    p.box(SHELL,(0,-27,1770),(328,296,153),40)
    p.box(GREY,(0,-85,1768),(345,212,93),25)
    p.box(BLACK,(0,-151,1705),(292,84,128),29)
    # Large central camera with luminous eyebrow and recessed iris.
    p.pin(GREY,(0,-179,1704),Y,98,56,22,6)
    p.pin(BLACK,(0,-205,1704),Y,84,15,24)
    p.ring(ORANGE,(0,-212,1704),Y,73,57,8,2,28)
    p.pin(GLOW,(0,-214,1704),Y,48,9,24)
    p.pin(ORANGE,(0,-219,1704),Y,24,7,18)
    p.pin(GLOW,(0,-223,1704),Y,10,3,12)
    p.box(IVORY,(0,-123,1814),(238,132,71),15,rot(-.006))
    for s in (-1,1):
        p.pin(GREY,(s*156,-8,1704),X,83,53,18,10)
        p.pin(BLACK,(s*184,-8,1704),X,53,17,12)
        p.pin(ORANGE,(s*193,-8,1704),X,22,9,12)
        p.box(ORANGE,(s*112,-192,1704),(54,12,39),7)
        p.box(GLOW,(s*112,-199,1705),(53,7,14),3)
        p.box(IVORY,(s*92,-149,1622),(81,52,58),12,rot(-.31*s,'Y'))
    p.box(GREY,(0,-157,1605),(108,47,50),10)
    for i in range(5):
        p.box(BLACK,(-31+i*15,-182,1605),(7,5,27))


def arms(p):
    # Left forearm supports a quick-release weapon cradle. Right hand grips the guard.
    for s in (-1,1):
        joint = V((s*352,8,1414))
        elbow = V((s*375,-47,1145))
        p.rail(BASE,joint,elbow,99,107,19)
        p.rail(SHELL,joint.lerp(elbow,.33),joint.lerp(elbow,.81),138,152,19)
        swivel(p,elbow,64,144)
    a=V((375,-47,1145))
    b=V((191,-280,1230))
    p.pipe(BASE,a,b,63,10)
    p.rail(GREY,a.lerp(b,.17),a.lerp(b,.87),135,133,25)
    p.rail(IVORY,b+V((25,21,30)),a.lerp(b,.22)+V((15,7,26)),130,98,21)
    p.box(GREY,(138,-289,1237),(126,123,123),23)
    for k in range(4):
        p.box(BLACK,(74,-331,1194+k*28),(68,48,21),5)
        p.box(EDGE,(102,-352,1194+k*28),(25,13,16),3)
    p.box(BASE,(-310,-251,1150),(148,409,157),27)
    p.box(SHELL,(-310,-253,1203),(163,317,109),24)
    p.box(IVORY,(-310,-277,1242),(108,230,51),15)
    p.box(ORANGE,(-310,-353,1248),(108,40,48),7)
    p.rail(GREY,(-346,-269,1193),(112,-280,1224),52,50,7)
    for k in range(6):
        p.box(GREY,(-310,-153-23*k,1271),(76,9,11),2)
    # The saddle holds the separate HF weapon at a 1.40 m bore height.
    # Leave clearance at the rear for the magazine and its release travel.
    for s in (-1,1):
        x=-310+51*s
        p.box(EDGE,(-310+74*s,-338,1125),(16,186,28),5)
        for i in range(5):
            p.box(BLACK,(-310+81*s,-181-21*i,1202),(6,12,51),2,rot(.26))
        p.box(BASE,(x,-369,1307),(24,68,149),6)
        p.box(ORANGE,(x,-369,1350),(26,68,21),3)
        p.box(GREY,(-310+34*s,-369,1372),(32,68,26),5)
        p.pin(EDGE,(x+s*11,-369,1324),X,16,15,10,3)
    p.box(IVORY,(-310,-445,1156),(112,29,79),14)
    p.box(BLACK,(-310,-461,1156),(77,8,37),6)
    for k in range(4):
        p.box(GREY,(-337+18*k,-466,1156),(6,5,33))


def build():
    p=Model('Sentinela')
    for s in (-1,1):
        leg(p,s)
    chassis(p)
    sensor(p)
    arms(p)
    p.commit()
