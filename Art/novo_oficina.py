"""Serra armory, an open-sided repair bay and three enclosed test lanes."""
from math import pi
import bpy
from mathutils import Matrix
import carbine
import novo_armas
from novo_model import Model, X,Y,Z,mat,rot
from village import Mason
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
    b('Cal',(0,-2870,1867),(8360,191,3850))
    b(DARK,(0,-2750,1500),(3390,132,3040))
    for k in range(26):
        b('CaixaGasta',(0,-2669,79+108*k),(3250,45,103),8)
    for s in SIGNS:
        b(EDGE,(s*1640,-2634,1520),(112,155,3038),12)
        b(RED,(s*1811,-2756,1570),(141,60,502),12)
    b(DARK,(0,-2665,3008),(3617,248,283),21)
    b(LAMP,(0,-2528,3020),(812,35,62))
    b(METAL,(0,-2626,1512),(1147,47,564),8)
    p.text(PAINT,'HF-04',(0,-2601,1512),-X,Z,196,30)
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


def range_wall(p):
    b=p.box
    b('Barro',(0,5598,1970),(8370,196,3940))
    b('Reparo',(0,5449,676),(8150,139,1352))
    for x in (-2200,-750,750,2200):
        b(METAL,(x,5380,1532),(91,204,3027))
        b(EDGE,(x,5279,1524),(119,27,3037))
        for i in range(12):
            p.pin(DARK,(x,5257,197+229*i),Y,17,24,6)
    for n,x in enumerate((-1450,0,1450)):
        b(DARK,(x,5375,1490),(1320,79,2750))
        for j in range(13):
            b('Ferro' if j%2 else METAL,(x,5277,198+j*169),(1276,154,164),7,rot(.17))
            b(BLACK,(x,5182,241+j*169),(1269,62,40))
        for s in SIGNS:
            b(YELLOW,(x+615*s,5183,1539),(22,54,1606))
            for j in range(6):
                b(BLACK,(x+616*s,5151,829+j*271),(22,12,106))
        b('CaixaGasta',(x,5308,2591),(1257,157,421),11)
        b(BLACK,(x,5210,2592),(751,40,336),9)
        p.text(PAINT,'0'+str(n+1),(x,5188,2592),X,Z,196,26)
        for side in SIGNS:
            b(RED,(x+498*side,5223,2592),(61,34,221),9)
        # Suspended industrial task lamps with side hoods.
        for d in SIGNS:
            p.pipe(METAL,(x+d*417,4420,3444),(x+d*417,4420,2799),12,6)
        b(DARK,(x,4420,2777),(1040,242,112),17)
        b(WHITE,(x,4420,2710),(1018,202,41),8)
        for d in SIGNS:
            p.pipe(LAMP,(x-459,4420+d*63,2670),(x+459,4420+d*63,2670),26,10)
    # Folded equipment lockers on the outer edges of the backstop.
    for s in SIGNS:
        for i in range(3):
            x=s*(2584+431*i)
            b(METAL,(x,5131,1247),(423,577,2490),6)
            b('CaixaVerde',(x,4824,1247),(403,43,2448),8)
            for j in range(7):
                b(DARK,(x,4799,2226-39*j),(252,17,21),4)
            b(BLACK,(x+126,4796,1252),(62,37,236),8)
            b(EDGE,(x+123,4766,1267),(19,48,160),4)
            b(PAINT,(x,4796,1811),(148,14,68))
    for z in (3063,3200):
        p.pipe(EDGE,(-3844,5294,z),(3844,5294,z),31,10)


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
            obj.matrix_world=(Matrix.Translation((x-length*.5,2.144,1.178)) @
                              Matrix.Rotation(-pi*.5,4,'Z'))


def storage(p):
    b=p.box
    # Wall benches and metal tool racks are in the player's turning envelope,
    # outside of the walkable strip. Racks on the left and right differ.
    for side in SIGNS:
        x=side*3520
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
    # A perforated wall rack, spanners, hammers and reels at the back.
    for side in SIGNS:
        x=side*2665
        b(WOOD,(x,-2205,892),(1569,752,127),15)
        for dx in SIGNS:
            b(METAL,(x+dx*638,-2210,428),(119,526,857),12)
        b(METAL,(x,-2614,1652),(1688,129,1247),13)
        for j in range(11):
            b(BLACK,(x,-2545,1116+107*j),(1553,30,21))
        for j in range(7):
            cx=x-622+j*201
            length=477-j*39
            b(EDGE,(cx,-2492,2064-length/2),(39,30,length),8)
            p.ring(EDGE,(cx,-2493,2064),Y,54,30,32,4,12)
            p.ring(EDGE,(cx,-2493,2064-length),Y,48,27,32,4,12)
            p.pin(YELLOW,(cx,-2501,2058),Y,14,109,8)
        for j in range(5):
            cx=x-572+j*125
            b('Car_Polymer',(cx,-2481,1364),(49,56,211),12)
            p.pin(EDGE,(cx,-2481,1201),Z,9,149,7)
            b(RED,(cx,-2481,1441),(54,60,32))
        for j in range(3):
            p.pin('Car_Barrel',(x+219+j*144,-2204,1062),Z,51,212,12)
            p.pin(RED,(x+219+j*144,-2204,1111),Z,51.8,64,12)
            p.pin(EDGE,(x+219+j*144,-2204,1175),Z,32,19,12)
        b(METAL,(x-382,-2112,1029),(426,256,145),14)
        b(RED,(x-382,-2112,1104),(434,269,54),11)
        for j in SIGNS:
            b(EDGE,(x-382+j*141,-1974,1080),(38,18,58))
    m=Mason()
    for side in SIGNS:
        for j in range(2):
            for k in range(1+j):
                crate(m,side*(2.657+j*.891),4.227,k,3+j+k)
    m.finish()


def build():
    p=Model('Oficina')
    structure(p)
    range_wall(p)
    counter(p)
    storage(p)
    p.commit()
    displays()
