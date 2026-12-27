"""Carved panels and wrought ironwork, in Mason's street-facing XZ frame."""
from math import cos, sin, tau, pi
from random import Random


def raised(m, mat, x, z, width, height, sections, closed=True, skew=0):
    """Sweep a moulding around four mitres. Each station is (inset, depth)."""
    vertices, faces = [], []
    for i,(d,y) in enumerate(sections):
        w,h = width*.5-d,height*.5-d
        for s,t in ((-1,-1),(1,-1),(1,1),(-1,1)):
            vertices.append((x+w*s+skew*t,-y,z+h*t))
        if i:
            for j in range(4):
                a,b=(i-1)*4+j,(i-1)*4+(j+1)%4
                faces.append((a,b,b+4,a+4))
    if closed:
        n=len(vertices)
        faces.append((n-4,n-3,n-2,n-1))
    m.emit(mat,vertices,faces)


def stud(m, x, y, z, size, mat='Rebite'):
    m.rod(mat,(x,-y+.001,z),(x,-y-.48*size,z),size,6,size*.77)


def escutcheon(m,x,z,d,size,metal='Cinta',teeth=8):
    # Scalloped floral backing plate, tapered boss, inset annular bead.
    outline=[]
    for i in range(4*teeth):
        t = tau*i/(4*teeth)
        rho = size*(.896+.104*cos(teeth*t))
        outline.append((x+rho*cos(t),z+rho*sin(t)))
    m.prism(metal,outline,-d-.009,.016)
    m.rod('Ferro',(x,-d-.008,z),(x,-d-.018,z),size*.701,14,size*.571)
    m.rod('Ouro',(x,-d-.016,z),(x,-d-.026,z),size*.573,14,size*.532)
    for i in range(4):
        t = i*tau/4
        stud(m,x+size*.778*cos(t),d+.009,z+size*.778*sin(t),size*.072)


def knocker(m,x,z,depth,radius,phase,church=False):
    """Hinged drop ring, stop, and ornamental rosette."""
    metal = 'Ouro' if church else 'Rebite'
    escutcheon(m,x,z,depth,radius*.987,'Ouro' if church else 'Cinta')
    v = radius
    center = z-v*.886
    d=depth+.81*v
    m.rod('Ferro',(x,-depth-.013,z),(x,-d+.004,z),v*.351,12,v*.27)
    m.rod(metal,(x-v*.431,-d,z),(x+v*.431,-d,z),v*.218,12)
    for side in (-1,1):
        p=x+side*v*.382
        m.rod('Ferro',(p-.007,-d,z),(p+.007,-d,z),v*.248,9)
    # Bottom of the ring leans back to the strike plate.
    path=[]
    for i in range(29):
        a=i*tau/28
        py=-d + (1-cos(a))*.163*v
        path.append((x+sin(a)*v+phase*(1-cos(a)),py,center+cos(a)*v*.904))
    m.curve(metal,path,v*.108,7)
    base = z-v*1.791
    m.rod('Ferro',(x,-depth+.004,base),(x,-depth-.013,base),v*.393,12)
    m.rod(metal,(x,-depth-.012,base),(x,-depth-v*.376,base),v*.324,10,v*.247)
    if church:
        for i in range(9):
            px,py,pz=path[i+10]
            stud(m,px,-py+v*.082,pz,.008,'Rebite')


def hinge(m,x,z,hand,d,length,large=False):
    """Tapered pintle strap with a lobed spear end and peened rivets."""
    h=.047 if large else .029
    w=length
    edge=[(-.033,1.09),(.092,1.09),(.134,.792),(.637,.43),(.732,.56),
          (.783,.381),(.865,.773),(.925,.46),(1,.091)]
    outline=[(x-hand*w*u,z+hand*h*v) for u,v in edge]
    outline += [(x-hand*w*u,z-hand*h*v) for u,v in reversed(edge)]
    m.prism('Ferro',outline,-d-.014,.019)
    pin=.026 if large else .017
    for off in (-1,0,1):
        low = z + (off-.474)*h*1.34
        m.rod('Cinta' if off else 'Rebite',(x,-d-.021,low),
              (x,-d-.021,low+h*1.25),pin,9)
    for frac in ((.08,.263,.431,.627,.861) if large else (.13,.457,.861)):
        stud(m,x-hand*frac*w,d+.014,z,h*.28)


def panel(m,x,z,w,h,finish,rng,hero=False):
    # Deep rebate lets the shadow line survive grazing sun and cloudy light.
    raised(m,'Madeira',x,z,w,h,[(0,.183),(.004,.2)])
    raised(m,finish,x,z,w-.005,h-.005,[(0,.19),(.012,.236),(.021,.24),
           (.028,.231),(.036,.231),(.049,.209)],False)
    if hero:
        raised(m,'Ouro',x,z,w-.069,h-.069,[(0,.227),(.003,.233),(.007,.231)],False)
    inner=w-.133
    panel_h=h-.133
    raised(m,finish,x,z,w-.107,h-.107,[(0,.195),(.012,.207),(.023,.223),(.031,.226)])
    count = max(2,round(inner/.153))
    pitch = (inner-.039)/count
    for i in range(count):
        cx=x+(i-(count-1)*.5)*pitch
        front = rng.uniform(.228,.232)
        raised(m,finish,cx,z,pitch-.0027,panel_h-.038,
               [(0,.221),(.003,front)],skew=rng.uniform(-.0012,.0012))
        if rng.random()<.59:
            # Seasoned timber splits from one end along the grain.
            xx=cx+rng.uniform(-.32,.32)*pitch
            zz=z-panel_h*.5+.023
            reach = min(rng.uniform(.046,.163),panel_h*.45)
            m.emit('Casca',[(xx-.002,-front-.0009,zz),(xx+.003,-front-.0009,zz),
                            (xx+.006,-front-.0009,zz+.54*reach),(xx-.001,-front-.0009,zz+reach)],
                   [(0,1,2,3)])


def entrance(m,x,sill,w,h,timber,ornate):
    hero=w>1.76
    finish = 'PortaAzul' if timber=='Indigo' else 'PortaCedro'
    rng=Random(round(4871*(sill+x*.83+m.oy)))
    # Each jamb and each leaf has a break in the painted finish.
    for sign in (-1,1):
        cx=x+sign*w*.25
        half=w*.5
        dz=rng.uniform(.0005,.003)
        m.box('Madeira',cx,-.157,sill+h*.5,half-.006,.055,h-.021)
        stile=.112 if hero else .092
        for edge in (-1,1):
            xx=cx+edge*(half*.5-stile*.5-.004)
            raised(m,finish,xx,sill+h*.5+dz,stile,h-.024,
                   [(0,.179),(.005,.227),(.009,.235)],skew=.0013*edge)
        # Paired narrow raised panels on the chapel and large recessed fields on the homes.
        if hero:
            heights=(.022,.25,.533,.917)
            raised(m,finish,cx,sill+h*.489,.073,h*.872,[(0,.183),(.009,.234)])
        elif finish=='PortaAzul':
            heights=(.044,.337,.624,.953)
        else:
            heights=(.042,.401,.954)
        field_w=half-2*stile-.014
        for level in heights:
            raised(m,finish,cx,sill+level*h+dz,field_w,.098 if hero else .077,
                   [(0,.18),(.004,.225),(.009,.234)])
        for a,b in zip(heights,heights[1:]):
            z=sill+h*(a+b)*.5+dz
            ph=h*(b-a)-(.105 if hero else .081)
            if hero:
                for side in (-1,1):
                    panel(m,cx+side*(field_w+.071)*.25,z,(field_w-.08)*.5,ph,finish,rng,True)
            else:
                panel(m,cx,z,field_w,ph,finish,rng)
        # Flush kick plates and riveted iron pintles.
        raised(m,'Cinta',cx,sill+.076,half-.023,.112,[(0,.227),(.006,.241)])
        for i in range(4):
            stud(m,cx+(i-1.5)*(half-.128)/3,.24,sill+.071,.009)
        for a in ((.221,.518,.908) if hero else (.234,.793)):
            hinge(m,x+sign*(half-.021),sill+a*h+dz,sign,.239,
                  .431 if hero else .229,hero)

        # The chapel and blue doors carry knockers. Cedar doors use curved, turned pulls.
        px=x+sign*(.121 if hero else .066)
        z=sill+1.094+dz
        raised(m,'Ferro',px,z,.079,.371,[(0,.228),(.006,.246)])
        for off in (-1,1):
            zz=z+off*.116
            m.rod('Rebite',(px,-.238,zz),(px,-.267,zz),.024,10,.019)
        m.curve('Ouro' if ornate or hero else 'Cinta',[
            (px+.019*sign*sin(t*pi),-.258-.058*sin(t*pi),z+.116*cos(t*pi))
            for t in (0,.09,.21,.337,.5,.663,.79,.91,1)],.012,7)
        m.rod('Ouro',(px,-.241,z-.196),(px,-.252,z-.196),.035,12)
        m.rod('Vidro',(px,-.252,z-.191),(px,-.254,z-.191),.008,8)
        m.box('Vidro',px,-.253,z-.204,.009,.004,.024)
        if hero or (timber=='Indigo' and sill<1):
            ux = cx+sign*.198 if hero else cx
            knocker(m,ux,sill+(1.88 if hero else 1.686),.233,
                    .101 if hero else .064,rng.uniform(-.002,.002),hero)
        if hero:
            for j in range(5):
                stud(m,cx+(j-2)*.185,.241,sill+h*.954,.013,'Ouro')
            raised(m,finish,cx,sill+h*.956,field_w,.115,[(0,.188),(.01,.24)])

    if hero:
        # Arched tracery in the glazing above the double doors.
        for i in range(-4,5):
            px=x+w*.096*i
            dz=.22*(1-(.192*i)**2)**.5
            m.rod('Ferro',(px,-.185,sill+h+.01),(px,-.185,sill+h+dz),.007,5)
        m.arch('Ouro',x,-.201,sill+h,w*.5,.218,.008,.011,n=29)
