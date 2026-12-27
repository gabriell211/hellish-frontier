"""Serra do Sino's south promenade and the enclosed live-fire court.

Use Art/bakeCampus.py for the Blender export and the subsequent AO pass.
Positive Y points towards the hills, as in the other campus meshes.
"""
from math import pi, sin, cos, ceil
from complexo import arrows, banner, lights, stripe


ENTRIES = [(-74,2,'ESTANDE'),(-44,3,'CASARIO'),(-20,7,'ARSENAL'),
           (0,1,'VILA'),(24,4,'PISTA'),(54,5,'MIRANTE')]
PAINT = ('Cal','Azul','Ocre','Reparo','Cal','Ocre','Azul')
SIDES = (-1,1)


def paving(m,x0,x1,y0,y1,step=.85):
    """Staggered worn limestone flags. Surface only, with narrow mortar joints."""
    m.ground(x0,x1,y0,y1,'Reparo',1.05,.001)
    rng=m.rng
    nx=ceil((x1-x0)/step)
    ny=ceil((y1-y0)/(.64*step))
    for j in range(ny):
        y=y0+(y1-y0)*j/ny+.004
        back=y0+(y1-y0)*(j+1)/ny-.004
        unit=(x1-x0)/nx
        cuts=[x0]+[x0+unit*(i+(.49 if j%2 else 0)+rng.uniform(-.096,.096))
                   for i in range(1,nx)]+[x1]
        for a,b in zip(cuts,cuts[1:]):
            a+=.004
            b-=.004
            z=rng.uniform(.004,.009)
            pts=[(a+.018,y,z),(b-.046,y,z),(b,y+.038,z+.002),
                 (b,back,z),(a+.024,back,z),(a,back-.017,z),(a,y+.019,z)]
            m.emit('Pedra',pts,[tuple(range(len(pts)))])


def window(m,x,z,paint,wood,door=False):
    """Shallow arched surrounds, wooden louvres and old brass hardware."""
    width=1.316 if door else 1.127
    top=z+(2.27 if door else 1.447)
    h=top-z
    b=m.box
    b('Pedra',x,-.036,z-.01,width+.364,.236,.111)
    b('Vidro',x,-.035,z+h*.5,width,.118,h)
    m.prism('Vidro',[(x+width*.5*cos(i*pi/12),top+.249*sin(i*pi/12)) for i in range(13)],-.069,.112)
    m.arch(paint,x,-.117,top,width*.5,.244,.119,.162,n=10)
    for side in SIDES:
        b(paint,x+side*(width*.5+.056),-.035,z+h*.5,.121,.166,h+.023)
        b(wood,x+side*width*.251,-.097,z+h*.5,width*.484,.081,h-.032)
        b(wood,x+side*.029,-.133,z+h*.5,.051,.065,h)
        if door:
            for offset in (.309,1.008,1.817):
                b(wood,x+side*width*.251,-.153,z+offset,.489,.041,.527)
            m.rod('Ouro',(x+side*.106,-.145,z+.92),(x+side*.106,-.237,z+.92),.036,8)
        else:
            for k in range(8):
                b(wood,x+side*width*.25,-.151,z+.161+k*.159,width*.417,.071,.112,slope=.29)
        for k in range(2):
            b('Ferro',x+side*(width*.5-.053),-.159,z+h*(.153+.7*k),.169,.037,.042)


def facade(m,w,h,order,arena=False):
    """A narrow town house in the current frame. The public side is local -Y."""
    b=m.box
    d=2.751
    paint=PAINT[order%len(PAINT)]
    trim='Cal' if paint!='Cal' else 'Reparo'
    wood=('PortaAzul','PortaCedro','Madeira','Indigo')[order%4]
    b(paint,0,d*.5,h*.5,w,d,h)
    b('Pedra',0,-.026,.164,w,.112,.336)
    for z in ([3.028,h-.207] if h>5 else [h-.234]):
        b(trim,0,-.06,z,w,.153,.149)
        b('Pedra',0,-.1,z-.094,w,.132,.044)
    for side in SIDES:
        b(trim,side*(w*.5-.143),-.051,h*.5,.236,.163,h)
        for z in (.238,h-.383):
            b(trim,side*(w*.5-.143),-.072,z,.293,.229,.242)
    count=max(1,round(w/2.728))
    for k in range(count):
        cx=w*((k+.5)/count-.5)
        door=k==order%count
        window(m,cx,.068 if door else .897,trim,wood,door)
        if h>5:
            window(m,cx,3.792,trim,'Madeira' if wood=='Indigo' else wood)
            if (k+order)%3==1:
                b('Pedra',cx,-.251,3.691,1.907,.546,.106)
                for dz in (3.847,4.284):
                    b('Ferro',cx,-.493,dz,1.823,.044,.041)
                for j in range(12):
                    b('Ferro',cx+(j-5.5)*.159,-.489,4.019,.019,.022,.569)
    # Barrel-tiled gables retain their silhouette above the entrance halls.
    for sign in SIDES:
        b('Telha',0,d*.5+sign*.915,h+.293,w+.048,1.84,.128,slope=-sign*.398)
    b('Madeira',0,-.347,h-.101,w,.157,.149)
    ridge=h+.733
    m.rod('Telha',(-w*.5,d*.5,ridge),(w*.5,d*.5,ridge),.134,6)
    for i in range(ceil(w/.245)):
        x=-w*.5+.131+i*.245
        m.rod('Telha',(x,-.482,h-.01),(x,d*.5,ridge),.076,5)
    if order%3==1:
        b('Cal',.24*w,1.373,h+1,.524,.593,1.631)
        b('Barro',.24*w,1.373,h+1.816,.66,.715,.122)
    if w>3.71:
        m.chips(w*.5-.66,.382,.947,3)
    if order%2==0 or arena:
        m.sconce(.25*w if count==1 else 0,2.91)


def braid(m,x,y,w,dx=0):
    """Sagging utility lines, with intermittent faded canvas pennants."""
    for j in range(2):
        pts=[]
        for i in range(27):
            t=i/26
            z=7.158+j*.481-4*t*(1-t)*(1.068+.242*j)
            pts.append((x+t*dx+j*.34,y+t*w,z))
            if not j and i%2==1:
                mat=('Carmim','Marca','Azul','JutaClara')[(i//2)%4]
                p=x+t*dx
                triangle=[(p,y+t*w-.176,z+.008),(p,y+t*w+.176,z+.008),
                          (p+.169,y+t*w+.04,z-.516)]
                m.emit(mat,triangle,[(0,1,2)])
                m.emit(mat,[(a+.002,b,c) for a,b,c in triangle],[(2,1,0)])
        m.curve('Ferro',pts,.013,4)


def gateway(m,x,number,title):
    """Oversized wayfinding with the same numbering as the sector selector."""
    b=m.box
    # The arms hall and original tiled south gate have their own lintels.
    y=-7.103 if x==0 else -5.771
    top=4.97 if x==0 else 4.866 if x==-20 else 3.968
    for side in SIDES:
        if x not in (0,-20):
            for z,w,h,material in ((1.886,.354,3.786,'Pedra'),(.303,.492,.606,'Reparo'),
                                   (3.688,.48,.201,'Cal')):
                b(material,x+side*3.372,y,z,w,.347,h)
        low=2.795 if x==0 else 0
        b('Ferro',x+side*3.371,y,(top+.523+low)*.5,.141,.14,top+.523-low)
        b('Ouro',x+side*3.371,y,top+.581,.189,.192,.112)
        b('Ferro',x+side*2.712,y-.092,top,.99,.151,.893)
        if side<0:
            m.plaque('0'+str(number),x-2.709,y-.213,top,.869,.752,'Alvo','Giz')
        else:
            arrows(m,x+2.708,y-.204,top,.63)
        b('Luz',x+side*1.404,y-.216,top-.494,.881,.053,.057)
    m.plaque(title,x,y-.127,top,4.49,.886,'Indigo','Giz')
    b('Marca',x,y-.171,top+.521,6.927,.091,.072)
    b('Ferro',x,y-.069,top-.514,6.927,.193,.093)
    for sign in SIDES:
        x1=x+sign*1.588
        for i in range(8):
            b('Marca',x1,-11.038+i*.561,.016,.082,.404,.009)
    arrows(m,x,-9.369,.024,1.288,True,True)
    m.label('0'+str(number),x,-10.519,.024,.842,'Giz',1.742,True)


def plaza(m):
    # No invisible obstructions on the walkable rectangle. Furniture and
    # flower beds are set behind the kerbs, at y < -20 or y > -6.
    b=m.box
    paving(m,-80.34,60.34,-20.293,-6.002,1.087)
    m.ground(-82,62,-23,-1,'Pedra',2,-.046)
    for side in SIDES:
        for i in range(114):
            x=-79.75+i*1.227
            for j in range(4):
                sign=side*(2.497+.226*sin(i*.36+j*.09))
                y=-14.712+sign+j*.103*side
                b('Indigo' if j in (0,3) else 'Marca',x,y,.017,1.213,.092,.008,roll=0)
    for x,num,title in ENTRIES:
        gateway(m,x,num,title)
    for i,(start,end) in enumerate(((-80.4,-77.317),(-70.702,-47.298),(-40.702,-27.009),
                                    (-12.989,-10.906),(10.911,20.69),(27.309,50.691),(57.309,60.39))):
        count=max(1,round((end-start)/7.55))
        w=(end-start)/count
        for j in range(count):
            x=start+w*(j+.5)
            m.frame(x,-5.278)
            facade(m,w,3.702 if (j+i)%2 else 6.482,i*2+j)
        m.frame(0,0)
        m.palm(start+.475,-5.531,m.rng.uniform(5.91,8.642),.871)
    # A continuous south street, including shops, a belvedere and overhead wires.
    for i in range(17):
        x=-76+i*8.25
        m.frame(x,-21.046)
        m.c=-1
        facade(m,8.25,6.348 if i%3 else 3.706,11+i)
        if i%3==1:
            m.plaque(('MERCADO','ARMAZÉM','PENSÃO')[i%4%3],0,-.323,2.993,2.37,.422)
        m.frame(0,0)
        if i%3==0:
            m.palm(x+2.34,-20.531,m.rng.uniform(5.91,8.107),.98)
        if i%2==0:
            b('Pedra',x-.748,-20.643,.236,2.073,.653,.461)
            for k in range(5):
                m.clump(x-1.533+k*.365,-20.658,.466,m.rng.uniform(.214,.552),8,True)
        if i%3==2:
            for y in (-20.59,-5.717):
                m.rod('Madeira',(x,y,.01),(x,y,7.972),.118,8,.084)
                b('Madeira',x,y,7.18,.999,.127,.131)
            braid(m,x,-20.59,14.873)
    for side,x in ((1,-80.665),(-1,60.665)):
        for i,y in enumerate((-17.444,-10.339)):
            m.frame(x,y,side)
            facade(m,7.108,4.121+2.056*i,19+i)
    m.frame(0,0)
    # The avenue terminates in the same opaque walls as the playable bounds.
    for x in (-80.77,60.77):
        b('Cal',x,-13,1.733,.332,16.2,3.497)


def cover(m,x,y,height,ident):
    # Identical dimensions to the movement and visibility boxes in the drill.
    b=m.box
    b('Barro',x,y,height*.5,2.338,.957,height-.051)
    lower=.687 if height<1.4 else 1.331
    b('Reparo',x,y,lower*.5,2.375,.974,lower)
    b('Pedra',x,y,height-.057,2.4,1,.114)
    for side in SIDES:
        for s in SIDES:
            b('Cinta',x+1.125*side,y+s*.475,height*.5,.084,.043,height-.014)
            b('Marca',x+1.125*side,y+s*.497,height-.247,.081,.006,.101)
    m.plaque(ident,x,y-.496,.539,.542,.337,'CaixaVerde','Giz')
    stripe(m,x,y-.489,height-.233,2.14,.138)


def arena(m):
    b=m.box
    paving(m,-9.73,9.73,0,32.218,.927)
    for side in SIDES:
        # Stagger the upper floors so both streets of the courtyard differ.
        for j in range(4):
            m.frame(side*9.69,4.0+8*j,-side)
            order=9+j+3*side
            facade(m,8.011,6.553 if (j+side)%3 else 3.837,order,True)
        m.frame(0,0)
        b('Pedra',side*9.334,16,.189,.636,31.989,.378)
        for y in (1.842,10.417,19.96,28.842):
            m.palm(9.403*side,y,m.rng.uniform(5.322,8.736),.821)
            for i in range(6):
                m.clump(9.366*side,y-.935+.366*i,.374,m.rng.uniform(.247,.524),7,True)
        for i,(x,y,h) in enumerate([(4.2,6,1.25),(5.4,16,1.9),(4.2,25,1.25)]):
            cover(m,x*side,y,h,('A' if side<0 else 'B')+str(i+1))
        # Return walls butt up against the workshop, leaving its central exit.
        b('Ocre',side*8.354,.093,1.773,2.516,.18,3.542)
        b('Pedra',side*8.354,.099,3.507,2.567,.229,.146)
        lights(m,side*9.372,23,6.738)
        for i in range(29):
            b('Marca',side*7.718,1.66+i,.019,.07,.677,.011)
        for i,y in enumerate((3.456,11.281,20.127,29.321)):
            m.label(str(i+1),side*7.276,y,.021,.411,'Marca',.703,True)
        for x in (3.43,6.39):
            b('Ferro',side*x,32.091,3.181,.171,.233,6.363)
            banner(m,side*x,31.882,6.418,side,1.13)
    for i in range(3):
        m.frame((i-1)*6.453,32.196)
        facade(m,6.469,6.774 if i==1 else 4.764,23+i)
    m.frame(0,0)
    m.plaque('SERRA   DO   SINO',0,31.878,3.331,5.314,.713,'Indigo','Giz')
    # Two slung service cables bridge the court above the combat volume.
    for y in (9.612,23.07):
        m.frame(-9.71,y,-1)
        braid(m,0,0,19.42)
    m.frame(0,0)
