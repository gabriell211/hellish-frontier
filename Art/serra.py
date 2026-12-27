"""Original scene dressing for the training route. Axes in metres, +Y forward."""
from math import sin, cos, tau, pi, exp
from random import Random
from mathutils import Vector
from village import Mason

# All RGB tuples below are linear-light multipliers.
import supply

PALETTE = {
    **supply.FINISHES,
    'Jade': ((.054,.197,.094),'Mineral',.65), 'Oliva': ((.247,.351,.067),'Mineral',.7),
    'Carmim': ((.684,.018,.163),'Folha',1), 'Petala': ((1,.124,.336),'Folha',1),
    'Vista': ((1,1,1),'',1), 'Reparo': ((.57,.472,.323),'Reboco',2.08),
    'Coqueiro': ((.229,.182,.141),'Coqueiro',.77), 'Casca': ((.172,.124,.089),'Casca',.77), 'Barro': ((.424,.167,.08),'Tijolo',.52), 'Limo': ((.111,.156,.064),'Mineral',.22),
    'Azul': ((.177,.57,.553),'Reboco',4.31), 'Cal': ((.958,.917,.853),'Reboco',4.86),
    'Ocre': ((.932,.531,.198),'Reboco',4.72), 'Pedra': ((.38,.36,.30),'Cantaria',1.27),
    'Madeira': ((.22,.104,.049),'Tabua',1.2), 'Telha': ((.60,.173,.068),'Mineral',1),
    'Indigo': ((.032,.093,.161),'Tabua',1.4), 'Ferro': ((.08,.084,.086),'Liga',.9,.65,.55),
    'Vidro': ((.021,.036,.041),'Liga',.9,.32,.19), 'Ouro': ((.81,.535,.128),'Liga',.5,.71,.34),
    'Luz': ((1,.61,.20),'',1,0,.42,1.34), 'Rua': ((.48,.46,.418),'Laje',3.3),
    'Mata': ((.032,.134,.056),'Mineral',5), 'Verde': ((.159,.321,.041),'Mineral',1.7),
    'Lima': ((.385,.53,.084),'Mineral',2.1), 'Flor': ((.92,.039,.23),'Folha',1),
    'Musgo': ((.078,.214,.063),'Mineral',4.8), 'Serra': ((.17,.214,.203),'Mineral',13),
    'Areia': ((.465,.372,.222),'Trama',.4), 'Caixote': ((.202,.226,.11),'Tabua',1.2),
    'Alvo': ((.973,.146,.025),'Liga',.456,.1,.51,.124), 'Giz': ((1,.92,.68),'Liga',.52,.08,.57,.052)
}

PLATES = [(-2.81,6.25,1.28),(2.93,10,1.66),(-.84,15.92,1.48),(3.85,20.75,3.81),
          (-3.52,25.71,2.07),(.6,32.92,1.65)]
CRATES = [(2.72,6.02,1),(-1.05,11.25,1),(-1.97,11.23,2),(2.04,16.96,1),
          (2.99,16.94,2),(-3.7,23,1),(-2.8,23,1),(2.68,29.46,1), (3.53,29.46,2)]
BAGS = [(.3,11.47),(-2.42,18.83),(.34,26.8),(-1.73,-4.9),(1.7,-4.9)]
TWO_SIDED = {'Jade','Oliva','Carmim','Petala','Mata','Verde','Lima','Flor','Musgo','FolhaVaso'}


BLADE_UV = {}
for tone in ('Jade','Oliva','Mata','Verde','Lima','Musgo','Ocre','Telha'):
    PALETTE['Bot_'+tone]=(PALETTE[tone][0],'Folha',1)
    TWO_SIDED.add('Bot_'+tone)

def training():
    m=Mason()
    m.box('Rua',0,15,-.126,35,65,.25)
    # A backing wall with an old gate at the south end.
    m.box('Pedra',0,-6.7,1.35,22,.69,2.8)
    m.box('Cal',0,-6.7,2.8,22,.79,.16)
    for k in (-1,1):
        m.box('Indigo',k*1.29,-6.29,1.44,2.56,.12,2.88)
        for i in range(13):
            m.box('Madeira',k*(.095+i*.199),-6.21,1.44,.028,.039,2.85)
        for h in (.28,1.12,2.5):
            m.box('Ferro',k*1.32,-6.18,h,2.54,.05,.11)
    import gate
    gate.details(m)
    for serial,(x,y,count) in enumerate(CRATES):
        for row in range(count):
            supply.crate(m,x,y,row,serial+row)
    for cx,cy in BAGS:
        for row in range(4):
            count = 4-row%2
            for i in range(count):
                x = cx+(i-1.5+.5*(row%2))*.585
                y = cy+m.rng.uniform(-.032,.032)
                edge = -1 if i==0 else 1 if i==count-1 else 0
                supply.sandbag(m,x,y,row,edge)
    m.finish()
    import bpy
    for obj in bpy.context.collection.objects:
        if obj.name.startswith('Vila_Juta'):
            for polygon in obj.data.polygons:
                polygon.use_smooth = True
            obj.data.update()

def stands():
    m=Mason()
    for x,y,z in PLATES:
        m.box('Ferro',x,y+.064,z/2,.057,.07,z)
        m.box('Ferro',x,y+.064,.056,.41,.406,.11)
        m.box('Ocre',x,y+.064,z-.338,.065,.083,.10)
    m.finish()


def plate():
    m=Mason()
    # Old enamel plates, dimples from prior runs and exposed steel fasteners.
    for k in range(53):
        a=m.rng.random()*tau
        t=m.rng.uniform(.022,.294)
        x,z=t*cos(a),t*sin(a)
        y=-.036-.003*sum(t<r for r in [.256,.184,.111,.077])
        rad=m.rng.uniform(.0015,.007)
        m.rod('Pedra',(x,y,z),(x,y-.001,z),rad,7)
        m.rod('Ferro',(x,y-.001,z),(x,y-.002,z),rad*.68,7)
    for k in range(4):
        a=k*tau/4+.764
        x,z=.283*cos(a),.283*sin(a)
        m.rod('Ferro',(x,-.032,z),(x,-.045,z),.011,6)
    for radius,dy,mat in [(.333,0,'Ferro'),(.311,-.019,'Alvo'),(.256,-.022,'Giz'),
                          (.184,-.025,'Alvo'),(.111,-.028,'Ferro'),(.077,-.031,'Alvo')]:
        m.rod(mat,(0,.015,0),(0,dy-.017,0),radius,40)
    m.finish()


def garden():
    """Atlantic forest vegetation. All positions and distances are in metres."""
    m = Mason()
    r = Random(7841)
    rand, choose = r.uniform, r.choice
    up = Vector((0, 0, 1))
    shade = ('Mata','Jade','Musgo','Musgo','Mata','Verde')
    sun = ('Musgo','Oliva','Jade','Verde','Verde','Lima')
    warm = ('Carmim','Carmim','Flor','Flor','Petala')

    BLADE_UV.clear()
    def axes(a):
        u = Vector((cos(a), sin(a), 0))
        return u, Vector((-u.y, u.x, 0))

    # Keep the overall placement of foliage independent of fine edge details.
    shapes = Random(67821)
    vary = shapes.uniform

    def lamina(p, lengthwise, lateral, normal, bow, width, mat, sections, heart, bract):
        """A swept, asymmetrically cupped leaf blade sharing a midrib UV."""
        pts, uv, faces = [p], [(.5,.007)], []
        peak = vary(.07,.17) if heart else vary(-.09,.07)
        curl = vary(-.13,.12)
        twist = vary(-.34,.38)
        ridge = vary(.11,.29) if not bract else vary(-.42,-.16)
        phase = vary(0,tau)
        for i,t in enumerate(sections):
            # Rounded shoulders and an extended, slightly rolled drip tip.
            s = sin(t*pi)
            span = (s**(.58 if heart else .79))*(1+peak*cos(t*pi)*2)
            if heart and not bract:
                span *= 1-.31*t**3
            mid = p + lengthwise*t + bow*t*t + normal*(curl*width*t**5)
            across = lateral + normal*(twist*(t-.27))
            half = width*span
            corrugation = .059 if bract else .029
            for sign in (-1,0,1):
                w = half*sign*(1+.066*sin(phase+sign*t*pi))
                ripple = corrugation*sin(phase+sign+15*t)
                height = half*(ridge if not sign else ripple)
                pts.append(mid+across*w+normal*height)
                uv.append((.5+sign*.487,t))
            a = 1+i*3
            if not i:
                faces.extend(((0,1,2),(0,2,3)))
            else:
                faces.extend(((a-3,a,a+1,a-2),(a-2,a+1,a+2,a-1)))
        last = len(pts)
        pts.append(p+lengthwise+bow+normal*(curl*width))
        uv.append((.5,.993))
        faces.extend(((last-3,last,last-2),(last-2,last,last-1)))
        BLADE_UV.setdefault(mat,[]).extend(uv)
        m.emit(mat,pts,faces)

    def spray(p, angle, length, width, rise, fall, mat, heart=False):
        u,v = axes(angle)
        bend = rand(-.31,.31)
        tilt = rand(-.58,.58)
        forward = u + up*rise
        across = v + up*(tilt-.23)
        normal = (u+up*(rise-fall)).cross(across).normalized()
        near = heart and p.y < 10 and p.z < 4.65
        if near:
            sections = (.053,.119,.238,.398,.565,.727,.86,.938)
        elif heart or length>.24:
            sections = (.095,.26,.47,.692,.874)
        else:
            sections = (.145,.373,.646,.853)
        lamina(p, forward*length, across, normal, (v*bend-up*fall)*length, width,
               'Bot_'+mat, sections, heart, False)

    def blade(p, span, across, arch, drop, curl, col, steps):
        # Slender, tapering pinnate leaf: contiguous ribbon sections with
        # progressive down-bend and a slight twist along the blade.
        pts, faces = [], []
        for i in range(steps+1):
            t = i/steps
            mid = p + t*span + up*(arch*t - drop*t*t) + curl*(t*t*t)
            wide = across * ((.69+.36*sin(pi*t))*(1-t**4)*.97 + .02)
            pts.extend((mid-wide,mid+wide))
            if i:
                k = 2*i
                faces.append((k-2,k,k+1,k-1))
        col='Bot_'+col
        BLADE_UV.setdefault(col,[]).extend((x,.007+.986*i/steps) for i in range(steps+1) for x in (.01,.99))
        m.emit(col,pts,faces)

    def palm(x,y,h,lean,rotation,spread=1):
        def trunk(t):
            return Vector((x + lean*t*t, y + .63*sin(2.1*t), h*t))
        # Annular ridges replace the light bands at the end of each segment.
        # Share all the rings along a trunk to keep normal interpolation continuous.
        pts, faces = [], []
        n=15
        rings=round(h/.19)
        for i in range(rings+1):
            t=i/rings
            for delta,fade in ((0,1.066),(.12,1.01),(.81,.97)):
                if i==rings and delta:continue
                z=t+delta/rings
                w=(.135*(1-.32*z)+.087*exp(-z*10)) * fade
                start=len(pts)
                for j in range(n):
                    a=tau*j/n
                    u,_=axes(a)
                    pts.append(trunk(z)+u*(w*(1+.026*sin(a*5+z*14)))+
                               up*(.01*sin(2*a+z*13)+.006*sin(5*a-z*41)))
                    if start:
                        b,c=start+j,start+(j+1)%n
                        faces.append((b-n,c-n,c,b))
        m.emit('Coqueiro',pts,faces)
        crown = trunk(1)
        for i in range(9):
            u, _ = axes(i*2.4)
            m.rod(choose(('Madeira','Musgo')),crown-.22*up,crown+.19*u+.16*up,.081,6,.034)
        for i in range(17):
            a = i*2.39996 + rotation + rand(-.19,.19)
            u,v = axes(a)
            f = (i+.5)/17
            # Low, long, drooping old fronds and upright young spears.
            reach = spread * rand(3.22,4.4) * (1-.48*f**3)
            lift = rand(1.31,2.07) + f*3.97
            sag = rand(3.52,4.18) - f*1.55
            wind = rand(-.67,.67)
            def stem(t):
                return crown + u*reach*t + v*(wind*t*t) + up*(lift*t-sag*t*t)*spread
            col = choose(shade if i<9 else sun[:-1])
            m.curve(col,[stem(j/20) for j in range(21)],.021*spread,4)
            n = 32 if y<21 else 26
            for j in range(n):
                t = .069 + .915*j/n
                for sign in (-1,1):
                    a = t + rand(-.008,.008)
                    scale = (.45 + .55*sin(a*pi)**.48) * spread * rand(.87,1.16)
                    sweep = .134+.56*a + rand(-.064,.084)
                    ridge = (.31+.56*a)*.64*(lift-2*sag*a)/reach
                    cross = (v*sign*(.84-.5*a)+u*sweep)*scale
                    width = (.034+.016*sin(a*pi))*spread
                    rib = (u*(.96-.28*a)-v*sign*sweep+up*(.19+ridge+rand(-.23,.19)))*width
                    blade(stem(a),cross,rib,(.34+ridge)*scale,
                          rand(.66,1.09)*scale,v*sign*(-.19*scale),
                          col if r.random()<.82 else choose(shade if i<8 else sun),5 if y<21 else 4)
        for i in range(8):
            u,_ = axes(i*2.4)
            p = crown + u*rand(.18,.37) + up*rand(-.19,.09)
            m.rod(choose(('Ocre','Oliva','Madeira')),p,p+.18*up,.092,7,.061)

    # Keep the skyline of the church and bell tower readable from the gate.
    for data in [(5.58,9.81,6.26,.66,1.3,1.04),(-5.16,15.9,8.81,-.77,2.3,1.05),
                 (-4.68,24.34,8.14,-2.85,2.62,.92),(5.67,32.2,9.82,3.26,.2,.91),
                 (-5.99,.38,9.13,.5,1.92,1),(4.34,-5.13,7.32,.49,1.2,.97),
                 (-8.43,36.1,10.38,-.83,.42,.91),(11.4,36.4,12.72,1.36,2.5,.95)]:
        palm(*data)

    # Leave the blue balcony clear. The lower palm frames the road beyond it.
    palm(-4.55,9.2,6.7,-.48,1.19,.98)

    # Flowering bougainvillea follows the front edge of each roof or balcony.
    # Long woody vines carry short offshoots and clusters of red bracts.
    def bloom_spray(top, facing, phase, near):
        # The tiny ivory florets are surrounded by three papery colored bracts.
        # Each cluster has its own growing direction and degree of opening.
        for k in range(3):
            angle = phase + k*2.0944 + vary(-.24,.24)
            scale = vary(.68,1.11)
            d = axes(angle)[0]
            axis = (Vector((facing,vary(-.7,.7),vary(-.54,.91))) + .76*d).normalized()
            side = axis.cross(up).normalized()
            vertical = axis.cross(side)
            o = top + d*(.045*scale) + axis*vary(.015,.034)
            m.rod('Musgo',top,o,.0028,3,.0015)
            for j in range(3):
                a = j*2.0944 + angle + vary(-.29,.29)
                u = side*cos(a)+vertical*sin(a)
                v = vertical*cos(a)-side*sin(a)
                size = vary(.052,.083)*scale
                lengthwise = (axis*vary(.72,1.34) + u*vary(.35,.79))*size
                bow = (u*.39 + v*vary(-.29,.27) - axis*vary(.31,.78))*size
                section = (.092,.238,.44,.646,.81,.926) if near else (.16,.39,.65,.85)
                mat = shapes.choice(warm)
                lamina(o,lengthwise,v,(u-axis).normalized(),bow,size*vary(.38,.53),
                       mat,section,True,True)

            # The thin flared tube and rippled throat are modelled, not a billboard.
            tip = o+axis*(.041*scale)
            m.rod('Cal',o,tip,.0019*scale,4,.0031*scale)
            pts = [tip]
            for j in range(10):
                a = j*tau/10
                dist = (.009 if j%2 else .0054)*scale
                pts.append(tip+(side*cos(a)+vertical*sin(a))*dist+axis*(dist*.37))
            m.emit('Cal',pts,[(0,j+1,(j+1)%10+1) for j in range(10)])

    def vine(x,y,span,h,depth,count,bloom):
        facing=1 if x<0 else -1
        for i in range(count):
            y0 = y+rand(-.5,.5)*span
            x0 = x+rand(-.17,.13)
            phase = rand(0,tau)
            size = depth*(.52+.48*cos((y0-y)*2.3)**2)*rand(.32,1.21)
            z0 = h+rand(-.17,.13)
            n = max(4,int(size/.146))
            path = [Vector((x0+.077*sin(phase+.695*j),
                            y0+.134*sin(phase+.49*j),z0-size*j/n)) for j in range(n+1)]
            m.curve('Madeira',path,.009,4)
            for j,pt in enumerate(path):
                for sign in (-1,1):
                    a=rand(.52,1.68)*sign + (pi if x>0 else 0)
                    spray(pt,a,rand(.125,.267),rand(.048,.095),
                          rand(.27,1.1),rand(.57,1.33),choose(shade),True)
                if bloom and (j==n or r.random()<.27):
                    top = pt+Vector((.17*facing,rand(-.09,.09),rand(-.025,.088)))
                    m.rod('Musgo',pt,top,.005,4,.002)
                    bloom_spray(top,facing,phase,y<10)
    vine(5.17,6.05,6.28,4.12,3.24,52,True)
    vine(-3.96,6.22,3.52,3.95,2.29,24,False)
    vine(-4.96,2.89,2.76,3.38,2.9,14,False)
    vine(-4.67,19.41,3,4.11,2.96,23,True)
    vine(4.06,24.61,2.31,4.0,2.93,17,True)
    vine(5.27,14.95,3.21,3.41,1.88,11,False)

    def fern(p, scale):
        for i in range(7):
            u,v = axes(i*2.4+rand(-.32,.32))
            reach=rand(.56,1.04)*scale
            lift=rand(.93,1.91)*scale
            sag = lift*rand(.6,.88)
            def stem(t):
                return p+u*reach*t+up*(lift*t-sag*t*t)
            col=choose(sun)
            m.curve(col,[stem(j/9) for j in range(10)],.005*scale,3)
            for j in range(12):
                t=.19+j*.065
                for s in (1,-1):
                    size = scale*(.39+.61*sin(t*pi)**.63)
                    blade(stem(t+.014*s),(u*.098+s*v*.131)*size,u*size*.023,
                          .054*size,.101*size,u*.029*size,col,2)

    for x,y,factor in [(-3.85,4.81,.94),(-4.48,6.87,.81),(-4.24,8.17,1.34),
                       (4.48,2.86,1.12),(4.74,7.72,1.33),(4.7,9.45,1.15),
                       (-4.26,14.46,.88),(-4.66,16.77,1.23),(4.32,18.7,1.22),
                       (-4.63,23.98,1.43),(4.77,29.4,1.16),(-4.31,1.72,.77)]:
        fern(Vector((x,y,.026)),factor)

    # Foliage rosettes and grasses follow irregular patches of moist soil.
    for i in range(237):
        side = choose((-1,1))
        x = side*rand(3.85,5.19)
        y = rand(-4.21,34)
        if side>0 and 3.8<y<7.14 or side<0 and 8.43<y<13.22:
            continue
        p = Vector((x,y,.016))
        height = rand(.189,.47) if i%4 else rand(.62,1.41)
        for k in range(11):
            angle = k*2.39996 + rand(-.26,.26)
            col = choose(shade if k<7 else sun)
            length = rand(.35,.74)*height
            spray(p,angle,length*(1-.043*k),length*.216,
                  rand(1.04,1.71)+k*.14,rand(.61,1.17),col)
        for k in range(9):
            u,v = axes(k*2.39996)
            stem = p+u*rand(.13,.34)
            blade(stem,u*rand(.095,.27),v*rand(.011,.027),
                  rand(.27,.62),.23,v*rand(-.11,.11),choose(sun),3)

    # Scattered fallen leaves at the base of the camera and in the road.
    for i in range(230):
        spray(Vector((rand(-4,4),rand(-2,32),.012)),rand(0,tau),rand(.081,.195),
              .039,.115,.103,choose(('Ocre','Oliva','Musgo','Telha')))
    # Wind carries colored bracts away from the four flowering eaves.
    for x,y in ((5.17,6.05),(-4.67,19.41),(4.06,24.61),(4.86,4.1)):
        for i in range(41):
            xx=x*.86-rand(0,1)**2*x
            yy=y+rand(-2.57,2.57)
            u,v=axes(rand(0,tau))
            p=Vector((xx,yy,.007))
            length=rand(.031,.074)
            lamina(p,u*length,v,up,up*rand(.002,.009),length*.39,
                   choose(warm),(.16,.33,.65,.87),True,True)
    m.finish()


def ridges():
    m=Mason()
    def pos(a,b):
        return (175*sin(a)*cos(b),175*cos(a)*cos(b),175*sin(b))
    for i in range(128):
        a=-pi+i*tau/128
        b=a+tau/128
        for j in range(-3,16):
            c,d=pi*j/32,pi*(j+1)/32
            if j==15:
                m.emit('Vista',[pos(a,c),pos(b,c),(0,0,175)],[(0,1,2)])
            else:
                m.emit('Vista',[pos(a,c),pos(b,c),pos(b,d),pos(a,d)],[(0,1,2,3)])
    m.finish()
