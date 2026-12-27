"""Serra armory. Covered workshop connecting the avenue to the combat yard."""
from math import pi
import bpy
from mathutils import Matrix
import carbine
import novo_armas
from novo_model import Model, X,Y,Z,mat,rot
from campus import Site
from complexo import arrows, stripe
from supply import crate

METAL='Cinta'
DARK='Car_Barrel'
BLACK='Car_Carbon'
EDGE='Rebite'
YELLOW='Ouro'
PAINT='Marca'
RED='Alvo'
OLIVE='CaixaVerde'
WHITE='Lata'
WOOD='Madeira'
LAMP='Luz'
SIGNS=(-1,1)


def structure(p):
    # The firing lanes remain clear. The upper side windows and clerestory
    # expose parts of the sky even when the camera is at eye level.
    b=p.box
    b('Pedra',(0,1330,-119),(8370,8710,202))
    for ix in range(-5,5):
        for iy in range(-3,6):
            b('Reparo',(ix*807+403,iy*950+475,-13),(803,946,26),4)
    for side in SIGNS:
        x=side*4070
        b('Barro',(x,1330,501),(150,8470,1002))
        b('Pedra',(x,1330,1010),(219,8470,102),12)
        b('Reparo',(x,1330,3430),(155,8470,723))
        b('Cal',(x,1330,3090),(173,8470,123))
        for y in (-2750,-720,1350,3430,5500):
            b(DARK,(x,y,1900),(266,198,3800),15)
            b(METAL,(x-side*122,y,1900),(55,241,3800))
            b(EDGE,(x-side*151,y,960),(21,254,159))
            for zz in (902,1018):
                for shift in (-87,87):
                    p.pin(BLACK,(x-side*165,y+shift,zz),X,19,12,6)
        for j in range(1,16):
            b(METAL,(x,-2750+j*515,2050),(69,37,2030))
        for z in (1112,2330,2961):
            b(METAL,(x,1330,z),(89,8240,66))
        for y in (-1685,333,2398,4459):
            # Hinged storm shutters, mounted at the top of each window.
            b(OLIVE,(x+side*307,y,2785),(734,1788,72),8,rot(-side*.36,'Y'))
            for j in SIGNS:
                p.pipe(METAL,(x,y+j*771,2197),(x+side*581,y+j*771,2875),23,7)
        # Corrugated sheet roofing, separated at the central skylight.
        b(METAL,(side*2320,1340,3995),(3580,8640,75),0,rot(side*.108,'Y'))
        for j in range(16):
            b(DARK,(side*(638+j*223),1340,4136-j*24.2),(47,8630,64))
        b(METAL,(side*572,1340,4120),(104,8520,104))
        # High exposed conduit along the window head.
        for j in (0,1):
            p.pipe('Ferrugem' if j else EDGE,(side*3721,-2880,3205+j*146),
                   (side*3721,5500,3205+j*146),49,12)
        for y in range(-2700,5501,905):
            b(DARK,(side*3732,y,3260),(147,65,323),12)
    for y in (-2690,-687,1330,3365,5430):
        b(METAL,(0,y,3513),(8210,173,163),9)
        b(DARK,(0,y,3426),(8200,233,35))
        for side in SIGNS:
            p.rail(DARK,(side*31,y,4191),(side*4112,y,3750),124,143)
            p.rail(METAL,(side*3847,y,2697),(side*2903,y,3460),97,117)
            for i in range(5):
                p.rail(METAL,(side*768*i,y,3571),(side*768*(i+1),y,4021-i*76),61,64)
    # Floor safety stripes, inlaid service channels and bolts.
    for s in SIGNS:
        for j in range(12):
            b(PAINT,(s*2760,j*656-2370,2),(65,492,4))
        for i in range(21):
            b(METAL,(s*3012,-2590+390*i,4),(153,387,8))
            for k in range(6):
                b(BLACK,(s*3012,-2745+390*i+k*61,9),(113,23,3))
    for y in (1310,-1430):
        b(PAINT,(0,y,2),(5500,64,4))
        for i in range(-14,15):
            b(DARK,(180*i,y,5),(57,68,3),0,rot(-.32,'Z'))


def portals(m):
    # Keep a six-metre clear lane end to end, even below the shutter rails.
    for y,sign,title in ((-5.84,-1,'OFICINA'),(7.85,1,'ARENA')):
        m.frame(0,y)
        for side in SIGNS:
            x=side*5.08
            m.box('Reparo',x,0,1.812,4.077,.272,3.652)
            m.box('Pedra',x,0,.292,4.126,.361,.587)
            m.box('Cal',x,0,3.451,4.186,.367,.391)
            m.box(METAL,3.1*side,0,1.79,.195,.451,3.581)
            for k in range(10):
                m.box(PAINT,3.103*side,0,.327+k*.211,.191,.463,.08)
        m.box(METAL,0,0,3.331,6.29,.401,.802)
        m.box(DARK,0,0,2.885,6.149,.482,.115)
        for i in range(3):
            m.box(EDGE,0,0,2.851-i*.059,6.061,.328,.049)
        # Both sides read correctly, including when returning to the square.
        for face in (1,-1):
            m.c=face
            word=title if face==1 else ('PRAÇA' if sign<0 else 'ARSENAL')
            m.plaque(word,0,-.242,3.172,3.659,.47,'Indigo','Giz')
            for s in SIGNS:
                stripe(m,s*2.437,-.217,3.172,1.066,.367)
                m.box(LAMP,s*2.489,-.272,2.911,.532,.061,.051)
    m.frame(0,0)
    # Shallow lockers and a folded steel backstop, recessed into the
    # returns either side of the open portal.
    for sign,title in ((-1,'RESERVA'),(1,'CALIBRAGEM')):
        x=sign*5.006
        m.box(DARK,x,7.692,1.609,3.421,.053,2.981)
        m.box(EDGE,x,7.653,3.026,3.43,.082,.124)
        m.plaque(title,x,7.643,2.727,2.943,.383,'Indigo','Marca')
        for t in SIGNS:
            m.box(METAL,x+t*1.644,7.642,1.47,.131,.101,2.812)
            for k in range(5):
                m.rod(EDGE,(x+t*1.644,7.599,.35+.521*k),
                      (x+t*1.644,7.57,.35+.521*k),.022,6)
    for i in range(5):
        x=-5.006+(i-2)*.611
        m.box(OLIVE,x,7.628,1.329,.591,.082,2.101)
        for z in (.451,2.069):
            for k in range(4):
                m.box(BLACK,x,7.584,z+k*.062,.376,.026,.023)
        m.box(WHITE,x,7.576,1.729,.224,.024,.121)
        m.label('0'+str(i+1),x,7.558,1.73,.074,DARK,.193)
        m.box(DARK,x+.207,7.583,1.227,.073,.021,.241)
        m.box(EDGE,x+.213,7.556,1.227,.041,.044,.173)
        for z in (.559,1.711):
            m.box(METAL,x-.266,7.579,z,.046,.053,.122)
    for i in range(14):
        m.box('Ferro' if i%3 else METAL,5.006,7.624,.322+i*.151,3.123,.111,.135,slope=.369)
        m.box(BLACK,5.006,7.566,.271+i*.151,3.123,.015,.028)
    stripe(m,5.006,7.604,2.443,3.114,.117)
    # Distinct floor channel for the central route.
    for y in (-4.5,-3.6,-.6,.25,3.2,4.1,6.6,7.5):
        arrows(m,0,y,.022,.712,True,True)
    for side in SIGNS:
        for i in range(16):
            m.box(PAINT,side*1.503,-5.152+.821*i,.014,.032,.562,.009)
    for x,name in ((-3.981,'ARMAMENTO'),(3.524,'TESTE')):
        for s in SIGNS:
            m.rod(METAL,(x+s*1.16,1.68,2.739),(x+s*1.16,1.68,3.462),.013,7)
        m.plaque(name,x,1.675,2.544,2.719,.394,'Ferro','Marca')
    for i in range(3):
        x=2.25+i*1.15
        m.box(METAL,x,5.398,.019,.588,.455,.045)
        m.box(METAL,x,5.398,.652,.056,.073,1.278)
        m.box(RED,x,5.398,.431,.063,.08,.119)
        m.plaque('0'+str(i+1),x,5.32,.698,.375,.251,'Ferro')
    for s in SIGNS:
        for y in (-4.9,-3.75,4.324,5.43,6.5):
            for k in range(2 if y in (-4.9,5.43) else 1):
                crate(m,s*6.335,y,k,int(abs(y*5))+k)
    m.frame(0,0)


def counter(p):
    b=p.box
    # A long laminated bench. The fitted mats and stands leave the table
    # between the viewer and the active lanes below every line of sight.
    b(DARK,(0,2140,686),(4261,757,164),21)
    b(WOOD,(0,2140,761),(4380,846,101),15)
    b(EDGE,(0,1719,758),(4422,33,63),5)
    for x in (-2010,-710,710,2010):
        for y in (1822,2456):
            b(METAL,(x,y,363),(121,122,713),9)
            b(BLACK,(x,y,44),(158,167,87),12)
    for n,x in enumerate((-1330,0,1330)):
        b('CaixaVerde',(x,2112,394),(1164,656,598),16)
        for j in range(3):
            z=194+j*191
            b(DARK,(x,1766,z),(1116,74,176),11)
            b('CaixaClara',(x,1723,z),(1083,32,143),8)
            b(EDGE,(x,1695,z),(275,65,44),6)
            b(BLACK,(x-387,1705,z),(141,19,62),4)
            b(PAINT,(x-387,1691,z),(109,12,34))
            for side in SIGNS:
                p.pin(EDGE,(x+side*514,1706,z),Y,13,12,7)
        b('Car_Webbing',(x,2159,817),(1208,681,16),6)
        for j in range(-11,12):
            b('Car_Glove',(x+50*j,2159,826),(2.1,676,2))
        for j in range(-6,7):
            b('Car_Glove',(x,2159+50*j,826),(1204,2.1,2))
        b(BLACK,(x,2144,849),(1010,292,42),9)
        b(EDGE,(x,1991,843),(982,16,19))
        for x1 in (x-158,x+168):
            b(EDGE,(x1,2144,962),(38,25,199),6)
            b(BLACK,(x1,2144,1043),(44,98,58),7)
            b(METAL,(x1,2144,879),(135,139,21),5)
        b(DARK,(x,1831,872),(574,118,121),9,rot(-.26))
        b(YELLOW,(x,1766,879),(552,12,102),3)
        b(BLACK,(x,1757,880),(532,11,81),3)
        p.text(PAINT,('HF-07','HF-09','HF-12')[n],(x,1750,880),X,Z,59,7.5)
        for d in SIGNS:
            b(LAMP,(x+d*206,1751,882),(52,14,10))
        for j in range(4):
            y=1904+42*j
            b('Car_Polymer',(x-493,y,850),(124,31,46),5,rot(.08,'Z'))
            b(EDGE,(x-534,y-3,851),(14,32,47),3)
        for j in range(3):
            p.pin(EDGE,(x+481,2192+j*68,858),Z,25,64,12)
            p.pin(OLIVE,(x+481,2192+j*68,884),Z,29,19,12)
    for x in (-1940,1940):
        p.pipe(METAL,(x,1950,3414),(x,1950,2986),14,8)
        p.lathe(mat('Car_Steel'),(x,1950,0),Z,[(2752,232),(2791,235),(2882,102),
                                             (3001,82),(3025,63)],24)
        p.pin(EDGE,(x,1950,2746),Z,238,23,24)
        p.pin(LAMP,(x,1950,2726),Z,201,26,24)


def displays():
    # Use the same unmodified hero meshes. Discard the first-person sleeve,
    # then place each prop sideways on its own two padded trestles.
    for build,x,length in [(carbine.build,-1.33,.70),(novo_armas.smg,0,.57),
                           (novo_armas.marksman,1.33,.91)]:
        old=set(bpy.context.scene.objects)
        build()
        for obj in set(bpy.context.scene.objects)-old:
            if obj.name.startswith('HF_Support'):
                bpy.data.objects.remove(obj,do_unlink=True)
                continue
            obj.matrix_world=(Matrix.Translation((x-4-length*.5,2.144,1.178)) @
                              Matrix.Rotation(-pi*.5,4,'Z'))


def storage(p):
    b=p.box
    # Wall benches and metal tool racks are in the player's turning envelope,
    # outside of the walkable strip. Racks on the left and right differ.
    for side in SIGNS:
        x=side*6410
        for y in (-1870,-395,1169,2754):
            b(METAL,(x,y,1152),(643,1324,2284),19)
            for height in (192,696,1200,1704,2218):
                b(OLIVE,(x-side*218,y,height),(392,1251,433),7)
                for dz in (-114,0,114):
                    z=height+dz
                    b(DARK,(x-side*435,y,z),(52,1241,98),4)
                    b(EDGE,(x-side*461,y,z),(43,309,22),5)
        for y in (-2540,-1114,431,1986,3493):
            for shift in (-1,1):
                b(EDGE,(x+shift*405,y,1273),(79,67,2546))
    # Perforated tool boards behind the ammunition drawers.
    for side in SIGNS:
        x=side*6385
        b(METAL,(x,733,2736),(175,6009,798),13)
        for i in range(7):
            b(BLACK,(x-side*84,733,2437+99*i),(30,5936,22))
        for j in range(21):
            y=-2054+j*278
            length=374-j%5*39
            q=x-149*side
            b(EDGE,(q,y,2994-length/2),(29,33,length),7)
            p.ring(EDGE,(q,y,2994),X,47,26,33,4,12)
            p.ring(EDGE,(q,y,2994-length),X,39,24,33,4,12)
            p.pin(YELLOW,(q,y,2994),X,13,109,8)


def build():
    # Reuse the original trussed hall. Stretch only the building shell, so
    # the service bench, weapons, labels and hand tools retain their scale.
    shell=Model('Oficina')
    structure(shell)
    obj=shell.commit()
    obj.scale=(1.716,1.626,1)
    obj.location.y=-1.16
    rack=Model('Ferramentas')
    storage(rack)
    rack.commit()
    bench=Model('Bancada')
    counter(bench)
    bench.commit().location.x=-4
    m=Site()
    portals(m)
    m.finish()
    displays()
