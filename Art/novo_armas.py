"""First-person art for the fictional HF-09 and HF-12 training props.

All sights share the camera axis of HF-07. The meshes are exterior artwork.
"""
from math import sin,cos,tau
import carbine
from novo_model import Model, mat, X, Y, Z, V, rot

BLACK='Car_Carbon'
STEEL='Car_Steel'
GUN='Car_Barrel'
SILVER='Car_Edge'
GOLD='Car_Brass'
PAINT='Car_White'


def chassis(p,long,split=False):
    accent = 'Ocre' if long else 'Car_Flare'
    outer = 'Rebite' if long else 'Cinta'
    end = 646 if long else 507
    # Broad angled cheek piece, sculpted receiver, bolt covers and grip.
    p.body(mat(outer),[(24,27,31,8,-9),(105,27,31,8,-9),(131,31,34,9,-3),
               (303,31,34,9,-3),(337,28,29,9,2)],-97,1.4)
    p.body(mat(STEEL),[(117,32,35,9,-3),(127,32,35,9,-3)],-97,1.1)
    p.body(mat(BLACK),[(288,32,35,9,-3),(301,32,35,9,-3)],-97,1.1)
    p.box(GUN,(0,214,-138),(57,177,38),6)
    p.box(outer,(0,147,-187),(42,60,111),7,rot(-.28))
    p.box(BLACK,(0,134,-235),(47,66,18),3,rot(-.28))
    p.box(STEEL,(0,207,-179),(21,79,9),2)
    p.box(BLACK,(0,196,-162),(12,11,23),3,rot(-.25))
    p.box(GUN,(0,246,-162),(19,8,35),2)
    p.box(outer,(0,278,-159),(58,76,42),5)
    p.box(STEEL,(0,278,-176),(61,79,13),2)
    if not split:
        tilt = .16 if long else -.055
        length = 88 if long else 133
        p.box(GUN,(0,278+tilt*31,-172-length*.5),(44,65 if long else 45,length),4,rot(tilt))
        p.box(outer,(0,278+tilt*77,-167-length),(47,69 if long else 49,16),3,rot(tilt))
    for side in (-1,1):
        p.box(BLACK,(side*30,211,-95),(6,130,22),2)
        p.box(STEEL,(side*34,227,-95),(6,74,15),2)
        p.box(SILVER,(side*35,236,-99),(6,52,3),.7)
        p.box(accent,(side*34,161,-95),(4,19,5),.9)
        p.box(outer,(side*32,214,-122),(6,130,13),2)
        p.box(BLACK,(side*30,160,-139),(7,36,11),1)
        p.pin(STEEL,(side*35,147,-139),X,8,6,14,1)
        p.box(SILVER,(side*39,153,-143),(5,19,6),1,rot(-.61))
        for i in range(5):
            p.box(BLACK,(side*21,138+3*i,-218+11*i),(4,54,4),.7,rot(-.28))
        if not split:
            for i in range(3):
                p.box(SILVER,(side*22,264+tilt*31+i*13,-176-length*.5),
                      (2,5,length*.6),.6,rot(tilt))
        for y in (162,267):
            p.screw((side*35,y,-122),side*X,3)
    p.body(mat(STEEL),[(318,28,30,9,0),(end-13,28,30,9,0),(end,23,24,7,0)],-97,1.1)
    p.body(mat(outer),[(328,29,31,10,0),(end-19,29,31,10,0)],-97,1)
    p.body(mat(accent),[(329,30,32,10,0),(335,30,32,10,0)],-97,.95)
    for side in (-1,1):
        for i in range(11 if long else 6):
            y=350+24*i
            p.box(BLACK,(side*25,y,-70),(11,17,2.6),1,rot(side*.785,'Y'))
            p.box(GUN,(side*29,y,-100),(4,15,26),1.4,rot(-.2))
        for y in (325,end-15):
            p.screw((side*28,y,-92),side*X)
        p.box(BLACK,(side*29,407,-108),(6,119,24),2)
        for k in range(11):
            p.box(STEEL,(side*32,355+k*10,-108),(4,6,22),1)
    p.box(GUN,(0,(end+128)/2,-65),(23,end-128,9),1)
    p.box(STEEL,(0,(end+128)/2,-60),(29,end-128,5),1)
    for j in range(0,end-136,11):
        p.box(STEEL,(0,136+j,-56),(28,7,6),1.3)
    p.pipe(STEEL,(0,end-8,-97),(0,(890 if long else 560),-97),14,20)
    if long:
        p.lathe(mat(GUN),(0,0,-97),Y,[(635,20),(651,20),(656,16),(736,16),
                              (739,19),(747,19),(751,13),(849,13),(858,21),(900,21),(910,17)],28)
        for k in range(8):
            p.pin(SILVER if not k else STEEL,(0,664+k*9,-97),Y,17,5,24,.9)
        p.pin(GOLD,(0,856,-97),Y,20,4,24,.7)
        for side in (-1,1):
            p.box(GUN,(side*26,591,-118),(17,55,25),3)
            p.pin(SILVER,(side*34,606,-118),X,11,6,14,1.3)
            p.pipe(BLACK,(side*29,606,-120),(side*41,733,-135),7)
            p.pipe(outer,(side*32,628,-123),(side*37,681,-129),9.5)
            p.box(BLACK,(side*41,734,-136),(17,22,13),3,rot(-.11))
    else:
        p.lathe(mat(GUN),(0,0,-97),Y,[(500,20),(514,22),(530,22),(532,18),
                                  (543,18),(545,24),(565,24),(570,20)],24)
        for k in range(5):
            p.pin(STEEL,(0,513+k*4,-97),Y,23,2,24,.4)
        p.pin(accent,(0,561,-97),Y,24.2,4,24,.6)
    p.pin(BLACK,(0,909 if long else 569,-97),Y,11,2,18)


def reflex(p):
    # Low open arch. The rectangular window leaves both shoulders visible.
    p.box(BLACK,(0,246,-48),(56,82,21),3)
    p.box(STEEL,(0,244,-37),(79,52,15),2.8)
    p.box('Car_Flare',(0,244,-30),(69,46,2),.6)
    for side in (-1,1):
        p.box(STEEL,(side*37,245,-3),(10,39,60),2.5)
        p.box(BLACK,(side*41,243,-16),(10,28,34),2)
        p.rail(STEEL,(side*38,245,21.6),(side*20,245,35.5),11,39,1.7)
        p.box('Car_Optic',(side*31.6,240,-2),(2,19,45),.65)
        p.box('Luz',(side*36.7,225,11),(2,1.5,8),.38)
        p.screw((side*36.7,225,-16),-Y,3)
        p.screw((side*33,217,-37),-Y,3.25)
        for k in range(6):
            p.box('Car_Flare',(side*46,243,-25+4*k),(2,20,1.6),.46)
        p.pin(GUN,(side*27,239,-50),X,11,13,20,1)
        p.screw((side*33,239,-50),X*side,5)
    p.box(STEEL,(0,245,34),(48,39,11),2.6)
    p.box('Car_Flare',(0,225.2,34),(21,2.5,3),.7)
    p.box(BLACK,(0,211,-36),(47,16,11.5),1)
    p.text(PAINT,'HF-09',(0,202.7,-36),X,Z,6.6,.76)
    p.box(GUN,(0,478,-52),(36,26,17),2)
    for sign in (-1,1):
        p.box(STEEL,(sign*14,478,-41),(7,16,18),2)
    p.box('Alvo',(0,469,-42),(4,3,9),.7)
    for i in range(3):
        p.box('Luz',(-7+7*i,204,-48),(3,2.4,2.4),.6)


def telescope(p):
    p.box(GUN,(0,294,-49),(55,159,16),2.5)
    p.box('Rebite',(0,294,-41),(46,154,7),1.6)
    p.lathe(mat(STEEL),(0,0,0),Y,[(219,36),(221,40),(262,40),(284,29),
                (391,29),(449,42),(487,42),(493,37),(493,34),(391,26),(219,24)],56,True)
    for y,r in ((219,40),(228,41),(244,41),(263,39),(447,41),(474,43),(490,41)):
        p.ring(GUN,(0,y,0),Y,r,34 if y>400 else 24,6,1,48)
    for y in (234,253,465):
        p.ring(GOLD,(0,y,0),Y,42 if y<400 else 43,34 if y>400 else 31,2,.55,48)
    p.ring('Car_Amber',(0,222,0),Y,26,23,3,.8,48)
    p.lathe(mat(BLACK),(0,0,0),Y,[(251,24.5),(391,26.2),(492,34.2),
                (492,33.5),(391,25.4),(251,23.8)],48,True)
    p.ring('Car_Flare',(0,249,0),Y,24.5,23,3,.6,48)
    p.ring(BLACK,(0,217.5,0),Y,37,24,3,.75,56)
    for i in range(48):
        a=tau*i/48
        R=rot(a,'Y')
        p.box(GUN,R@V((0,245,41)),(3.3,20,2.5),.6,R)
        if i%12 not in (1,11):
            p.box(PAINT if i%3==0 else SILVER,R@V((0,215.75,33)),
                  (1 if i%3==0 else .65,.78,4.9 if i%3==0 else 2.6),turn=R)
    for y in (293,373):
        p.ring('Rebite',(0,y,0),Y,34,28,21,1.3,40)
        p.box(STEEL,(0,y,-35),(43,25,17),2.8)
        for sign in (-1,1):
            p.box(GUN,(sign*32,y,0),(10,24,17),2.55)
            p.screw((sign*30,y,9),Z,4.7)
            p.screw((sign*29,y,-49),X*sign,5.4)
    for normal in (Z,-X,X):
        axis=V((0,333,0))
        p.pin(GUN,axis+normal*34,normal,20,14,28,2)
        p.pin(GOLD,axis+normal*43,normal,19,5,28,.8)
        p.pin(STEEL,axis+normal*51,normal,22,14,28,2)
        p.pin(BLACK,axis+normal*58,normal,16,3,28,.65)
        p.screw(axis+normal*60,normal,7)
        for i in range(24):
            a=tau*i/24
            r=normal.cross(Y)*cos(a)+Y*sin(a)
            turn=rot(a,'Z') if normal==Z else rot(a if normal.x<0 else -a)
            p.box('Rebite' if i%6 else PAINT,axis+normal*51+r*22,
                  (2,2,10) if normal==Z else (10,2,2),.45,turn)
    p.box(GUN,(0,211,-48),(47,12,14),1.7)
    p.text(PAINT,'HF-12',(0,204.8,-48),X,Z,7,.9)
    for side in (-1,1):
        p.screw((side*19,205,-48),-Y,3)
        p.box('Car_Brass',(side*35,215,0),(5,1,1.6),.3)


def weapon(long,split=False):
    p = Model('HF12' if long else 'HF09')
    chassis(p,long,split)
    if long:
        telescope(p)
    else:
        reflex(p)
    p.commit()
    if not split:
        carbine.hands(*(mat('Car_'+name) for name in ('Glove','Webbing','Carbon','Sleeve')))


def smg():
    weapon(False)


def marksman():
    weapon(True)


def silencer():
    # Cosmetic prop shell, attachment pivot at the barrel's visual endpoint.
    p=Model('Abafador')
    p.lathe(mat(GUN),(0,0,0),Y,[(-7,22),(-4,25),(12,25),(19,29),(145,29),(152,28),
                               (161,26),(165,22)],36)
    p.pin(BLACK,(0,164,0),Y,14,2,24)
    for y in (7,24,127,149):
        p.pin(SILVER,(0,y,0),Y,29.4 if y>20 else 26,4,32,.8)
    for i in range(16):
        R=rot(i*tau/16,'Y')
        p.box(STEEL,R@V((0,76,28)),(9,89,5),1.7,R)
        p.box(BLACK,R@V((0,76,30.4)),(3,78,1),.38,R)
    for j in range(5):
        p.pin(STEEL if j!=3 else GOLD,(0,132+j*3,0),Y,30,2,32,.5)
    # Single asymmetric witness mark visible from the eye during rotation.
    for i,length in ((0,56),(-1,26),(-2,13),(6,25)):
        R=rot(i*tau/16,'Y')
        p.box(GOLD,R@V((0,33+length*.5,30.91)),(2.6,length,.22),.07,R)
        p.box(GOLD,R@V((0,24,29.42)),(4.7,2.5,.32),.12,R)
        p.box(GOLD,R@V((0,17.96,26.85)),(4.1,1.1,3.2),.22,R)
    p.commit()
