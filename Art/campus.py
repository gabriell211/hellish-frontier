"""Serra do Sino annexes. Metres, +Y downrange, Z up, camera at (0, 0, 1.64)."""
from math import sin, cos, pi, tau, ceil
from random import Random
from functools import lru_cache

import bpy
from mathutils import Vector
from village import Mason
import joinery


@lru_cache(None)
def lettering(message):
    """Turn Blender's built-in lettering into sign geometry once per inscription."""
    curve = bpy.data.curves.new('Stencil', 'FONT')
    curve.body = message
    curve.align_x = 'CENTER'
    curve.align_y = 'CENTER'
    curve.resolution_u = 3
    curve.offset = .008
    obj = bpy.data.objects.new('Stencil', curve)
    bpy.context.collection.objects.link(obj)
    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh = evaluated.to_mesh()
    mesh.calc_loop_triangles()
    coords = [(v.co.x, v.co.y) for v in mesh.vertices]
    triangles = [tuple(poly.vertices) for poly in mesh.loop_triangles]
    evaluated.to_mesh_clear()
    bpy.data.objects.remove(obj,do_unlink=True)
    bpy.data.curves.remove(curve)
    return coords, triangles


class Site(Mason):
    def __init__(self):
        super().__init__()
        self.walls = []

    def obstacle(self, x, y, width, depth):
        # The player controller uses the same axis-aligned footprints in both engines.
        assert self.c in (-1, 0, 1)
        self.walls.append([round(v,4) for v in
            (self.ox+x*self.c-y*self.s, self.oy+y*self.c+x*self.s,
             width if self.c else depth, depth if self.c else width)])

    def label(self, text, x, y, z, height, mat='Giz', width=None, flat=False):
        coords, triangles = lettering(text)
        xx, zz = zip(*coords)
        cx, cz = (min(xx)+max(xx))/2, (min(zz)+max(zz))/2
        size = height/(max(zz)-min(zz))
        wide = min(size, width/(max(xx)-min(xx))) if width else size
        if flat:
            pts = [(x+wide*(a-cx),y+size*(b-cz),z) for a,b in coords]
        else:
            pts = [(x+wide*(a-cx),y,z+size*(b-cz)) for a,b in coords]
        self.emit(mat,pts,triangles)

    def plaque(self, text, x, y, z, w, h, bg='Indigo', ink='Giz'):
        self.box('Ferro',x,y+.008,z,w+.035,.049,h+.035)
        self.box(bg,x,y-.016,z,w,.023,h)
        self.label(text,x,y-.03,z,h*.54,ink,w*.8)
        for side in (-1,1):
            self.rod('Rebite',(x+side*(w*.5-.032),y-.026,z),
                     (x+side*(w*.5-.032),y-.034,z),.009,6,.006)

    def ground(self,x1,x2,y1,y2,finish='Pedra',step=.58,z=0):
        # Dense shared floor vertices resolve contact shadow variation.
        nx,ny = ceil((x2-x1)/step),ceil((y2-y1)/step)
        pts=[(x1+(x2-x1)*i/nx,y1+(y2-y1)*j/ny,z)
             for j in range(ny+1) for i in range(nx+1)]
        ids=[j*(nx+1)+i for i in range(nx) for j in range(ny)]
        self.emit(finish,pts,[(i,i+1,i+nx+2,i+nx+1) for i in ids])

    def paved(self,x1,x2,y1,y2):
        """Broken staggered coursing with individually mitred arrises."""
        self.ground(x1,x2,y1,y2,'Limo',.7,-.017)
        rows=ceil((y2-y1)/.433)
        dy=(y2-y1)/rows
        for i in range(rows):
            self.stone_course((x1+x2)*.5,y1+dy*i+.005,0,x2-x1,dy-.009,.051,
                              self.rng.uniform(.57,.78),self.rng)

    def clump(self,x,y,z,size,leaves=10,flowers=False):
        """Folded rosette with drooping tips and occasional scarlet blooms."""
        r=self.rng
        for i in range(leaves):
            angle=(i+1)*2.4+r.uniform(-.27,.27)
            dx,dy=cos(angle),sin(angle)
            reach=r.uniform(.56,1.1)*size
            arch=r.uniform(1.12,2.52)*size
            curve=r.uniform(.52,.95)*arch
            w=r.uniform(.09,.195)*size
            pts=[]
            for j in range(5):
                t=j/4
                width=(.026+.911*sin(t*pi)**.78)*w
                for k in (-1,0,1):
                    h=z+t*arch-t*t*curve+width*(.29 if not k else .13*k*cos(angle))
                    pts.append((x+dx*reach*t-dy*width*k,y+dy*reach*t+dx*width*k,h))
            tone=r.choice(('Bot_Musgo','Bot_Oliva','Bot_Jade','Bot_Verde','Bot_Mata'))
            self.emit(tone,pts,[(k,k+3,k+4,k+1) for k in range(12) if k%3!=2])
            if flowers and i%2:
                q=Vector(pts[10])
                for j in range(4):
                    a=j*1.64+angle
                    u=Vector((cos(a),sin(a),.57))*size*.18
                    v=Vector((-sin(a),cos(a),.23))*size*.072
                    mid=q+.56*u+Vector((0,0,size*.084))
                    self.emit(r.choice(('Flor','Petala','Carmim')),
                              [q,mid-v,mid,mid+v,q+u],[(0,1,2),(0,2,3),(1,4,2),(2,4,3)])

    def palm(self,x,y,h,spread=1):
        r=self.rng
        wind=r.uniform(-.76,.76)
        up=Vector((0,0,1))
        trunk=lambda t:Vector((x+wind*t*t,y+.47*sin(1.7*t),h*t))
        for i in range(17):
            t=i/17
            w=.212-.103*t
            self.rod('Coqueiro',trunk(t),trunk((i+1)/17),w,9,w*.917)
        p=trunk(1)
        for i in range(12):
            a=i*2.4+r.uniform(-.23,.23)
            u=Vector((cos(a),sin(a),0))
            v=Vector((-u.y,u.x,0))
            reach=spread*r.uniform(2.66,3.97)
            lift=spread*(.75+i*.359)
            fall=r.uniform(2.33,3.36)*spread
            stem=lambda t:p+u*(reach*t)+up*(lift*t-fall*t*t)+v*(.29*t*t)
            tone=r.choice(('Jade','Mata','Musgo','Verde'))
            self.curve(tone,[stem(j/12) for j in range(13)],.018*spread)
            for k in range(17):
                t=.078+.052*k
                for hand in (-1,1):
                    point=stem(t+hand*.012)
                    ac=r.uniform(.83,1.14)*spread
                    blade=(u*(.183+.39*t)+hand*v*(.79-.43*t))*ac
                    rib=(u*.074-v*.038*hand+up*r.uniform(-.031,.026))*spread
                    drop=up*ac*r.uniform(.61,.95)
                    pts=[]
                    for dt in (0,.36,.73,1):
                        center=point+blade*dt+up*(dt*.33*ac)-drop*dt*dt
                        w=rib*(.99-dt**3*.96)
                        pts.extend((center-w,center+w))
                    self.emit(tone,pts,[(j,j+2,j+3,j+1) for j in (0,2,4)])

    def shade_tree(self,x,y,h):
        r=self.rng
        self.rod('Casca',(x,y,-.05),(x+.13,y+.11,h*.73),h*.058,7,h*.024)
        for i in range(8):
            a=i*2.4
            dx,dy=cos(a),sin(a)
            end=(x+.24*h*dx,y+.24*h*dy,h*(.74+.04*i))
            self.rod('Casca',(x+.08,y,h*.51),end,h*.026,5,.019)
            for k in range(5):
                cx=end[0]+r.uniform(-.17,.17)*h
                cy=end[1]+r.uniform(-.17,.17)*h
                self.clump(cx,cy,end[2]+r.uniform(-.11,.08)*h,h*.19,5)

    def lantern(self,x,y,z,reach=.52):
        b=self.box
        self.rod('Ferro',(x,y,z),(x,y,z-reach),.012,6)
        self.profile('Ferro',x,y,z-reach,[(0,.181),(.026,.193),(.137,.066),(.201,.053)],16)
        self.profile('Luz',x,y,z-reach,[(-.122,.046),(-.073,.084),(.01,.066)],12)
        self.profile('Ouro',x,y,z-reach,[(.13,.068),(.15,.071)],10)


def door(m):
    """One solid leaf. Local pivot is (0, 0, 0), front is -Y."""
    m.box('PortaCedro',.8,0,1.275,1.6,.075,2.55)
    for exterior in (True,False):
        m.frame(0 if exterior else 1.6,.152 if exterior else -.152)
        if not exterior:
            m.c=-1
        for px in (.081,1.519,.80):
            joinery.raised(m,'PortaCedro',px,1.274,.143,2.523,
                           [(0,.183),(.009,.213),(.017,.223)])
        for z in (.092,.669,1.529,2.476):
            joinery.raised(m,'PortaCedro',.8,z,1.582,.124,
                           [(0,.185),(.012,.218),(.019,.223)])
        for px in (.44,1.16):
            for a,b in ((.092,.669),(.669,1.529),(1.529,2.476)):
                joinery.panel(m,px,(a+b)*.5,.558,b-a-.132,'PortaCedro',m.rng)
        hinge=.032 if exterior else 1.568
        for z in (.204,1.51,2.351):
            joinery.hinge(m,hinge,z,-1 if exterior else 1,.231,.443,True)
        px = 1.504 if exterior else .096
        sign = -1 if exterior else 1
        joinery.raised(m,'Cinta',px,1.037,.097,.263,[(0,.219),(.007,.24)])
        for h in (.983,1.102):
            m.rod('Ouro',(px,-.236,h),(px,-.303,h),.026,13,.022)
        m.curve('Ouro',[(px,-.298,1.102),(px+.062*sign,-.314,1.105),
                        (px+.176*sign,-.315,1.111),(px+.194*sign,-.293,1.111)],.016,9)
        m.rod('Vidro',(px,-.302,.983),(px,-.306,.983),.009,8)
        if exterior:
            joinery.knocker(m,.8,1.796,.225,.081,.002,True)
    m.frame(0,0)


def mug(m,x,y,z,mat='Cal'):
    m.profile(mat,x,y,z,[(0,.039),(.02,.044),(.086,.047),(.093,.046),(.093,.037),(.071,.036)],14)
    m.profile('Madeira',x,y,z,[(.068,.035),(.073,.036)],12)
    m.curve(mat,[(x+.04+.035*sin(i*pi/8),y,z+.046+.031*cos(i*pi/8)) for i in range(9)],.007,5)


def bookshelf(m,x,y,width,levels,bar=False):
    b=m.box
    b('Madeira',x,y+.178,levels*.192,width,.042,.384*levels)
    for side in (-1,1):
        b('PortaCedro',x+side*width*.5,y,levels*.192,.044,.418,.384*levels+.045)
    for k in range(levels+1):
        b('PortaCedro',x,y,.384*k,width,.402,.041)
    r=m.rng
    for row in range(levels):
        low=.021+.384*row
        px=x-width*.5+.038
        if bar:
            while px < x+width*.5-.093:
                height=r.uniform(.19,.294)
                mat=r.choice(('Parabrisa','Bot_Mata','Cromo','Lanterna','Indigo'))
                m.profile(mat,px,y-.04,low,[(0,.044),(.019,.049),(.166,.049),
                          (height-.066,.043),(height-.028,.021),(height,.02)],8)
                m.profile('Ouro',px,y-.04,low,[(height,.022),(height+.019,.023)],8)
                b('Marca',px,y-.089,low+.094,.056,.009,.061)
                px+=r.uniform(.112,.21)
        else:
            while px < x+width*.5-.093:
                width_book=r.uniform(.032,.088)
                height=r.uniform(.158,.318)
                mat=r.choice(('CaixaVerde','PortaAzul','Cinta','Marca','Barro','Madeira','Indigo'))
                b(mat,px+width_book*.5,y-.037,low+height/2,width_book,.221,height)
                b('Ouro',px+width_book*.5,y-.152,low+height*.81,width_book*.96,.007,.009)
                b('Marca',px+width_book*.5,y-.151,low+height*.22,width_book*.5,.009,.021)
                px+=width_book+.004
    m.obstacle(x,y,width+.046,.43)


def framed_print(m,x,y,z,w,h,variant):
    """A series of coastal landscapes built from inlaid wooden silhouettes."""
    b=m.box
    b('PortaCedro',x,y,z,w,.041,h)
    b('Ouro',x,y-.022,z,w-.046,.012,h-.046)
    b('Cal',x,y-.033,z,w-.069,.015,h-.069)
    sky,sun=(('Azul','Ocre'),('Ocre','Marca'),('Indigo','Cal'))[variant%3]
    b(sky,x,y-.047,z,w-.131,.013,h-.128)
    px=x+w*(.217 if variant%2==0 else -.224)
    m.rod(sun,(px,y-.055,z+h*.222),(px,y-.062,z+h*.222),h*.105,24)
    def inlay(mat,layer,points):
        m.prism(mat,[(x+a*w,z+b*h) for a,b in points],y-.064-layer*.006,.005)
    if variant%2==0:
        for i,mat in enumerate(('Indigo' if sky!='Indigo' else 'Barro','Limo','Madeira')):
            ridge=[(t,a-.127*i) for t,a in
                   ((-.404,.012),(-.201,.21),(-.047,.038),(.14,.151),(.284,.02),(.404,.081))]
            ridge+=[(.404,-.347),(-.404,-.347)]
            inlay(mat,i,list(reversed(ridge)))
    else:
        inlay('PortaAzul',0,[(-.404,-.347),(.404,-.347),(.404,-.082),(-.404,-.082)])
        inlay('Madeira',1,[(-.154,-.223),(.188,-.223),(.253,-.137),(-.206,-.137)])
        inlay('Marca',2,[(.042,-.114),(.211,-.114),(.042,.294)])
        inlay('Barro' if sky!='Indigo' else 'Ocre',2,
              [(-.166,-.114),(.018,-.114),(.018,.187)])
        for i in range(6):
            px=x+(-.349+.126*i)*w
            b('Azul',px,y-.073,z-h*(.25+.025*sin(2*i)),w*.087,.005,.009)


def console(m,x,y,w):
    b=m.box
    b('PortaCedro',x,y,.466,w,.551,.809)
    b('Madeira',x,y,.092,w+.022,.579,.112)
    b('PortaCedro',x,y,.888,w+.072,.604,.075)
    for k in range(3):
        a=x+(k-1)*w/3
        joinery.raised(m,'Madeira',a,.49,w/3-.034,.686,[(0,.268-y),(.016,.288-y),(.033,.289-y)])
        b('PortaCedro',a,y-.294,.479,w/3-.092,.611*.05,.611)
        m.rod('Ouro',(a,y-.305,.659),(a,y-.341,.659),.024,10)
    m.obstacle(x,y,w+.074,.626)


def seating(m,x,y,wood):
    """A café table with pedestal, folding chairs and individual place settings."""
    b=m.box
    m.obstacle(x,y,.996,2.045)
    m.profile('Ferro',x,y,0,[(0,.278),(.044,.241),(.141,.079),(.655,.052),(.721,.232)])
    m.profile(wood,x,y,0,[(.721,.415),(.736,.444),(.786,.445),(.795,.439)],24)
    m.profile('Ouro',x,y,.738,[(0,.448),(.009,.448)],24)
    for side in (-1,1):
        v=y+side*.732
        b(wood,x,v,.467,.452,.423,.046)
        for s in (-1,1):
            u=x+.197*s
            m.rod('Ferro',(u,v+.224,.011),(u,v-.197,.451),.022,7)
            m.rod('Ferro',(u,v-.224,.011),(u,v+.197,.451),.022,7)
            m.rod('Ferro',(u,v+side*.178,.397),(u,v+side*.239,.983),.021,7)
        for level in range(3):
            b(wood,x,v+side*(.203+level*.015),.733+.101*level,.437,.034,.078)
        m.profile('Cal',x,y+.264*side,.795,[(0,.08),(.012,.089)])
        mug(m,x,y+.264*side,.809,'Indigo')
    m.profile('Ocre',x,y,.795,[(0,.056),(.073,.068),(.115,.027),(.156,.031)])
    m.clump(x,y,.934,.113,6,True)


def room(m,center):
    m.frame(center,6)
    b=m.box
    cafe=center<0
    wood='PortaAzul' if cafe else 'PortaCedro'
    # Plank flooring and a bordered runner between the tables.
    m.ground(-2.862,2.86,.143,7.86,'Madeira',.354,.007)
    for row in range(28):
        x=(row-13.5)*.203
        prev=.153
        while prev<7.83:
            end=min(7.842,prev+m.rng.uniform(1.17,2.43))
            b('PortaCedro',x,(end+prev)/2,.007,.201,end-prev-.004,.014)
            prev=end
    weave='Indigo' if cafe else 'Barro'
    for dz,mat,width,length in ((.016,weave,1.699,4.113),(.019,'Marca',1.617,4.038),
                                 (.022,'JutaGasta',1.544,3.973),(.025,weave,1.391,3.813)):
        b(mat,0,3.856,dz,width,length,.002)
    for i in range(6):
        for j in (-1,0,1):
            px=j*.419
            py=2.346+i*.59
            for height,radius,mat in ((.028,.172,'Marca'),(.03,.132,'Barro'),(.032,.074,'Limo')):
                m.emit(mat,[(px+radius*cos(k*pi/2),py+1.46*radius*sin(k*pi/2),height)
                            for k in range(4)],[(0,1,2,3)])
    # Exposed rafters. Two pendant lights on separate cords.
    b('Cal',0,4,3.636,5.871,7.94,.127)
    for i in range(8):
        b('Madeira',0,.463+i,3.492,5.846,.151,.194)
    for y in (2.463,5.463):
        m.lantern(0,y,3.39,.601)
    for side in (-1,1):
        b('Madeira',side*2.806,4,.134,.092,7.77,.251)
        b('Cal',side*2.814,4,2.935,.084,7.77,.181)
        b(wood,side*2.803,4,1.084,.092,7.77,.066)
        for k in range(14):
            b(wood,side*2.812,.462+k*.546,.599,.072,.539,.857)
        b('Madeira',side*1.853,.183,.131,1.951,.127,.233)
        # Decorative fanlights face the court. The brass grills make them visibly closed.
        b('Indigo',side*1.921,.197,1.913,1.197,.08,1.598)
        b('Parabrisa',side*1.921,.244,1.919,1.069,.026,1.477)
        for k in range(5):
            b('Ouro',side*1.921-.513+.256*k,.282,1.919,.023,.061,1.515)
        for k in range(4):
            b('Ouro',side*1.921,.281,1.181+k*.49,1.096,.063,.023)
        b('Cal',side*1.921,.288,1.129,1.247,.298,.083)
    b('Madeira',0,7.795,.131,5.723,.082,.221)
    # A pair of furnishings at the back keeps both targets unobstructed at y=11.
    for s in (-1,1):
        bookshelf(m,s*1.826,7.592,1.65,5,cafe)
    console(m,0,7.499,1.864)
    framed_print(m,0,7.821,1.971,1.716,1.213,0 if cafe else 5)
    m.pot(-.607,7.46,.932,.92)
    if cafe:
        # Coffee machine, brass boiler, rotary tap and a short stack of saucers.
        m.profile('Ouro',.289,7.522,.93,[(0,.144),(.306,.144),(.377,.079),(.409,.011)],16)
        b('Cinta',.289,7.356,1.203,.459,.212,.098)
        for dx in (-1,1):
            m.rod('Cromo',(.289+dx*.151,7.338,1.18),(.289+dx*.151,7.338,1.078),.014,8)
            mug(m,.289+dx*.151,7.369,.932)
    else:
        for i in range(6):
            b(('Barro','PortaAzul','Cal')[i%3],.468+.019*sin(i),7.439,.954+i*.042,.357,.248,.042)
        mug(m,-.148,7.337,.934)
    for side in (-1,1):
        m.frame(center+side*2.817,10,-side)
        # Local +Y follows the wall away from the room centre.
        for idx,delta in enumerate((-1.734,1.214)):
            framed_print(m,delta,-.061,2.167,1.376,.961,side+2+idx+(0 if cafe else 1))
        m.sconce(-.217,2.56)
    m.frame(center,6)
    seating(m,2.109,2.044,wood)
    seating(m,-2.087,4.791,wood)
    m.frame(center-2.781,8.466,1)
    console(m,0,-.331,1.559)
    m.pot(-.455,-.325,.936,.92)
    mug(m,.296,-.387,.936)
    m.frame(center+2.765,11.4,-1)
    console(m,0,-.323,1.346)
    m.profile('Ouro',0,-.311,.932,[(0,.12),(.041,.123),(.067,.028),(.378,.033)],12)
    m.profile('Luz',0,-.311,1.271,[(0,.193),(.19,.113)],15)
    m.frame(0,0)


def house_front(m,c):
    mat='Azul' if c<0 else 'Ocre'
    trim='Cal'
    b=m.box
    m.frame(c,6)
    # Thick returns and lintel around a true aperture. No geometry across the swing.
    for s in (-1,1):
        b(mat,s*1.905,.001,1.794,2.182,.308,3.588)
        m.obstacle(s*1.905,.001,2.182,.308)
        b('Pedra',s*1.936,-.184,.138,2.092,.094,.276)
        b('Cal',s*.889,-.018,1.305,.157,.446,2.61)
        b('PortaCedro',s*.828,.031,1.299,.05,.313,2.598)
        for z in (.132,2.498):
            b(trim,s*.913,-.188,z,.202,.153,.169)
        b('Cal',s*2.867,-.139,1.878,.247,.129,3.756)
        m.oy-=.159
        m.opening(s*1.921,1.073,1.047,1.411,False,'Cal','Indigo' if c<0 else 'Madeira',False,True)
        m.chips(s*2.385,.397,1.76,4)
        m.oy+=.159
    b(mat,0,0,3.089,1.661,.308,1.058)
    b('PortaCedro',0,-.16,2.621,1.972,.188,.125)
    b('Cal',0,-.195,2.737,2.196,.274,.119)
    m.oy-=.177
    m.sconce(-1.145,2.592)
    m.oy+=.177
    b('Madeira',1.094,-.288,1.694,.137,.278,.278)
    m.plaque('A' if c<0 else 'B',1.094,-.445,1.694,.224,.318)
    for k in (-1,1):
        b('Madeira',k*2.68,-.249,1.807,.067,.084,3.69)
    b('Cal',0,-.061,3.452,6.016,.393,.147)
    b('Pedra',0,-.116,3.327,6.016,.271,.072)
    front=-1.474 if c<0 else -1.304
    height=3.133 if c<0 else 2.653
    for side in (-1,1):
        m.rod('Ferro',(side*.457,front+.082,height+.31),
              (side*.457,front+.014,height+.089),.015,7)
    m.plaque('CAFÉ' if c<0 else 'LIVROS',0,front,height,1.322,.351,'Indigo','Marca')
    if c<0:
        b('Azul',0,4.016,5.081,5.984,8.321,3.051)
        m.oy-=.153
        for i in (-1,0,1):
            m.opening(i*1.862,3.709 if not i else 4.302,1.052,2.167 if not i else 1.406,
                      not i,'Cal','Indigo',False,True)
        m.balcony(0,3.613,3.065,True)
        m.oy+=.153
        b('Cal',0,-.115,6.362,6.083,.249,.145)
        m.roof(0,4.001,5.684,8.115,6.509,.344,True)
    else:
        m.roof(0,4.003,5.639,8.097,3.63,.38,True)
        b('Barro',2.189,1.827,4.842,.639,.631,1.513)
        b('Telha',2.189,1.827,4.477,.769,.762,.12,slope=.38)
        for k in range(4):
            b('Telha',2.189,1.827,4.673+.24*k,.657,.656,.035)
        b('Pedra',2.189,1.827,5.657,.744,.786,.163)
        # Awning bands are separate pieces of bleached canvas.
        for i in range(13):
            x=(i-6)*.376
            fabric='JutaClara' if i%2 else 'Barro'
            b(fabric,x,-.726,2.962,.376,1.027,.046,slope=.517)
            b(fabric,x,-1.241,2.607,.376,.041,.203)
            m.rod(fabric,(x,-1.266,2.513),(x,-1.242,2.513),.183,14)
        for s in (-1,1):
            m.rod('Ferro',(s*2.299,-.177,2.246),(s*2.299,-1.203,2.653),.028)
    m.frame(0,0)


def urban(m):
    """Two contiguous training houses facing an enclosed pedestrian courtyard."""
    b=m.box
    m.paved(-7.15,7.15,-2.5,6.15)
    m.ground(-14,14,6.143,20)
    m.ground(-7.15,7.15,-6,-2.495,z=-.004)
    for x in (-5.989,0,5.989):
        b('Cal',x,10,1.817,.304,8.174,3.638)
        m.obstacle(x,10,.304,8.174)
    b('Reparo',0,14,1.825,12.3,.309,3.66)
    m.obstacle(0,14,12.3,.309)
    for side in (-1,1):
        house_front(m,side*3)
        room(m,side*3)
        # Courtyard planters framing the entries and small garden behind stucco walls.
        for y,w in ((-.106,2.23),(3.701,2.981)):
            x=side*6.096
            b('Reparo',x,y,.246,.971,w,.493)
            b('Pedra',x,y,.512,1.087,w+.091,.065)
            b('Limo',x,y,.563,.946,w-.067,.051)
            m.obstacle(x,y,1.082,w+.096)
            for i in range(12):
                m.clump(x+m.rng.uniform(-.25,.25),y+m.rng.uniform(-.44,.44)*w,.573,
                        m.rng.uniform(.216,.576),11,True)
        m.palm(side*6.591,2.868,6.12,.977)
        m.shade_tree(side*7.88,5.09,6.417)
        m.shade_tree(side*8.16,-.496,5.19)
        m.palm(side*7.747,11.833,7.166)
        b('Pedra',side*6.381,6.08,1.52,1.18,.299,3.089)
        m.obstacle(side*6.381,6.08,1.18,.299)
        b('Ocre' if side<0 else 'Azul',side*7.149,5.804,1.653,.619,16.742,3.308)
        b('Pedra',side*7.141,5.807,3.292,.729,16.784,.161)
        for k in range(5):
            b('Cal',side*6.88,-1.92+1.767*k,1.572,.161,.238,3.191)
        # A narrow bed under the shutters leaves a clear direct path to the door.
        for slot in (1.143,4.737):
            x=side*slot
            b('Madeira',x,5.42,.167,1.094,.434,.324)
            b('PortaCedro',x,5.188,.192,1.134,.063,.228)
            b('Limo',x,5.416,.342,1.062,.428,.052)
            m.obstacle(x,5.42,1.138,.529)
            for i in range(7):
                m.clump(x+m.rng.uniform(-.47,.47),5.423,.366,m.rng.uniform(.217,.407),8,i%2==0)
        m.palm(side*4.91,-3.62,7.718,.94)
    # The old court gate now opens directly onto the central avenue.
    m.frame(0,-2.371)
    m.c=-1
    for sign in (-1,1):
        x=sign*5.253
        b('Cal',x,.043,1.653,4.299,.453,3.326)
        b('Pedra',x,-.159,.233,4.299,.221,.462)
        m.opening(x,1.044,1.357,1.589,False,'Cal','Indigo',True)
        m.sconce(sign*3.62,2.312)
    b('Ocre',0,-.189,3.253,14.52,.327,.18)
    b('Cal',0,.043,3.007,6.23,.453,.608)
    m.plaque('PRAÇA',0,-.215,2.961,1.672,.403)
    m.frame(0,0)
    for k in range(3):
        m.curve('Ferro',[(x,3.131+k*.269,5.938+.042*(x+2)**2+.174*k)
                         for x in [i*.625-7.5 for i in range(25)]],.012,4)
