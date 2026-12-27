"""Outdoor range and obstacle circuit. Geometry complements the runtime targets."""
from math import pi, sin, cos, ceil, tau
from random import Random
import supply


def banner(m,x,y,height,side,size=1):
    """Canvas on a wire swivel. The visible profile includes slack in the cloth."""
    m.rod('Ferro',(x,y,0),(x,y,height+.11),.044,8,.027)
    m.profile('Ouro',x,y,height+.065,[(0,.049),(.061,.052),(.088,.022)])
    for k in (0,.6):
        m.profile('Rebite',x,y,height-size*k,[(0,.047),(.034,.049)],8)
    for i in range(15):
        points=[]
        for j in (i,i+1):
            t=j/15
            dx=side*size*t*1.223
            dy=size*(.137*sin(t*6.822)+.033*sin(t*14.121))*t
            h=height+size*(.069*sin(t*7.424)-.19*t)
            points.extend(((x+dx,y+dy,h-.618*size),(x+dx,y+dy+.039*t,h)))
        q=(0,2,3,1) if side==1 else (1,3,2,0)
        if i in (2,3,4):
            m.emit('Marca',points,[q])
            m.emit('Marca',[(a,b+.002,c) for a,b,c in points],[tuple(reversed(q))])
        else:
            m.emit('Carmim',points,[q])


def lights(m,x,y,z):
    """Lighting mast with ladder spikes and paired hooded lamps."""
    m.rod('Cinta',(x,y,0),(x,y,z),.103,9,.067)
    for h in range(2,int(z*2)):
        m.box('Ferro',x+(-1)**h*.139,y,h*.5,.267,.022,.03)
    m.box('Ferro',x,y,z-.12,1.641,.117,.142)
    for i in (-1,1):
        cx=x+i*.416
        m.box('Cinta',cx,y,z+.167,.673,.207,.497)
        for j in (-1,1):
            m.box('Ferro',cx,y+j*.114,z+.175,.618,.055,.46)
            for k in (.09,.189,.288):
                m.box('Luz',cx,y+j*.147,z+k,.539,.022,.067)
        m.box('Ferro',cx,y,z+.416,.69,.562,.058)


def lookout(m,x,y):
    """Slatted signal tower and open-sided observation deck."""
    m.frame(x,y)
    b=m.box
    for i in (-1,1):
        for j in (-1,1):
            b('Pedra',i*1.269,j*1.279,.262,.413,.411,.557)
            b('Madeira',i*1.269,j*1.279,3.647,.218,.218,6.625)
            m.rod('Madeira',(i*1.269,j*1.279,.611),(-i*1.269,j*1.279,4.063),.078,5)
            m.rod('Madeira',(i*1.269,j*1.279,.611),(i*1.269,-j*1.279,4.063),.078,5)
        b('Madeira',0,i*1.297,4.054,3.588,.226,.262)
    b('CaixaGasta',0,0,4.226,3.424,3.424,.217)
    for k in (-1,1):
        for j in range(5):
            b('CaixaVerde',0,k*1.451,4.437+j*.174,3.044,.112,.149)
            b('CaixaGasta',k*1.465,0,4.437+j*.174,.146,2.904,.153)
        b('Ferro',0,k*1.463,5.29,3.01,.198,.126)
        b('Ferro',k*1.461,0,5.29,.198,3.036,.126)
        b('Cinta',0,k*.946,6.668,3.87,1.956,.096,slope=-k*.247)
    b('Ferro',0,0,6.941,4.029,.194,.113)
    m.plaque('HF',0,-1.548,4.871,1.329,.688,'Indigo')
    m.lantern(0,0,6.911,.429)
    banner(m,1.318,1.39,8.451,1,1.127)
    m.frame(0,0)


def container(m,x,y,side,tone,number):
    m.frame(x,y,-side)
    b=m.box
    b(tone,0,0,1.355,6.13,2.46,2.689)
    for h in (.099,2.618):
        b('Ferro',0,-1.216,h,6.197,.236,.159)
        b('Ferro',0,1.216,h,6.197,.236,.159)
    for sign in (-1,1):
        b('Cinta',3.016*sign,-1.211,1.369,.119,.179,2.609)
        for k in (-1,1):
            b(tone,sign*3.107,.591*k,1.391,.113,1.141,2.42)
            b('Rebite',sign*3.19,.593*k,1.391,.046,.038,2.217)
    for i in range(28):
        b(tone,(i-13.5)*.201,-1.263,1.358,.095,.111,2.357)
    m.plaque('HF   /   '+number,-1.437,-1.343,2.133,2.04,.508,'Cinta','Marca')
    m.frame(0,0)


def stripe(m,x,y,z,w,h,front=True):
    """Weathered hazard band carrying alternating oblique bars."""
    m.box('Pneu',x,y,z,w,.016,h)
    n=max(2,int(w/(h*1.392)))
    for i in range(n):
        left=x-w*.5+.012+i*(w-.03)/n
        a,b=(w-.03)/n*.48,(w-.03)/n*.45
        pts=[(left+dx,y+(-.011 if front else .011),z+h*dz)
             for dx,dz in ((0,-.49),(a,-.49),(a+b,.49),(b,.49))]
        m.emit('Marca',pts,[(0,1,2,3) if front else (3,2,1,0)])


def berm(m,y0,y1,half,height):
    """Long, uneven grassed banks retaining the ballistic backstop."""
    n=ceil((y1-y0)*1.441)
    rng=m.rng
    for side in (-1,1):
        rows=[]
        for i in range(n+1):
            y=y0+i*(y1-y0)/n
            row=[]
            for j in range(10):
                t=j/9
                x=half+t*6.36
                h=height*sin(t*pi*.91)**.9+.237*sin(y*.807+t)+rng.uniform(-.188,.132)
                row.append((x*side,y,-.157 if j==0 else h))
            rows.append(row)
        for i in range(n):
            for j in range(9):
                mat=rng.choice(('Limo','Musgo','Musgo','Verde','Mata')) if j>=4 else 'Limo'
                pts=(rows[i][j],rows[i][j+1],rows[i+1][j+1],rows[i+1][j])
                m.emit(mat,pts,[(0,1,2,3) if side==1 else (3,2,1,0)])
        for i in range(int((y1-y0)*1.12)):
            y=rng.uniform(y0,y1)
            x=side*(half+rng.uniform(-.34,.49))
            m.clump(x,y,.021,rng.uniform(.17,.49),6)
        for i in range(ceil((y1-y0)/8)):
            y=rng.uniform(y0,y1)
            m.shade_tree(side*(half+2.17),y,rng.uniform(4.42,8.09))


def gallery(m):
    b=m.box
    # Corrugated canopy with steel I-beams and exposed timber purlins.
    for i in (-1,1):
        for j in (-2.61,.15,3.348):
            x=3.717*i
            b('Pedra',x,j,.186,.469,.487,.384)
            b('Cinta',x,j,1.77,.167,.184,3.525)
            for s in (-1,1):
                b('Ferro',x,j+s*.091,1.837,.227,.041,3.118)
            m.rod('CaixaVerde',(x,j,2.51),(x-.668*i,j,3.318),.058,5)
            b('Madeira',0,j,3.403,7.878,.217,.199)
    for i in range(13):
        b('Madeira',(i-6)*.634,.119,3.558,.117,7.494,.164)
    b('CaixaGasta',0,.137,3.671,8.44,7.603,.127,slope=.009)
    for i in range(43):
        b('CaixaVerde',(i-21)*.197,.116,3.733,.076,7.611,.074,slope=.009)
    for i in (-1,1):
        b('Ferro',i*4.169,.168,3.667,.181,7.637,.311)
        b('Cinta',0,.139+i*3.758,3.693,8.538,.105,.263)
        b('Ferro',i*1.832,1.43,3.42,.266,1.714,.083)
        b('Luz',i*1.832,1.43,3.363,.192,1.619,.056)
        for j in range(9):
            b('PortaCedro',i*3.799,.173,.103+j*.157,.071,6.127,.142)
        m.frame(i*3.799,.192,-i)
        m.plaque('HF   /   01' if i<0 else 'HF   /   02',0,-.117,1.191,1.606,.435,'Indigo')
        m.frame(0,0)
    # Rear barricade and shelves. No supports in the allowed line of fire.
    b('CaixaGasta',0,-2.839,1.711,7.814,.136,3.418)
    for k in range(26):
        b('Madeira',(k-12.5)*.296,-2.739,1.711,.028,.066,3.418)
    m.frame(0,-2.677)
    m.c=-1
    m.plaque('STAND   /   HF',0,-.033,2.12,3.143,.708,'Ferro','Marca')
    b('PortaCedro',0,-.379,.918,4.582,.701,.123)
    for i in (-1,1):
        for j in (-1,1):
            b('Ferro',i*2.062,-.394+.271*j,.453,.092,.092,.906)
        b('CaixaVerde',1.536*i,-.387,1.156,.671,.469,.362)
        for j in (-1,1):
            b('Cinta',1.536*i+j*.176,-.387,1.157,.048,.491,.371)
    m.frame(0,0)
    for k in range(16):
        x=m.rng.uniform(-.89,.91)
        y=m.rng.uniform(-.09,.63)
        m.rod('Ouro',(x,y,.008),(x+.057,y+.017,.008),.006,7)
    stripe(m,0,3.219,3.427,7.211,.092)
    for x in (-2.433,0,2.433):
        m.plaque('HF' if x==0 else ('01' if x<0 else '03'),x,3.193,3.064,1.134,.449,
                 'Ferro','Giz')
    for i in (-1,1):
        b('Marca',0,2.69+i*.079,.01,7.222,.045,.012)
        b('Marca',i*3.16,.074,.012,.054,5.312,.014)
        b('Alvo',i*2.233,2.687,.009,2.636,.133,.012)
    m.label('TIRO',0,2.382,.019,.305,'Marca',1.143,True)


def firing_range(m):
    b=m.box
    m.ground(-19,19,-12,122,'Musgo',2,-.12)
    m.ground(-7.06,7.06,-3.05,3.066,'Pedra',.394)
    m.ground(-7,7,3.065,108,'Reparo',.761,-.007)
    gallery(m)
    berm(m,-5,111,7.154,3.289)
    # Earth bank faced with interlocking sleepers and dark rubber panels.
    b('Limo',0,110,2.74,25,5.121,5.6)
    for i in range(9):
        b('Madeira',0,107.229,.241+.453*i,17.1,.362,.442)
    for i in range(-5,6):
        b('Pneu',i*1.403,106.943,2.331,1.372,.299,4.68)
        b('Madeira',i*1.403-.689,106.851,2.462,.129,.396,4.879)
    m.plaque('HF   /   100 M',0,106.724,5.128,7.09,1.014)
    for side in (-1,1):
        for i in range(25):
            y=3.961+i*4.16
            b('Madeira',side*6.964,y,.406,.177,.174,.874)
            b('CaixaGasta',side*6.948,y,.23,.145,4.16,.442)
            b('PortaCedro',side*6.941,y,.546,.166,4.16,.137)
        for i in range(100):
            x=6.018*side
            y=i+3.5
            b('Marca',x,y,.007,.038,.704,.011)
            if i%5==1:
                b('Marca',x-.163*side,y+.41,.007,.366,.083,.011)
        for i in range(12):
            y=m.rng.uniform(5.27,103.3)
            x=side*m.rng.uniform(3.99,5.66)
            m.clump(x,y,0,.135,7)
        for i,y in enumerate((9,15,21,27,40,70,100)):
            # Every marker and streamer stays outside the +/-6m target corridor.
            x=side*6.547
            width=.896
            h=.667 if i<4 else .83
            z=1.558 if i<4 else 2.009
            b('Ferro',x,y,z*.5,.098,.127,z)
            b('Marca',x,y-.047,.48,.114,.102,.119)
            m.plaque(str(y)+' M',x,y-.076,z,width,h,'Ferro','Giz')
            b('Alvo',x,y-.112,z-.43*h,width-.021,.021,.06)
            b('Marca',side*4.846,y,.009,2.211,.078,.013)
            if i%2==0:
                banner(m,x+.244*side,y+.22,z+1.522,side,.733)
        for y in (12,35,65,98):
            lights(m,side*7.815,y,6.434)
        for y in (8.144,25.552,55.31,89.16):
            m.palm(side*9.752,y,m.rng.uniform(6.37,10.1),1.221)
        for i in range(5):
            m.shade_tree(side*m.rng.uniform(1,13),111+m.rng.uniform(1,6),m.rng.uniform(5,9))
        # Short walls of individual burlap sacks just beyond the canopy.
        for j in range(3):
            for k in range(3):
                supply.sandbag(m,side*(4.522+k*.609+(j%2)*.23),3.546,j,k-1)
        supply.crate(m,4.687*side,1.618,0,6)
        m.frame(0,0)
    lookout(m,10.901,18.532)
    lookout(m,-10.911,53)
    container(m,-6.094,-.62,-1,'PortaAzul','17')
    container(m,6.095,-.62,1,'CaixaVerde','32')


def arrows(m,x,y,z,scale,up=True,flat=False):
    for step in (-1,1):
        direction=1 if up else -1
        outline=[(-.51,-.109),(0,.135),(.51,-.109),(.51,.026),(0,.288),(-.51,.026)]
        pts=[]
        for a,h in outline:
            v=(h+step*.16)*scale*direction
            pts.append((x+a*scale,y+v,z) if flat else (x+a*scale,y,z+v))
        m.emit('Marca',pts,[tuple(range(6)) if up else tuple(reversed(range(6)))])


def barricade(m, y, depth, top, num):
    b=m.box
    front=y-depth*.5
    back=y+depth*.5
    finish='PortaCedro' if num==1 else 'CaixaVerde'
    b('Madeira',0,y,top*.5,6.034,depth-.112,top-.025)
    rows=4 if num==1 else 9
    dy=(top-.146)/rows
    for i in range(rows):
        z=.072+(i+.5)*dy
        for s in (-1,1):
            face=y+s*(depth*.5-.037)
            b(finish,0,face,z,5.986,.055,dy-.009)
            for x in (-2.729,-1.091,1.091,2.729):
                m.rod('Rebite',(x,face,z),(x,face+.034*s,z),.013,6,.008)
    for sign in (-1,1):
        b('Ferro',sign*2.927,y,top/2,.145,depth,top)
        for side in (-1,1):
            b('Cinta',sign*1.48,y+side*(depth/2-.007),top*.5,.076,.016,top-.021)
        b('Marca',sign*2.927,y,top-.128,.156,depth+.006,.063)
    b('Cinta',0,y,.036,5.898,depth,.072)
    b('Pneu',0,y,top-.043,5.991,depth,.086)
    b('Marca',0,y,top-.002,5.462,depth-.046,.004)
    stripe(m,0,front+.006,top-.113,5.697,.089)
    stripe(m,0,back-.006,top-.113,5.697,.089,False)
    size=.77 if num==1 else 1.051
    arrows(m,0,front-.009,top*.429,size)
    for sign in (-1,1):
        m.label(f'0{num}',sign*2.212,front-.009,top*.471,.221 if num==1 else .362,'Giz')
    if num==2:
        for sign in (-1,1):
            for j in range(4):
                m.rod('Cordao',(sign*(2.518+.023*j),front-.022,top-.054),
                      (sign*(2.518+.023*j),front-.022,.091),.018,6)


def tunnel(m):
    b=m.box
    y=18.2
    # An uninterrupted void begins at z=0. No bolt or beam sits below 1.08.
    b('CaixaGasta',0,y,1.284,6.211,2.4,.408)
    b('Ferro',0,y,1.111,6.257,2.399,.062)
    for sign in (-1,1):
        x=3.117*sign
        b('CaixaVerde',x,y,.733,.202,2.406,1.466)
        for j in range(3):
            b('Cinta',x,17.097+1.102*j,.793,.306,.191,1.586)
        for i in range(3):
            b('Rebite',x-.154*sign,17.176+i*1.024,.906,.05,.407,.146)
            b('Luz',x-.185*sign,17.176+i*1.024,.906,.026,.359,.09)
        m.label('03',sign*2.248,16.981,1.291,.193,'Giz')
    for j in range(10):
        b('CaixaVerde',0,17.112+j*.239,1.506,6.218,.219,.063)
    stripe(m,0,16.994,1.479,6.165,.122)
    stripe(m,0,19.406,1.479,6.165,.122,False)
    arrows(m,0,16.987,1.277,.476,False)
    b('Pneu',0,y,.002,5.911,3.643,.01)
    for i in range(18):
        b('Cinta',0,16.517+i*.197,.008,5.897,.018,.002)


def marker(m,side,y,index,text):
    x=side*3.733
    b=m.box
    b('Cinta',x,y,1.368,.134,.202,2.739)
    b('Pedra',x,y,.14,.352,.417,.281)
    m.plaque(index,x,y-.144,2.031,1.191,1.032,'Ferro','Marca')
    m.plaque(text,x,y-.174,1.298,1.344,.401,'CaixaGasta','Giz')
    b('Alvo',x,y-.201,2.587,1.248,.083,.059)
    b('Ferro',x,y,2.784,.326,.29,.077)
    m.profile('Alvo',x,y,2.818,[(0,.069),(.113,.067),(.156,.021)],10)


def gate(m,y,title):
    b=m.box
    for sign in (-1,1):
        x=sign*3.407
        b('Pedra',x,y,.268,.558,.518,.54)
        b('Cinta',x,y,2.236,.184,.282,4.417)
        b('Ferro',x,y-.143,2.233,.274,.051,4.433)
        for j in range(8):
            b('Marca',x,y-.177,.691+j*.38,.247,.019,.121)
        m.rod('CaixaVerde',(x,y,2.942),(x-sign*.828,y,3.974),.079,5)
    b('Ferro',0,y,4.063,7.617,.307,.809)
    b('Cinta',0,y,4.478,7.898,.539,.103)
    m.label(title,0,y-.19,4.079,.46,'Giz',4.381)
    for s in (-1,1):
        stripe(m,s*2.759,y-.161,4.031,1.463,.358)
    for j in range(24):
        b('Giz' if j%2 else 'Pneu',(j-11.5)*.247,y-.065,.012,.246,.127,.012)
        b('Pneu' if j%2 else 'Giz',(j-11.5)*.247,y+.065,.012,.246,.127,.012)


def course(m):
    b=m.box
    m.ground(-12,12,-8,37,'Musgo',1.219,-.071)
    m.ground(-3.23,3.23,-2.229,27.725,'Pedra',.348,0)
    for sign in (-1,1):
        b('Marca',sign*2.716,12.57,.002,.081,29.103,.003)
        b('Alvo',sign*2.857,12.57,.003,.089,29.083,.004)
        # Low track edging and continuous rails keep the course visually enclosed.
        b('Pedra',sign*3.113,12.582,.151,.19,29.811,.302)
        for k in range(16):
            y=k*1.962-2
            x=sign*3.219
            b('Cinta',x,y,.536,.081,.104,1.163)
            b('Marca',x,y,1.037,.091,.113,.103)
            m.rod('Ferro',(x,y,.605),(x,y+1.962,.605),.042,8)
            m.rod('Cinta',(x,y,1.051),(x,y+1.962,1.051),.051,9)
        for k in range(27):
            b('Marca',sign*2.57,k+.421,.007,.185,.043,.007)
        for index,text,y in [('01','SALTO',5),('02','ESCALADA',11),('03','DESLIZE',17)]:
            marker(m,sign,y,index,text)
            banner(m,sign*4.191,y+.431,3.937,sign,.878)
        for y in (-.74,14.417,23.326):
            lights(m,sign*5.693,y,6.281)
        for k in range(31):
            m.clump(sign*m.rng.uniform(3.471,4.135),m.rng.uniform(-2,26),0,
                    m.rng.uniform(.171,.441),7)
        for y in (1.867,9.768,20.949):
            m.palm(sign*6.342,y,m.rng.uniform(6.601,9.139),.971)
        for j in range(4):
            supply.crate(m,sign*4.287,7.417+1.057*(j//2),j%2,j+2)
        m.frame(0,0)
    barricade(m,5,.38,.69,1)
    barricade(m,11,.76,1.65,2)
    tunnel(m)
    for y in (1.48,2.67,7.84,9.011,13.886,15.081,21.224,22.379):
        arrows(m,0,y,.015,.993,True,True)
    for y,word in ((-.211,'LARGADA'),(24,'CHEGADA')):
        gate(m,y,word)
    b('Pneu',0,26.664,1.517,13.962,.459,3.213)
    for j in range(16):
        b('CaixaGasta',(j-7.5)*.824,26.391,1.668,.802,.152,3.336)
    m.plaque('HF   /   03',0,26.263,1.839,3.185,.832,'Ferro')
    m.frame(0,-2.514)
    m.c=-1
    b('CaixaVerde',0,0,1.462,12.167,.251,2.926)
    m.plaque('PISTA   /   HF',0,-.161,1.791,2.86,.688,'Ferro')
    m.frame(0,0)
    berm(m,-4.74,32.445,5.741,2.386)
    lookout(m,7.983,10.763)
    lookout(m,-8.52,22.876)
    container(m,-5.552,2.146,-1,'CaixaGasta','05')
    container(m,5.909,19.615,1,'PortaAzul','29')
    for x in (-6.481,-2.768,1.223,5.487):
        m.shade_tree(x,29.922,m.rng.uniform(4.919,7.247))
