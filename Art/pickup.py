"""Weathered utility pickup for São Bento. No outside meshes are required."""
from math import cos, pi, sin, tau
import bpy
from village import Mason


class Pickup(Mason):
    def body(self, mat, spans, n=3):
        """Loft rounded cross sections along the chassis, forward to aft."""
        pts, faces = [], []
        count = 4*(n+1)
        for k,(y,hw,lo,hi,corner) in enumerate(spans):
            for j in range(4):
                cx = (hw-corner)*(1 if j in (0,3) else -1)
                cz = hi-corner if j<=1 else lo+corner
                for i in range(n+1):
                    a = (j+i/n)*pi/2
                    pts.append((cx+corner*cos(a),y,cz+corner*sin(a)))
            if k:
                for i in range(count):
                    a,b = count*k+i,count*k+(i+1)%count
                    faces.append((a-count,a,b,b-count))
        faces.extend((tuple(range(count)),tuple(reversed(range(len(pts)-count,len(pts))))))
        self.emit(mat,pts,faces)

    def wheel(self, s, y):
        z = .347
        # Tire beads, crowned tread and recessed steel wheel with lug nuts.
        for mat,depth0,depth1,r,top in (
            ('Pneu',.625,.649,.294,.341),('Pneu',.649,.818,.341,.345),
            ('Pneu',.818,.856,.345,.313),('Pneu',.856,.865,.313,.235),
            ('Cromo',.865,.879,.207,.205),('Ferrugem',.879,.884,.173,.173),
            ('Pneu',.884,.889,.158,.152),('Ferro',.889,.912,.118,.105),
            ('Cromo',.912,.927,.074,.06)):
            self.rod(mat,(s*depth0,y,z),(s*depth1,y,z),r,26,top)
        for k in range(6):
            a=k*tau/6
            v,w = y+.093*sin(a), z+.093*cos(a)
            self.rod('Cromo',(s*.898,v,w),(s*.932,v,w),.014,6)
        for j in range(10):
            phase=tau*j/10
            self.rod('Pneu',(s*.877,y+.19*cos(phase),z+.19*sin(phase)),
                (s*.887,y+.19*cos(phase),z+.19*sin(phase)),.013,6)
        for k in range(30):
            a=k*tau/30
            for depth in (.689,.783):
                v,w=y+.342*sin(a),z+.342*cos(a)
                pts=[(s*(depth+yaw*.043),
                      v+du*.022*cos(a)+dv*.011*sin(a)+yaw*.011*cos(a),
                      w-du*.022*sin(a)+dv*.011*cos(a)-yaw*.011*sin(a))
                     for dv in (-1,1) for yaw,du in ((-1,-1),(1,-1),(1,1),(-1,1))]
                quads=[(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
                self.emit('Pneu',pts,[q if s>0 else tuple(reversed(q)) for q in quads])

    def blister(self, x, y, z, w, h, side=0, top=False, tilt=0., steps=13):
        """Torn paint around a small dark oxide core, fitted to the panel."""
        rng = self.rng
        def on_panel(u, v, depth):
            v += u*tilt
            if top:
                return (x+u, y+v, z+.029525*v+depth)
            if side:
                return (x+depth*side, y+u, z+v)
            return (x+u,y-depth,z+v)
        rim = []
        for i in range(steps):
            a=tau*i/steps
            r = rng.uniform(.59,1.31)
            rim.append((w*r*cos(a),h*r*sin(a)))
        # Rough-edged islands of exposed primer and oxide. Tiny chips only
        # need a single layer. A slight offset avoids overlapping surfaces.
        levels = [('Telha',1), ('Ferrugem',.78), ('Madeira',.43)]
        if w<.014:
            levels = [(rng.choice(('Ferrugem','Telha','Madeira')),1)]
        start = rng.uniform(.0004,.0015)
        for j,(m,f) in enumerate(levels):
            depth = start+j*.00072
            pts = [on_panel(0,0,depth+.00012)]
            pts += [on_panel(u*f,v*f,depth) for u,v in rim]
            faces = [(0,i+1,(i+1)%steps+1) for i in range(steps)]
            if side<0:
                faces=[tuple(reversed(face)) for face in faces]
            self.emit(m,pts,faces)

    def oxidation(self, x, y, z, w, h, side=0):
        for k in range(12):
            u=self.rng.uniform(-w,w)
            v=self.rng.uniform(-h,h)
            du=self.rng.uniform(.005,w*.16)
            dv=self.rng.uniform(.002,h*.29)
            self.blister(x+(0 if side else u),y+(u if side else 0),z+v,
                         du,dv,side,tilt=self.rng.uniform(-.19,.19),steps=10)

    def hood_patina(self):
        rng = self.rng
        # Longer abrasions at the front seam and small blooms on the flat.
        scars = [(-.295,-1.843,.083,.040),(-.244,-1.761,.043,.024),
                 (-.113,-1.903,.024,.017),(.139,-1.771,.035,.019),
                 (.203,-1.786,.066,.042),(.260,-1.724,.048,.026),
                 (.287,-1.159,.051,.021),(-.369,-1.32,.026,.01),
                 (-.051,-1.411,.025,.008),(.055,-1.852,.025,.006),
                 (.021,-1.125,.047,.013),(-.198,-1.104,.049,.018),
                 (-.607,-1.702,.022,.038),(.635,-1.508,.017,.059)]
        for x,y,w,h in scars:
            self.blister(x,y,1.083+.029525*(y+1.939),w,h,top=True,
                         tilt=rng.uniform(-.26,.26),steps=26)
            for i in range(14):
                a = rng.uniform(0,tau)
                u = x+w*cos(a)*rng.uniform(.91,1.82)
                v = y+h*sin(a)*rng.uniform(.83,1.71)
                self.blister(u,v,1.083+.029525*(v+1.939),rng.uniform(.001,.012),
                             rng.uniform(.001,.008),top=True,steps=8)
        for i in range(27):
            self.blister(rng.uniform(-.68,.68),-2.11,rng.uniform(.983,1.005),
                         rng.uniform(.005,.039),rng.uniform(.002,.014),steps=11)

    def wings(self, s, y):
        self.wheel(s,y)
        path = [(s*.862,y+.407*cos(i*pi/18),.352+.454*sin(i*pi/18)) for i in range(19)]
        self.curve('Lata',path,.048,7)
        self.curve('Ferrugem',[(s*.899,j,h-.006) for _,j,h in path],.014,5)
        pts=[]
        for a,j,h in path:
            pts.extend(((a,j,h),(a,j,.848),(s*.543,j,h),(s*.543,j,.848)))
        faces=[]
        for j in range(0,72,4):
            faces.extend(((j,j+1,j+5,j+4),(j,j+4,j+6,j+2),(j+1,j+3,j+7,j+5)))
        if s<0:
            faces=[tuple(reversed(q)) for q in faces]
        self.emit('Lata',pts,faces)
        self.box('Pneu',s*.716,y+.477,.264,.256,.034,.347)

    def cab(self):
        b,r = self.box,self.rod
        # Wraparound greenhouse, windshield seals, drip moulding, rain wipers.
        self.emit('Parabrisa',[(-.76,-.88,1.072),(.76,-.88,1.072),
                               (.73,-.631,1.611),(-.73,-.631,1.611)],[(0,1,2,3)])
        # The dashboard and seats remain visible through the open side windows.
        b('Pneu',0,-.735,1.11,1.49,.214,.126)
        b('Ferro',0,-.76,1.161,1.46,.22,.031)
        for side in (-1,1):
            b('Banco',side*.394,.021,1.187,.526,.137,.38,slope=.25)
            b('Ferro',side*.394,.062,1.359,.135,.033,.105)
            b('Banco',side*.394,.049,1.461,.291,.109,.133)
            for i in range(6):
                b('Madeira',side*.394+.069*(i-2.5),-.047,1.229,.013,.018,.245)
        r('Pneu',(.368,-.723,1.12),(.368,-.517,1.235),.043,12)
        # Cast horn boss, bright spoke inlays and a ribbed leather rim.
        def wheelpoint(i, radius=.185, shift=0):
            a=i*tau/48 + .158
            return (.368+radius*cos(a),-.52+.412*radius*sin(a)+shift,
                    1.24+.853*radius*sin(a))
        self.curve('Pneu',[wheelpoint(i) for i in range(49)],.017,9)
        self.curve('Madeira',[wheelpoint(i,.187,-.015) for i in range(49)],.003,4)
        for i in range(0,48,2):
            r('Banco',wheelpoint(i,.173,-.009),wheelpoint(i,.195,-.01),.004,5)
        for j in (0,24,36):
            r('Pneu',wheelpoint(j,.029),wheelpoint(j),.028,8,.014)
            r('Cromo',wheelpoint(j,.049,-.027),wheelpoint(j,.165,-.016),.007,6)
        r('Ferro',(.368,-.56,1.255),(.368,-.473,1.219),.058,20)
        r('Cromo',(.368,-.565,1.256),(.368,-.559,1.254),.051,20)
        r('Pneu',(.368,-.578,1.262),(.368,-.565,1.256),.041,20)
        r('Ferro',(.367,-.604,1.212),(.174,-.541,1.269),.009,6)
        r('Pneu',(.184,-.542,1.267),(.147,-.531,1.276),.015,8)
        for i in range(3):
            x=.242+i*.123
            r('Pneu',(x,-.771,1.169),(x,-.637,1.185),.068,14)
        b('Pneu',0,-.74,1.188,.216,.108,.018)
        b('Ferro',0,-.631,1.548,.016,.038,.154)
        b('Pneu',0,-.663,1.492,.222,.033,.081)
        b('Cromo',0,-.64,1.493,.212,.018,.071)
        b('Ferro',0,-.893,1.111,1.518,.038,.019)
        b('Cromo',0,-.653,1.58,1.427,.026,.013)
        self.body('Lata',[(-.739,.713,1.613,1.676,.025),(-.516,.794,1.606,1.759,.064),
                          (.147,.787,1.613,1.762,.061),(.366,.747,1.601,1.692,.041)])
        self.body('Pneu',[(-.75,.716,1.6,1.621,.009),(-.546,.807,1.6,1.623,.009),
                          (.353,.789,1.598,1.621,.009)])
        b('Lata',0,.328,1.366,1.55,.072,.511)
        b('Vidro',0,.379,1.362,1.367,.045,.402)
        for s in (-1,1):
            r('Lata',(s*.784,-.881,1.042),(s*.736,-.628,1.639),.055,9)
            r('Pneu',(s*.684,-.889,1.08),(s*.683,-.64,1.605),.013,6)
            b('Lata',s*.747,.243,1.367,.075,.193,.57)
            r('Pneu',(s*.777,-.548,1.087),(s*.74,-.518,1.614),.021,6)
            r('Cromo',(s*.777,-.446,1.087),(s*.737,-.423,1.614),.013,6)
            # Sweeping wipers and exposed pivot arms, set just above the glass.
            r('Pneu',(s*.598,-.865,1.14),(s*.089,-.829,1.216),.011,7)
            r('Ferro',(s*.598,-.873,1.144),(s*.089,-.837,1.221),.007,6)
            r('Ferro',(s*.576,-.90,1.099),(s*.302,-.862,1.191),.009,6)
            r('Cromo',(s*.576,-.912,1.099),(s*.576,-.879,1.10),.023,10)
            # Twin-arm mirrors with a polished lip and a rounded back shell.
            r('Cromo',(s*.807,-.614,1.061),(s*1.01,-.677,1.284),.015,8)
            r('Ferro',(s*.82,-.467,1.067),(s*.957,-.664,1.284),.013,8)
            r('Cromo',(s*.963,-.682,1.257),(s*1.008,-.689,1.368),.018,8)
            b('Ferro',s*1.013,-.683,1.333,.181,.064,.144)
            b('Cromo',s*1.013,-.712,1.333,.16,.031,.126)
            b('Lata',s*1.013,-.728,1.333,.145,.011,.102)
            b('Parabrisa',s*1.013,-.646,1.333,.166,.012,.126)
            b('Cromo',s*.785,-.115,1.093,.041,.655,.021)
            b('Pneu',s*.782,-.115,1.115,.036,.656,.016)
            # Door seams, sill, handles and vent
            b('Ferro',s*.857,-.294,.718,.027,1.047,.688)
            b('Lata',s*.869,-.294,.723,.029,1.019,.653)
            b('Lata',s*.865,-.291,.398,.151,1.118,.081)
            b('Ferrugem',s*.891,-.294,.465,.018,.94,.035)
            self.oxidation(s*.884,-.343,.517,.417,.088,s)
            b('Ferro',s*.886,.031,.972,.033,.159,.042)
            b('Cromo',s*.907,.031,.978,.016,.156,.021)
            b('Cromo',s*.896,-.299,.897,.015,1.026,.024)
            b('Cromo',s*.877,-.982,.897,.021,.304,.026)
            b('Ferrugem',s*.882,-.297,1.039,.021,.971,.011)
            for j in range(6):
                b('Pneu',s*.878,-.99-.026*j,.996,.018,.014,.083)

    def grille(self):
        b,r = self.box,self.rod
        # Recessed radiator with seven guards, two round headlamps and overriders.
        b('Pneu',0,-2.101,.772,1.127,.048,.356)
        # Dense radiator fins behind the stepped louvers.
        for i in range(75):
            b('Ferro',-.518+i*.014,-2.126,.758,.004,.006,.319)
        for i in range(6):
            z=.612+i*.058
            b('Ferro',0,-2.133,z,1.062,.029,.019,slope=-.25)
            b('Cromo',0,-2.149,z+.011,1.062,.006,.004)
        # A narrow enamel badge and cast, winged diamond motif.
        b('Cromo',0,-2.166,.785,.204,.018,.067)
        b('Pneu',0,-2.178,.785,.188,.009,.053)
        self.curve('Cromo',[(-.087,-2.186,.789),(-.033,-2.186,.789),
                           (0,-2.186,.805),(.033,-2.186,.789),(.087,-2.186,.789)],.004,5)
        self.curve('Cromo',[(-.033,-2.186,.789),(0,-2.186,.766),
                           (.033,-2.186,.789)],.004,5)
        for i in range(7):
            x=-.45+i*.15
            b('Cromo',x,-2.151,.761,.026,.021,.324)
            b('Ferro',x,-2.162,.761,.009,.003,.316)
            for z in (.581,.938):
                r('Ferro',(x,-2.161,z),(x,-2.169,z),.009,6)
        for dz in (.582,.933):
            b('Cromo',0,-2.14,dz,1.139,.047,.033)
        for s in (-1,1):
            b('Cromo',s*.554,-2.141,.764,.026,.043,.357)
            previous=-2.09
            for mat,depth,radius,tip in (
                ('Pneu',-2.122,.135,.131),('Cromo',-2.143,.124,.122),
                ('Ferrugem',-2.146,.113,.11),('Cromo',-2.154,.108,.101),
                ('Ferro',-2.158,.101,.095),('Lente',-2.176,.095,.074),
                ('Lente',-2.185,.074,.046),('Lente',-2.188,.046,.021)):
                r(mat,(s*.706,previous,.792),
                      (s*.706,depth,.792),radius,28,tip)
                previous=depth
            for j in range(-4,5):
                h=.092*(1-(j*.19)**2)**.5
                self.curve('Cromo',[(s*.706+j*.017,-2.157-.032*(1-(j*.183)**2)*(1-(i/4)**2),
                           .792+i*.25*h) for i in range(-4,5)],.0022,4)
            b('Cromo',s*.736,-2.109,.605,.177,.047,.086)
            b('Ocre',s*.736,-2.116,.605,.151,.049,.062)
            b('Ferro',s*.429,-2.239,.467,.089,.101,.283)
            self.oxidation(s*.644,-2.098,.963,.158,.057)
        self.body('Cromo',[(-2.241,.856,.357,.501,.042),(-2.12,.906,.35,.496,.044),
                           (-1.994,.903,.359,.493,.035)])
        b('Ferro',0,-2.256,.47,.399,.051,.139)
        b('Ocre',0,-2.289,.47,.356,.031,.094)
        b('Ferro',0,-2.097,.986,1.432,.017,.016)
        b('Cromo',0,-2.103,.998,1.407,.013,.012)
        self.hood_patina()
        # Hand-painted fleet registration.
        for k,paths in enumerate(('0004 0222 2024','000424 0222','0222',
                                  '0004242000','042410','042422020020','240402222000')):
            for path in paths.split():
                pts=[((k-3)*.043+(int(x)-1)*.013,-2.307,.47+(int(z)-2)*.015)
                     for x,z in zip(path[::2],path[1::2])]
                for a,c in zip(pts,pts[1:]):
                    r('Pneu',a,c,.005,5)
        for j in (-1,1):
            self.oxidation(j*.59,-2.244,.427,.192,.041)

    def build_model(self):
        b,r = self.box,self.rod
        self.frame(-3.278,10.8)
        self.s,self.c = sin(.128),cos(.128)
        self.body('Ferro',[(-2.11,.496,.259,.561,.064),(2.102,.523,.248,.547,.065)])
        self.body('Lata',[(-2.093,.813,.557,.957,.114),(-2.021,.868,.493,1.016,.074),
                          (-1.942,.866,.851,1.018,.055),(-.818,.861,.828,1.067,.071),
                          (.32,.844,.838,1.073,.098)])
        self.body('Lata',[(-2.079,.627,.98,1.034,.024),(-1.939,.684,.983,1.083,.046),
                          (-.889,.735,1.017,1.114,.045)])
        # Raised creases, patinated front lip and paint flakes on the hood.
        for side in (-1,1):
            pts=[]
            for y,x,top,h in [(-2.074,.40,1.034,.004),(-1.939,.437,1.083,.027),
                              (-1.204,.526,1.105,.048),(-.897,.563,1.113,.027)]:
                pts.extend([(x*side+dx,y,top+dh) for dx,dh in
                           ((-.095,-.004),(-.019,h),(.022,h),(.085,-.004))])
            self.emit('Lata',pts,[(i,i+1,i+5,i+4) for i in range(12) if i%4!=3])
            self.curve('Ferrugem',[(side*.648,-1.96,1.028),(side*.727,-.927,1.077)],.009,6)
            r('Cromo',(side*.108,-2.114,.543),(side*.108,-2.332,.536),.012,7)
            for j in range(10):
                b('Pneu',side*(.051+.034*j),-.989,1.115,.017,.095,.008,slope=.03)
        self.cab()
        self.grille()
        # Bed with raised belt line, timber bed slats and a battered drop gate.
        b('Ferro',0,1.231,.749,1.527,1.753,.095)
        for i in range(8):
            b('Madeira',-.676+i*.193,1.233,.807,.179,1.674,.037)
        for s in (-1,1):
            for y in (-1.437,1.298):
                self.wings(s,y)
            for a,c in ((-2.012,-1.836),(-1.036,.319),(.353,.898),(1.703,2.121)):
                b('Lata',s*.664,(a+c)/2,.632,.394,c-a,.441)
            b('Lata',s*.801,1.231,.938,.118,1.787,.247)
            b('Cromo',s*.868,1.231,.923,.024,1.734,.029)
            b('Lata',s*.819,1.231,1.063,.146,1.814,.051)
            b('Ferrugem',s*.888,1.231,1.055,.017,1.802,.017)
            for cy in (.419,2.047):
                b('Lata',s*.82,cy,.746,.131,.128,.619)
                b('Ferro',s*.82,cy,1.087,.124,.125,.039)
            b('Lanterna',s*.764,2.127,.741,.092,.036,.215)
            self.oxidation(s*.861,1.451,.954,.522,.081,s)
        b('Lata',0,2.071,.751,1.484,.078,.577)
        for z in (.532,.732,.947):
            b('Lata',0,2.12,z,1.286,.052,.077)
        b('Ferro',0,2.161,.372,1.714,.129,.112)
        r('Pneu',(.318,1.514,.286),(.343,2.263,.243),.051,8)
        self.finish()


def build():
    for name,col,metal,rough in (
        ('Lata',(.83,.774,.585),.18,.58),
        ('Parabrisa',(.103,.158,.186),.42,.105),
        ('Lente',(.72,.675,.563),.53,.164),('Banco',(.111,.082,.051),0,.78),('Pneu',(.011,.009,.008),0,.83),
        ('Cromo',(.441,.427,.382),.76,.34),('Ferrugem',(.209,.043,.008),.17,.91),
        ('Lanterna',(.338,.012,.003),.07,.33)):
        if not bpy.data.materials.get(name):
            mat=bpy.data.materials.new(name)
            mat.diffuse_color=(*col,1)
            if name=='Parabrisa':
                mat.diffuse_color=(*col,.32)
            mat.roughness=rough
            mat.metallic=metal
    Pickup().build_model()
