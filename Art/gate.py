"""South entrance of Serra do Sino. Uses Mason's existing material palette."""
from math import cos, sin, tau, pi
from random import Random
from joinery import hinge, knocker, raised, stud


def details(m):
    # Street-facing local frame, with positive depth running south of the gate.
    # Restore the random stream so the same stores can be rebuilt independently.
    state = m.rng.getstate()
    m.frame(0, -6.32)
    m.c = -1
    box, rod = m.box, m.rod
    m.roof(0, .31, 6.66, 1.12, 3.77, .43)
    box('Madeira',0,.17,3.39,6.6,.45,.205)
    box('Cal',0,.235,3.08,5.6,.76,.423)
    box('Pedra',0,-.138,2.925,5.68,.128,.118)
    box('Ocre',0,-.151,3.27,5.67,.072,.061)
    # A small framed blue-and-ochre ceramic rosette in the lintel.
    box('Indigo',0,-.168,3.11,.832,.062,.226)
    for k in (-2,-1,0,1,2):
        x = k*.155
        m.prism('Cal',[(x-.072,3.11),(x,3.026),(x+.072,3.11),(x,3.194)],-.203,.011)
        rod('Ocre',(x,-.201,3.11),(x,-.209,3.11),.037,8)
    for side in (-1,1):
        x = 2.855*side
        box('Cal',x,.244,1.697,.61,.974,3.394)
        for z,w,d,h,material in [
            (.187,.794,1.16,.374,'Pedra'),(.425,.737,1.119,.121,'Reparo'),
            (.52,.67,1.02,.065,'Pedra'),(2.982,.684,1.035,.114,'Reparo'),
            (3.094,.757,1.084,.13,'Cal'),(3.21,.843,1.147,.112,'Pedra')]:
            box(material,x,.244,z,w,d,h)
        box('Ocre',x,-.255,1.79,.39,.034,2.09)
        box('Cal',x,-.279,1.79,.305,.026,1.992)
        box('Madeira',x,-.485,3.276,.161,.787,.142,slope=.46)
        box('Ferro',x,-.304,2.434,.223,.07,.378)
        m.oy += .278
        m.sconce(x,2.427)
        m.oy -= .278
        # Chipped plaster and a dark stone foot beneath both flanking walls.
        box('Reparo',side*5.206,.037,1.438,4.28,.072,2.54)
        box('Pedra',side*5.248,.031,.22,4.28,.15,.44)
        box('Pedra',side*5.21,.006,2.645,4.31,.104,.111)
        m.chips(side*3.71,.46,.363,4)
        m.chips(side*4.68,2.419,.191,2)
        # Shadow gaps and mismatched salvaged boards behind the long strap hinges.
        rng=Random(7748+side)
        planks=14
        pitch=2.549/planks
        for i in range(planks):
            px=side*(.007+(i+.5)*pitch)
            d=rng.uniform(.178,.187)
            raised(m,'PortaAzul',px,1.441,pitch-.0035,2.841-rng.uniform(0,.015),
                   [(0,.124),(.004,d-.008),(.01,d)],skew=rng.uniform(-.0014,.0014))
            for z in (.088,2.769):
                stud(m,px,d,z,.009)
            if i%3:
                q=px+rng.uniform(-.052,.052)
                h=rng.uniform(.128,.377)
                m.emit('Casca',[(q-.007,-d-.001,.044),(q+.006,-d-.001,.044),
                                (q+.003,-d-.001,h*.53),(q+.009,-d-.001,h)],
                       [(0,1,2),(0,2,3)])
        for offset in (.079,2.457):
            raised(m,'PortaAzul',side*offset,1.442,.131,2.84,
                   [(0,.173),(.007,.213),(.014,.22)])
        for level in (.271,1.147,2.502):
            raised(m,'PortaAzul',side*1.271,level,2.52,.169,
                   [(0,.174),(.011,.21),(.018,.221)])
            hinge(m,2.5*side,level,side,.224,1.956,True)
            # Forked and curled tails, wrought on a wider pitch than the house hinges.
            for s in (-1,1):
                path=[(side*1.91,-.232,level),(side*1.727,-.232,level+s*.048)]
                for k in range(15):
                    t=k/14
                    a=pi*.72+t*2.36*pi
                    radius=.101*(1-.81*t)
                    path.append((side*(1.618-radius*cos(a)),-.232,
                                 level+s*(.197-radius*sin(a))))
                m.curve('Ferro',path,.012,5)
                stud(m,1.62*side,.236,level+.195*s,.019,'Ouro')
        knocker(m,side*.281,1.646,.189,.105,side*.003,True)
        raised(m,'Cinta',side*.211,1.142,.359,.156,[(0,.222),(.007,.247)])
        for dx in (.071,.358):
            for z in (1.091,1.193):
                stud(m,side*dx,.247,z,.011)
        for dx in (.124,.306):
            box('Ferro',side*dx,-.267,1.136,.058,.078,.112)
            box('Cinta',side*dx,-.31,1.137,.062,.012,.101)
    rod('Rebite',(-.373,-.278,1.137),(.385,-.278,1.137),.027,13)
    rod('Rebite',(.193,-.278,1.137),(.193,-.316,.983),.017,10)
    rod('Ouro',(.193,-.315,1.014),(.193,-.325,.969),.026,10,.022)

    # Beyond the wall, higher rooflines pick up the homes' clay tiles and trim.
    for x,y,width,top,paint in [
            (-4.84,5.36,7.89,5.68,'Ocre'),(3.87,7.07,8.26,4.87,'Cal')]:
        front=y-2.37
        box(paint,x,y,top/2,width,4.74,top)
        box('Cal',x,front-.057,top-.61,width+.045,.144,.129)
        ridge = top + 1.075
        for s in (-1,1):
            box('Telha',x,y+s*1.46,ridge-.654,width+.578,2.92,.113,slope=-s*.448)
            box('Madeira',x,y+s*2.794,top-.369,width+.51,.122,.24)
        for j in range(36):
            u=x+(width+.36)*(j/35-.5)
            rod('Telha',(u,y-2.95,ridge-1.264),(u,y,ridge+.053),.079,5)
        rod('Telha',(x-width*.5-.36,y,ridge+.087),
            (x+width*.5+.36,y,ridge+.087),.139,7)
        for j in (-1,0,1):
            u=x+j*2.14
            box('Reparo',u,front-.054,top-1.57,1.24,.15,1.604)
            box('Indigo',u,front-.152,top-1.568,1.044,.084,1.395)
            box('Pedra',u,front-.166,top-2.38,1.37,.29,.121)
            for h in range(6):
                box('Madeira',u,front-.198,top-.993-.222*h,1.02,.036,.063)
            box('Madeira',u,front-.213,top-1.568,.082,.044,1.4)
        u = x*.76
        box('Cal',u,y-.61,top+1.27,.57,.49,1.147)
        box('Barro',u,y-.61,top+1.84,.691,.614,.163)
        box('Ferro',u,y-.61,top+2.022,.504,.43,.211)
        box('Telha',u,y-.61,top+2.141,.712,.672,.085)
    m.frame(0,0)
    m.rng.setstate(state)
