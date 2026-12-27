"""São Bento. Original modular Portuguese façades, chapel and overhead lines.

World units are metres. In each local frame x runs along the front of the
building and positive y goes into the interior. The street faces world +Y.
Geometry is collected by material before committing it to the Blender scene.
"""
from collections import defaultdict
from math import ceil, cos, hypot, pi, sin, sqrt, tau
from random import Random

import bpy
from mathutils import Vector


class Mason:
    def __init__(self):
        self.batches = defaultdict(lambda: ([], []))
        self.rng = Random(3719)
        self.frame(0, 0)

    def frame(self, x, y, hand=0):
        self.ox, self.oy = x, y
        self.c, self.s = (0, hand) if hand else (1, 0)

    def emit(self, mat, points, faces):
        vertices, polygons = self.batches[mat]
        start = len(vertices)
        vertices.extend((self.ox + x*self.c - y*self.s,
                         self.oy + y*self.c + x*self.s, z) for x, y, z in points)
        polygons.extend(tuple(start+i for i in face) for face in faces)

    def finish(self):
        for mat, (verts, faces) in self.batches.items():
            name = 'Vila_' + mat
            mesh = bpy.data.meshes.new(name)
            mesh.from_pydata(verts, [], faces)
            mesh.materials.append(bpy.data.materials.get(mat))
            if mat.startswith('Bot_'):
                for face in mesh.polygons:
                    face.use_smooth = True
            mesh.update()
            obj = bpy.data.objects.new(name, mesh)
            bpy.context.collection.objects.link(obj)

    def box(self, mat, x, y, z, width, depth, height, slope=0, roll=0):
        w, d, h = width/2, depth/2, height/2
        self.emit(mat, [(x+i, y+j, z+k+j*slope+i*roll)
                        for k in (-h, h) for i, j in ((-w,-d),(w,-d),(w,d),(-w,d))],
                  ((0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)))

    def prism(self, mat, poly, y, depth):
        # Outline in the XZ plane, counterclockwise from the street.
        n = len(poly)
        faces = [tuple(range(n)), tuple(reversed(range(n, n*2)))]
        for i in range(n):
            j = (i+1) % n
            faces.append((j, i, i+n, j+n))
        self.emit(mat, [(x, yy, z) for yy in (y, y+depth) for x, z in poly], faces)

    def rod(self, mat, a, b, r, n=7, end=None):
        a, b = Vector(a), Vector(b)
        u = (b-a).normalized()
        v = u.cross(Vector((0,0,1)) if abs(u.z) < .96 else Vector((0,1,0))).normalized()
        w = u.cross(v)
        if end is None:
            end = r
        ring = [cos(i*tau/n)*v + sin(i*tau/n)*w for i in range(n)]
        faces = [(i, (i+1)%n, n+(i+1)%n, n+i) for i in range(n)]
        faces.extend((tuple(reversed(range(n))), tuple(range(n,n*2))))
        self.emit(mat, [p + scale*radial for p,scale in ((a,r),(b,end)) for radial in ring], faces)

    def profile(self, mat, x, y, z, rings, n=12):
        points = [(x+rad*cos((i+.5)*tau/n), y+rad*sin((i+.5)*tau/n), z+h)
                  for h,rad in rings for i in range(n)]
        faces = []
        for b in range(0,len(points)-n,n):
            for i in range(n):
                p, q = b+i, b+(i+1)%n
                faces.append((p, q, q+n, p+n))
        faces.extend((tuple(reversed(range(n))), tuple(range(len(points)-n,len(points)))))
        self.emit(mat, points, faces)

    def curve(self, mat, stations, r, n=4):
        # Cable, tube or ironwork with a continuous cross section.
        path = [Vector(v) for v in stations]
        points, faces = [], []
        axis = (path[1]-path[0]).normalized()
        side = axis.cross(Vector((0,0,1)) if abs(axis.z)<.95 else Vector((0,1,0)))
        for k,p in enumerate(path):
            direction = (path[min(k+1,len(path)-1)]-path[max(0,k-1)]).normalized()
            up = direction.cross(side).normalized()
            side = up.cross(direction)
            for i in range(n):
                points.append(p+r*(side*cos(i*tau/n)+up*sin(i*tau/n)))
                if k:
                    a, b = k*n+i, k*n+(i+1)%n
                    faces.append((a-n,b-n,b,a))
        self.emit(mat, points, faces)

    def arch(self, mat, xc, y, zc, rx, rz, thick, depth, start=0, sweep=pi, n=16):
        pts = []
        for k in range(n+1):
            t = start + sweep*k/n
            c,s = cos(t), sin(t)
            pts.extend(((xc+rx*c, y, zc+rz*s),
                        (xc+(rx+thick)*c, y, zc+(rz+thick)*s),
                        (xc+(rx+thick)*c, y+depth, zc+(rz+thick)*s),
                        (xc+rx*c, y+depth, zc+rz*s)))
        faces = []
        for i in range(0,4*n,4):
            for j in range(4):
                a,b = i+j, i+(j+1)%4
                faces.append((a,b,b+4,a+4))
        faces.extend(((3,2,1,0),(4*n,4*n+1,4*n+2,4*n+3)))
        self.emit(mat,pts,faces)

    def pot(self, x, y, z, scale=1):
        """Wheel-thrown clay with a patchy slip glaze and a tropical rosette."""
        # Use a separate stream so changing the planting does not move roofs.
        rng = Random(int((x+2*y+z+self.oy)*93831))
        spread = rng.uniform
        n = 20
        def thrown(mat, rings):
            self.profile(mat,x,y,z,[(h*scale,w*scale) for h,w in rings],n)
        thrown('Telha',[(0,.098),(.011,.113),(.026,.114),(.032,.11),(.148,.142),
                        (.217,.152),(.229,.159),(.236,.169),(.26,.171),(.269,.161),
                        (.268,.146),(.235,.143)])
        # Missing sections of the painted rim expose the underlying clay.
        for i in range(n):
            a = (i+.5)*tau/n
            b = a+tau/n
            if rng.random()<.14:
                continue
            lip = [(x+scale*w*cos(t),y+scale*w*sin(t),z+scale*h)
                   for h,w in ((.235,.171),(.258,.174),(.272,.161),(.271,.146))
                   for t in (a,b)]
            self.emit('Indigo',lip,[(0,1,3,2),(2,3,5,4),(4,5,7,6)])
            if i%2:
                self.emit('Cal',[(x+scale*.174*cos(t),y+scale*.174*sin(t),z+scale*h)
                                for t,h in ((a,.248),((a+b)/2,.236),(b,.248),((a+b)/2,.258))],
                          [(0,1,2,3)])
        thrown('Madeira',[(.238,.145),(.244,.141)])
        for k in range(13):
            t = k*2.4
            rho = scale*spread(.032,.135)
            w = scale*spread(.005,.017)
            px,py = x+rho*cos(t),y+rho*sin(t)
            pz = z+.243*scale
            self.emit(rng.choice(('Limo','Pedra','Casca')),
                      [(px+w,py,pz),(px,py+w*.7,pz),(px-w,py,pz),(px,py-w*.7,pz),
                       (px+w*.22,py,pz+w*.67)],[(i,(i+1)%4,4) for i in range(4)])

        for i in range(13):
            t = i*2.39996 + spread(-.19,.19)
            u = Vector((cos(t),sin(t),0))
            v = Vector((-sin(t),cos(t),0))
            up = Vector((0,0,1))
            p = Vector((x,y,z+.235*scale))+u*scale*spread(.012,.057)
            reach = scale*(.32-.018*i)*spread(.78,1.16)
            lift = scale*spread(.36,.55)
            fall = (.399-.029*i)*scale*spread(.75,1.23)
            turn = spread(-.26,.26)*reach
            width = scale*spread(.024,.042)
            pts,faces,mid = [],[],[]
            for j in range(8):
                s = j/7
                w = width*(.081+.925*sin(pi*s)**.62)*(1-.34*s)
                q = p + u*(reach*s) + up*(lift*s-fall*s*s) + v*(turn*s*s)
                side = v*w + up*(w*.32*cos(t+s*pi))
                center = q+up*(.23*w)
                pts.extend((q-side,center,q+side))
                mid.extend((center-v*w*.082,center+v*w*.082))
                b = 3*j
                if j:
                    faces.extend(((b-3,b,b+1,b-2),(b-2,b+1,b+2,b-1)))
            self.emit(rng.choice(('Bot_Mata','Bot_Verde','Bot_Musgo','Bot_Jade')),pts,faces)
            if i%2:
                self.emit('Bot_Oliva',[(a,b,c+.0014) for a,b,c in mid],
                          [(k,k+2,k+3,k+1) for k in range(0,14,2)])

    def door_furniture(self, x, sill, sign, w, ornate):
        cx = x+sign*.091
        h = sill+1.091
        # Punched escutcheon, lock, bosses and a bowed pull handle.
        self.box('Ferro',cx,-.226,h,.068,.054,.237)
        for delta in (-1,1):
            zz = h+.095*delta
            self.rod('Ferro',(cx,-.232,zz),(cx,-.257,zz),.046,10)
            self.rod('Ouro',(cx,-.256,zz),(cx,-.268,zz),.028,9,.019)
        self.curve('Ouro',[(cx+sign*.029*sin(t*pi),-.255-.056*sin(pi*t),h+.095*cos(pi*t))
                           for t in (0,.127,.246,.5,.754,.873,1)],.012,7)
        self.rod('Ouro',(cx,-.232,h-.186),(cx,-.246,h-.186),.028,10)
        self.rod('Vidro',(cx,-.246,h-.186),(cx,-.249,h-.186),.008,6)
        self.box('Vidro',cx,-.247,h-.196,.009,.004,.023)
        end = x+sign*(w*.5-.047)
        for alt in (.236,1.883):
            zz = sill+alt
            self.rod('Ferro',(end,-.235,zz-.052),(end,-.235,zz+.052),.017,6)
            self.box('Ferro',end-sign*.092,-.233,zz,.209,.014,.038)
            if ornate:
                for i in (.047,.172):
                    self.rod('Ouro',(end-sign*i,-.237,zz),(end-sign*i,-.246,zz),.009,6,.006)

    def shutter(self, x, y, sill, w, height, timber, ornate):
        """Single shutter leaf with individual louvers and a raised lower panel."""
        box = self.box
        top = sill + height
        box(timber,x,y,sill+height*.5,w,.061,height)
        for side in (-1,1):
            box(timber,x+side*(w/2-.038),y-.046,sill+height/2,.071,.036,height)
        for z in (sill+.052, sill+height*.445, top-.045):
            box(timber,x,y-.045,z,w-.10,.035,.085)
        box(timber,x,y-.045,sill+height*.22,w-.201,.03,height*.44-.203)
        blades = 9 if ornate else 6
        dy = (height*.555-.18)/blades
        for j in range(blades):
            z = top-.09-dy*(j+.5)
            box(timber,x,y-.057,z,w-.14,.052,dy*.64,dy*11)
        if ornate:
            for dz in (-.4,.4):
                box('Ferro',x,y-.078,sill+height*(.5+dz),w-.08,.022,.031)
                for t in (-.24,.24):
                    self.rod('Ouro',(x+w*t,y-.11,sill+height*(.5+dz)),
                             (x+w*t,y-.081,sill+height*(.5+dz)),.012,6)

    def opening(self, x, sill, w, h, door, trim, timber, opened=False, ornate=False):
        box, rod = self.box, self.rod
        z = sill+h/2
        # Deep painted casing with arched fanlight, keystone and projecting drip sill.
        box(trim,x,-.036,z,w+.34,.13,h+.2)
        box('Vidro',x,-.114,z,w,.045,h)
        for hand in (-1,1):
            dx = hand*w/2
            box(timber,x+dx,-.138,z,.087,.094,h+.04)
            box(trim,x+dx+.116*hand,-.09,z,.043,.053,h+.16)
            box(trim,x+dx,-.104,z-h/2+.076,.181,.13,.235)
        top = sill+h
        box(trim,x,-.117,sill-.036,w+.49,.32,.11)
        box('Pedra',x,-.087,sill-.118,w+.30,.222,.061)
        rise = .155 if w<1.4 else .22
        for finish,rad,dz,y in ((trim,w/2+.164,rise+.105,-.105),('Vidro',w/2,rise,-.15)):
            hood=[(x+rad*cos(i*pi/12),top+dz*sin(i*pi/12)) for i in range(13)]
            self.prism(finish,hood,y,.145)
        self.arch(timber,x,-.186,top,w/2,rise,.037,.075,n=12)
        box(timber,x,-.155,top,w,.086,.079)
        for k in (-.34,0,.34):
            rod(timber,(x,-.159,top),(x+w*k,-.159,top+rise*sqrt(1-4*k*k)),.014,4)
        if door:
            for sign in (-1,1):
                cx = x+sign*w*.25
                box(timber,cx,-.156,z,w*.5-.014,.066,h-.033)
                for row in range(3):
                    cz = sill+h*(row+.5)/3
                    for dz in (-1,1):
                        box(timber,cx,-.205,cz+dz*(h/6-.065),w*.5-.077,.052,.091)
                        box(timber,cx+dz*(w*.25-.061),-.205,cz,.059,.052,h/3-.09)
                    box(timber,cx,-.203,cz,w*.5-.24,.049,h/3-.263)
                self.door_furniture(x,sill,sign,w,ornate)
                box('Ferro',cx,-.204,sill+.08,w*.48,.035,.123)
        else:
            if opened:
                for delta in (-w*.25,0,w*.25):
                    box(timber,x+delta,-.165,z,.041,.055,h)
                for delta in (-h*.25,0,h*.25):
                    box(timber,x,-.166,z+delta,w,.055,.041)
            for sign in (-1,1):
                px=x+sign*(w*.75+.099 if opened else w*.246)
                self.shutter(px,-.148 if opened else -.164,sill+.025,w*.49-.014,h-.05,timber,ornate)
            if opened and ornate:
                self.pot(x-.131,-.264,sill+.04,.85)

    def chips(self, x, z, radius, rows):
        """Inset an irregular masonry patch in a cracked band of old mortar."""
        r = self.rng
        span = min(.31, radius*.153)
        for i in range(rows):
            f=(i+.26)/rows
            taper=span*(1-f*f)**.5*r.uniform(.76,1.18)
            center=x+.024*sin(i*1.35)
            zz=z+.099*i
            # The bedding fills every joint, with jagged edges under the plaster.
            patch=[(center+taper*a+r.uniform(-.031,.031),zz+.059*b+r.uniform(-.015,.015))
                   for a,b in [(-1,-1),(-.24,-1),(.4,-1),(1,-1),(1.07,0),(1,1),(.1,1),(-1,1),(-1.04,.15)]]
            self.prism('Reparo',patch,-r.uniform(.003,.005),.011)
            u=center-taper+.012
            while u<center+taper-.047:
                w=min(r.uniform(.176,.234) if i%2==0 or u>center-taper+.02 else .085,
                      center+taper-u-.01)
                h=r.uniform(.038,.045)
                face=[(u+w*a+r.uniform(-.006,.006),zz+h*b+r.uniform(-.006,.006))
                      for a,b in [(0,-.54),(.08,-1),(.31,-1),(.9,-.96),(1,-.8),(1,.64),(.92,1),(.35,1),(.05,.93),(0,.48)]]
                self.prism('Barro',face,-r.uniform(.0056,.008),.01)
                u+=w+.012

    def balcony(self, x, deck, width, ornate):
        b = self.box
        # Exposed joists, console brackets and fascia.
        b('Madeira',x,-.612,deck-.079,width+.055,1.25,.158)
        b('Pedra',x,-.633,deck+.022,width+.089,1.29,.064)
        count = ceil(width/.61)
        for i in range(count+1):
            cx = x-width*.485+width*.97*i/count
            b('Madeira',cx,-.631,deck-.201,.138,1.295,.161)
            b('Madeira',cx,-.377,deck-.426,.099,.678,.147,slope=-.856)
            b('Madeira',cx,-.075,deck-.548,.158,.148,.63)
        for z,sz in ((.133,.049),(.757,.034),(.981,.054)):
            b('Ferro',x,-1.224,deck+z,width,.054,sz)
            for k in (1,-1):
                b('Ferro',x+k*width/2,-.629,deck+z,.054,1.212,sz)
        count = ceil(width/.245)
        for i in range(count+1):
            cx=x-width/2+i*width/count
            post = .055 if i in (0,count) else .023
            b('Ferro',cx,-1.224,deck+.52,post,post,.976)
            if i<count:
                mid = cx + width/count/2
                self.arch('Ferro',mid,-1.239,deck+.845,width/count*.405,.085,.014,.026,sweep=tau,n=8)
                # Hand-forged scrolls curl inwards around a central brass rosette.
                if ornate or i%2:
                    for sign in (-1,1):
                        scroll=[]
                        for k in range(14):
                            t=k/13
                            a=1.61+t*7.57
                            rad=(1-.82*t)
                            scroll.append((mid+sign*.096*cos(a)*rad,-1.228,
                                           deck+.451+sign*.278*sin(a)*rad))
                        self.curve('Ferro',scroll,.009,4)
                    self.rod('Ouro',(mid,-1.212,deck+.45),(mid,-1.259,deck+.45),.026,8,.019)
                else:
                    self.arch('Ferro',mid,-1.239,deck+.445,width/count*.418,.275,.015,.026,sweep=tau,n=12)
            if i%3==0:
                for zz in (.176,.707):
                    self.box('Ferro',cx,-1.224,deck+zz,.043,.044,.052)
                    self.box('Ouro',cx,-1.224,deck+zz,.049,.049,.012)
        self.rod('Ferro',(x-width/2,-1.224,deck+1.01),(x+width/2,-1.224,deck+1.01),.033,9)
        if ornate:
            for direction in (-1,1):
                hx = x+direction*width*.312
                self.rod('Ferro',(hx,-1.263,deck-.173),(hx,-1.485,deck-.173),.016,6)
                for k in range(3):
                    a=k*tau/3
                    self.rod('Ferro',(hx,-1.485,deck-.184),
                             (hx+.141*cos(a),-1.485+.141*sin(a),deck-.682),.005,4)
                self.pot(hx,-1.485,deck-.889,.82)
        for side in (-1,1):
            cx = x+side*width/2
            for t in range(5):
                b('Ferro',cx,-.214*(t+1),deck+.546,.021,.021,.88)
            self.profile('Ouro',cx,-1.224,deck+1,[(0,.046),(.073,.059),(.154,.011)],8)
            self.pot(cx-side*.33,-1.01,deck+.061,1.17)

    def roof(self, x, y, width, depth, wall_top, pitch=.43, detailed=False):
        """Dual pitched roof. Raised clay covers sit over two continuous pans."""
        box, rod = self.box,self.rod
        half, cover = depth/2, width+.66
        reach = half+.65
        ridge = wall_top+half*pitch
        for s in (-1,1):
            box('Madeira',x,y+s*reach/2,ridge-pitch*reach/2-.083,
                cover-.045,reach,.144,slope=-s*pitch)
            box('Telha',x,y+s*reach/2,ridge-pitch*reach/2+.029,
                cover,reach,.092,slope=-s*pitch)
            box('Madeira',x,y+s*(reach-.166),ridge-pitch*(reach-.166)-.154,
                cover-.03,.081,.204)
            for i in range(int(cover/.47)):
                bx = x-cover/2+.23+i*.47
                box('Madeira',bx,y+s*(reach-.413),ridge-pitch*(reach-.413)-.203,
                    .113,.814,.141,slope=-s*pitch)
            for i in range(ceil(cover/.221)):
                cx = x-cover/2+.097+i*.221
                run = reach+self.rng.uniform(-.015,.065)
                # Flattened half-barrels with uneven eave ends.
                steps = 5 if detailed and s<0 else 3
                pts = []
                for j in range(steps+1):
                    a = pi*j/steps
                    for u in ((-run,.034) if s<0 else (-.034,run)):
                        pts.append((cx+.083*cos(a),y+u,ridge-pitch*abs(u)+.069+.083*sin(a)))
                self.emit('Telha',pts,[(2*j+3,2*j+2,2*j,2*j+1) for j in range(steps)])
                if s<0:
                    self.arch('Telha',cx,y-run-.015,ridge-pitch*run+.062,
                              .066,.069,.021,.083,n=4)
                if detailed and s<0:
                    for k in range(1,5):
                        d = run-k*.396
                        box('Telha',cx,y-d,ridge-pitch*d+.147,.115,.041,.026,slope=pitch)
            for side in (-1,1):
                box('Madeira',x+side*(cover/2-.023),y+s*reach/2,ridge-pitch*reach/2-.011,
                    .084,reach,.177,slope=-s*pitch)
        rod('Telha',(x-cover/2-.091,y,ridge+.123),(x+cover/2+.091,y,ridge+.123),.154,9)
        for side in (-1,1):
            xx=x+side*(width/2-.018)
            # Gable below the ridge.
            left, right = xx-.024, xx+.024
            self.emit('Cal',[(i,v,h) for i in (left,right) for v,h in (
                (y-half,wall_top-.12),(y+half,wall_top-.12),(y,ridge-.087))],
                [(2,1,0),(3,4,5),(0,1,4,3),(2,5,4,1),(0,3,5,2)])

    def sconce(self, x, z):
        self.box('Ferro',x,-.078,z,.143,.102,.31)
        self.rod('Ferro',(x,-.071,z+.09),(x,-.412,z+.22),.029,6)
        self.profile('Ferro',x,-.421,z,[(.025,.222),(.069,.231),(.195,.079),(.246,.034)])
        self.profile('Luz',x,-.421,z,[(-.129,.041),(-.075,.097),(.047,.097)])
        self.rod('Ferro',(x,-.421,z-.14),(x,-.421,z-.107),.061,7)

    def stone_course(self, x, front, top, length, depth, height, pitch, rng):
        """Cut stone with a worn leading arris, occasional spalls and narrow beds."""
        rand = rng.uniform
        count = max(2,round(length/pitch))
        unit = length/count
        cuts = [x-length/2] + [x-length/2+(i+rand(-.193,.193))*unit
                              for i in range(1,count)] + [x+length/2]
        for i in range(count):
            left = cuts[i]+rand(.0025,.006)
            right = cuts[i+1]-rand(.0025,.006)
            a = front+rand(-.003,.004)
            b = front+depth
            z = top + rand(-.0034,.0025)
            bevel = rand(.009,.016)
            corner = rand(.011,.029)
            broken = rng.random()<.34
            profile = [(left+corner,a),(right-rand(.018,.051),a),
                       (right,a+rand(.014,.038)),(right,b),(left,b),(left,a+corner)]
            if broken:
                chip = left+rand(.23,.79)*(right-left)
                profile[1:1] = [(chip-.047,a),(chip-.016,a+.003),(chip+.031,a)]
            n=len(profile)
            points=[]
            for j,(px,py) in enumerate(profile):
                inset = bevel if px==left else -bevel if px==right else 0.
                dz = rand(-.002,.002)
                nick = rand(.009,.021) if broken and j==2 else 0.
                points.extend(((px,py,z-height),
                               (px,py,z-bevel+dz-nick),
                               (px+inset,py+(bevel+nick if py<b else -bevel),z+dz)))
            faces=[tuple(range(3*n-3,-1,-3)),tuple(range(2,3*n,3))]
            for j in range(n):
                p,q=3*j,3*((j+1)%n)
                faces.extend(((p,q,q+1,p+1),(p+1,q+1,q+2,p+2)))
            self.emit('Pedra',points,faces)

    def steps(self, x, top, width, run, count, y=0, rails=False):
        rng=Random(int((self.oy+x+width)*31272))
        for i in range(count):
            height = top*(count-i)/count
            depth = run/count
            cy = y-(i+.5)*depth
            front = cy-depth*.5-.062
            # A recessed bed joins the risers without covering the stone joints.
            self.box('Pedra',x,cy-.006,(height-.021)*.5,width+.013*i,depth+.071,height-.021)
            self.stone_course(x, front, height, width+.09+.013*i, depth+.082,
                              top/count+.009, rng.uniform(.619,.872), rng)
        if rails:
            for sign in (-1,1):
                cx = x+sign*(width/2+.198)
                self.box('Pedra',cx,y-run/2,top*.32,.376,run,.34,slope=top*.65/run)
                for i,height in ((0,top+.379),(run,.433)):
                    self.box('Pedra',cx,y-i,height/2,.396,.381,height)
                    self.box('Cal',cx,y-i,height+.016,.478,.451,.092)
                    self.pot(cx,y-i,height+.07,1.31)

    def house(self, side, offset, y0, y1, wall, trim, timber, floors, door, n,
              balcony_bay=None, rise=.19, ornate=False):
        self.frame(side*offset,(y0+y1)/2,-side)
        width = y1-y0
        half = width/2
        top = floors*3.35+.216+rise
        depth = 5.5 if floors==2 else 4.8
        box = self.box
        box(wall,0,depth/2+.014,top/2-.072,width,depth-.028,top+.144)
        # A fine stucco skin retains short-range shading around mouldings.
        nx,nz=ceil(width/.137),ceil(top/.137)
        for i in range(nz):
            for j in range(nx):
                self.emit(wall,[((j+a)*width/nx-half,0,(i+b)*top/nz)
                                for a,b in ((0,0),(1,0),(1,1),(0,1))],[(0,1,2,3)])
        # Uneven repairs and flaking limewash along the damp course.
        rng=Random(int((y1+10)*159))
        for k in range(int(width*6)):
            cx=rng.uniform(-half+.08,half-.08)
            alt=rise+.24+rng.random()**3*.73
            wx=rng.uniform(.018,.128)
            wz=rng.uniform(.03,.17)
            polygon=[(cx+wx*cos(t*tau/11)*rng.uniform(.36,1.16),
                      alt+wz*sin(t*tau/11)*rng.uniform(.48,1.11)) for t in range(11)]
            self.prism(rng.choice(['Reparo','Pedra','Reparo','Limo']),polygon,-rng.uniform(.002,.005),.011)
        for k in range(int(width*.85)):
            cx=rng.uniform(-half+.3,half-.3)
            alt=rng.uniform(.76,top-.54)
            path=[(cx+rng.gauss(.0,.014)+.018*j,-.003,alt-.044*j) for j in range(rng.randrange(5,16))]
            self.curve('Pedra',path,.0023,3)
        if not ornate:
            self.chips(-half+.84,rise+.28,1.71,3)
        box('Pedra',0,-.066,.5*rise+.103,width+.065,.244,rise+.209)
        box('Pedra',0,-.124,rise+.203,width+.10,.192,.073)
        if ornate:
            # Ashlar at street level is darkened by rising moisture.
            h=(rise+.161)/2
            for level in range(2):
                self.stone_course(0,-.211,h*(level+1),width,.081,h-.008,
                                  .773 if level else .917,rng)
        for s in (-1,1):
            for px in (s*(half-.17),):
                box(trim,px,-.041,top/2,.32,.131,top)
                for dz in (.105,.33):
                    box('Pedra',px,-.085,dz,.43,.217,.215)
                for dz in (.114,.213):
                    box(trim,px,-.095,top-dz,.437,.232,.116)
        for level in range(floors):
            z = rise+level*3.35
            if level:
                box(trim,0,-.053,z-.052,width+.095,.204,.164)
                box(trim,0,-.092,z+.034,width+.173,.206,.039)
            for i in range(n):
                cx = (i+.5)*width/n-half
                tall = (level==0 and i==door) or (level==1 and i==balcony_bay)
                opened = not tall and (i+level*3+floors+side)%4==0 and width/n>=2.84
                self.opening(cx,z+.092 if tall else z+.908,1.367 if tall else 1.129,
                             2.284 if tall else 1.521,tall,trim,timber,opened,ornate)
                if tall and level==0:
                    if rise>.42:
                        self.steps(cx,rise+.056,2.44,min(offset-4.75,1.417),5,rails=True)
                    else:
                        self.steps(cx,rise+.053,1.76,.444,2)
                    self.sconce(cx+1.06,z+2.464)
                if tall and level==1:
                    self.balcony(cx,z,width/n*1.072,ornate)
            if ornate and level==0:
                for i in range(1,n):
                    cx = i*width/n-half
                    self.chips(cx,rise+.33,self.rng.uniform(.84,1.64),self.rng.randint(3,7))
                self.chips(-half+.73,2.53,1.05,3)
        box(trim,0,-.048,top-.23,width+.13,.19,.115)
        self.roof(0,depth/2,width,depth,top,detailed=ornate)
        self.frame(side*(offset+depth*.5),y0)
        box(trim,0,-.046,top-.216,depth+.068,.162,.122)
        if floors==2:
            box(trim,0,-.046,rise+3.311,depth+.068,.162,.122)
            self.opening(0,rise+4.234,1.169,1.432,False,trim,timber,True)
        self.opening(0,rise+.923,1.065,1.466,False,trim,timber)
        # A drainpipe exits through a swan-neck elbow and iron retaining straps.
        px=-side*(depth*.5-.213)
        self.rod('Ferro',(px,-.114,.252),(px,-.114,top-.26),.061,10)
        self.curve('Ferro',[(px,-.114,.31),(px,-.114,.219),(px,-.141,.147),
                            (px,-.205,.113),(px,-.314,.094)],.061,8)
        for height in (.358,1.547,top-.551):
            self.rod('Ferro',(px,-.114,height),(px,-.114,height+.039),.075,10)
            self.box('Ferro',px,-.056,height+.018,.206,.067,.044)
        self.box('Pedra',0,-.039,rise*.5+.081,depth+.071,.134,rise+.212)
        self.box('Pedra',0,-.051,rise+.183,depth+.098,.153,.095)
        self.chips(-side*(depth*.5-.539),rise+.312,1.41,4)
        if floors==2:
            # Small timber attic vent below the ridge.
            self.box('Madeira',0,-.052,top+.39,.744,.197,.58)
            self.box('Vidro',0,-.16,top+.39,.61,.062,.421)
            for k in range(6):
                self.box(timber,0,-.185,top+.211+k*.065,.647,.078,.042,slope=.55)

    def finial(self, x, y, z):
        self.box('Pedra',x,y,z+.106,.58,.58,.252)
        self.profile('Pedra',x,y,z,[(.229,.267),(.34,.173),(.489,.151),(.62,.23),
                                     (.703,.255),(.821,.2),(.935,.092),(.971,.134),(1.207,.008)])

    def cross(self, x, y, z):
        self.box('Ferro',x,y,z+.527,.087,.129,1.1)
        self.box('Ferro',x,y,z+.715,.622,.142,.083)
        self.profile('Pedra',x,y,z,[(0,.213),(.067,.199),(.326,.079)])
        for dx,dz in ((-.317,.715),(.317,.715),(0,1.1)):
            self.box('Ouro',x+dx,y,z+dz,.109,.14,.127)

    def tower(self):
        b,r,p = self.box,self.rod,self.profile
        x,y = 5.236,1.368
        b('Cal',x,y,4.24,3.036,3.056,8.572)
        for sign in (-1,1):
            xc = x+sign*1.233
            b('Pedra',xc,-.209,4.17,.397,.183,8.127)
            b('Pedra',xc,-.22,1.252,.517,.271,.563)
            b('Pedra',xc,-.219,7.931,.551,.322,.277)
        for z in (8.146,12.237):
            for h,ext,t in ((.015,3.19,.164),(.196,3.36,.193),(.313,3.617,.088)):
                b('Pedra',x,y,z+h,ext,ext,t)
        # Four real openings through the bell lantern.
        spring,base,rad = 10.847,8.47,.67
        for side in (-1,1):
            for dep in (-1,1):
                cx,cy = x+side*1.055,y+dep*1.055
                b('Cal',cx,cy,10.375,.808,.808,3.806)
                b('Pedra',cx+side*.237,cy+dep*.246,10.375,.362,.362,3.811)
                for zz in (8.625,12.026):
                    b('Pedra',cx+side*.203,cy+dep*.223,zz,.523,.523,.295)
            for rot in (0,1):
                xx,yy = (x,y+side*1.152) if not rot else (x+side*1.152,y)
                self.frame(xx,36+yy,rot)
                b('Cal',0,0,11.916,1.483,.628,.894)
                self.arch('Cal',0,-.311,spring,rad,rad,.189,.622,n=12)
                for i in range(12):
                    u,v = i*pi/12,(i+1)*pi/12
                    a,c = (rad+.141)*cos(u),(rad+.141)*cos(v)
                    self.prism('Cal',[(c,spring+.796*sin(v)),(a,spring+.796*sin(u)),
                                      (a,11.508),(c,11.508)],-.298,.594)
                for sign in (-1,1):
                    b('Pedra',sign*.749,0,(spring+base)/2,.184,.754,spring-base)
                    b('Pedra',sign*.749,0,spring,.341,.824,.181)
                self.arch('Pedra',0,-.374,spring,rad,rad,.16,.747,n=16)
                self.frame(0,36)
        b('Madeira',x,y,11.092,1.86,.278,.27)
        r('Ferro',(x,y,10.193),(x,y,11.195),.049)
        p('Ouro',x,y,9.397,[(0,.552),(.089,.523),(.204,.401),(.419,.336),
                            (.766,.271),(.864,.257),(.934,.156),(.945,.084)],20)
        p('Ferro',x,y,9.176,[(0,.05),(.061,.097),(.148,.056),(.392,.043)])
        for i in (-1,1):
            self.finial(x+i*1.334,-.022,12.567)
        b('Cal',x,y,12.888,2.065,2.065,.701)
        for k in range(4):
            a=tau*k/4
            r('Vidro',(x+.972*cos(a),y+.972*sin(a),12.943),
              (x+1.049*cos(a),y+1.049*sin(a),12.943),.19,12)
        p('Pedra',x,y,13.18,[(0,1.236),(.158,1.302),(.244,1.156),(.372,1.054)],8)
        cap=[(0,1.069),(.222,1.016),(.408,.943),(.681,.761),(.895,.552),(1.089,.226)]
        p('Ferro',x,y,13.529,cap,16)
        for k in range(8):
            a=tau*k/8
            self.curve('Ouro',[(x+r*cos(a),y+r*sin(a),13.529+h) for h,r in cap],.044,5)
        self.cross(x,y,14.563)

    def sacristy(self,side):
        """Finish the high side aisle, including its exposed sloping gable."""
        xc=side*5.642
        self.frame(xc,37.291)
        self.box('Cal',0,5.305,5.441,3.934,10.61,.719,roll=-side*.361)
        self.box('Pedra',0,-.038,5.894,4.172,.15,.131,roll=-side*.361)
        self.box('Pedra',side*1.727,-.023,3.064,.35,.221,4.703)
        self.box('Pedra',0,-.061,1.194,3.939,.181,.218)
        self.opening(side*.774,2.632,1.034,1.822,False,'Pedra','Madeira')
        for i in range(21):
            px=-2.004+i*.198
            z=6.185-px*.361*side
            self.rod('Telha',(px,-.408,z+.112),(px,10.872,z+.112),.064,6)
        # Side pilasters and high barred windows of the sacristy.
        self.frame(side*7.609,42.596,side)
        self.box('Pedra',0,0,.52,10.697,.24,1.075)
        for i in (-1,0,1):
            u=i*3.34
            self.opening(u,2.16,1.004,1.946,False,'Pedra','Madeira',True)
            for dx in (-.32,-.16,0,.16,.32):
                self.rod('Ferro',(u+dx,-.237,2.121),(u+dx,-.237,4.201),.019,6)
            self.box('Ferro',u,-.233,3.097,1.14,.048,.043)
        for i in range(4):
            u=(i-1.5)*3.334
            self.box('Cal',u,-.117,2.883,.408,.275,4.617)
            for z in (1.12,4.976):
                self.box('Pedra',u,-.144,z,.519,.399,.244)
        self.frame(0,36)

    def church_back(self):
        self.frame(0,48.34)
        self.c=-1
        self.box('Pedra',0,2.964,.503,15.37,6.01,1.006)
        self.box('Pedra',0,.267,1.037,15.44,.721,.186)
        for x in (-3.594,3.594):
            self.box('Pedra',x,.023,4.498,.454,.451,7.227)
            self.box('Pedra',x,0,1.423,.588,.522,.561)
        self.box('Pedra',0,.016,7.934,7.883,.429,.222)
        self.opening(0,1.161,1.448,2.294,True,'Pedra','Madeira')
        for x in (-2.273,2.273):
            self.opening(x,4.901,.933,1.779,False,'Pedra','Indigo')
            self.sconce(x*.59,3.23)
        self.steps(0,1.161,3.085,2.128,7,y=-.106)
        self.frame(0,36)

    def church(self):
        self.frame(0,36)
        b, r = self.box,self.rod
        # Front stair, lower terrace and two side sacristies.
        self.steps(0,1.078,5.491,2.159,7,y=-.253,rails=True)
        b('Pedra',0,3.031,.503,15.937,7.188,1.006)
        joints=Random(1861)
        for direction in (-1,1):
            for layer,pitch in enumerate((.721,.816,.734)):
                self.stone_course(direction*5.571,-.598,(layer+1)*.337,
                                  4.731,.12,.326,pitch,joints)
            self.stone_course(direction*5.571,-.631,1.08,4.787,.399,.066,.86,joints)
            # The short returned dado next to the church door.
            self.stone_course(direction*2.197,-.065,1.389,1.478,.111,.284,.48,joints)
        for side in (-1,1):
            xc = side*5.642
            b('Cal',xc,6.596,3.12,3.934,10.61,5.04)
            b('Telha',xc,6.45,6.185,4.727,11.05,.225,roll=-side*.361)
            b('Madeira',xc,1.006,6.048,4.707,.233,.188,roll=-side*.361)
            self.sacristy(side)
        self.church_back()
        self.frame(0,42.281,1)
        self.roof(0,0,11.125,7.547,8.037,pitch=.573)
        self.frame(0,36)
        b('Cal',0,6.114,4.27,7.691,12.22,8.119)
        for s in (-1,1):
            x=3.564*s
            b('Pedra',x,-.137,4.38,.648,.359,7.664)
            b('Cal',x,-.303,4.441,.412,.087,7.714)
            for z,w,h in ((1.127,.988,.157),(1.577,.82,.742),(2.014,.921,.139),
                          (7.422,.746,.11),(7.611,.838,.224),(7.789,1.004,.131)):
                b('Pedra',x,-.174,z,w,.442,h)
            self.finial(x,-.141,8.406)
        for z,w,h in ((7.891,8.062,.145),(8.043,8.343,.18),(8.217,8.551,.157),
                      (8.32,8.722,.069)):
            b('Pedra',0,-.056,z,w,.678,h)
        self.prism('Cal',[(-3.861,8.206),(3.861,8.206),(0,10.598)],-.166,1.272)
        for s in (-1,1):
            for h,deep,thick in ((.0,.655,.209),(.187,.714,.102)):
                b('Pedra',s*1.889,-.042,9.358+h,3.801,deep,thick,roll=-s*.598)
            self.arch('Pedra',s*3.168,-.39,8.601,.318,.318,.093,.227,sweep=tau)
            self.arch('Pedra',s*3.168,-.405,8.601,.106,.106,.09,.235,sweep=tau)
        for radius,y in ((.438,-.313),(.552,-.389)):
            self.arch('Pedra',0,y,9.142,radius,radius,.121,.224,sweep=tau,n=28)
        r('Vidro',(0,-.276,9.142),(0,-.151,9.142),.469,24)
        for k in range(3):
            a = k*pi/3
            dx,dz=.458*cos(a),.458*sin(a)
            r('Ferro',(-dx,-.319,9.142-dz),(dx,-.319,9.142+dz),.021,5)
        self.cross(0,0,10.607)
        for x in (-1.294,1.294):
            self.opening(x,5.172,1.097,1.64,False,'Pedra','Madeira')
            b('Pedra',x,-.187,7.24,1.664,.367,.107)
        self.opening(0,1.09,1.971,2.718,True,'Pedra','Madeira',ornate=True)
        for s in (-1,1):
            x=s*1.153
            for v in (.0,.169):
                b('Pedra',x+s*v,-.205,2.521,.127,.27,2.867)
            for z in (1.201,3.91):
                b('Pedra',x+s*.107,-.215,z,.446,.42,.279)
            b('Pedra',s*.802,-.221,4.416,1.615,.398,.158,roll=-s*.352)
            self.sconce(s*2.026,2.62)
        self.prism('Pedra',[(-1.578,4.057),(1.578,4.057),(0,4.662)],-.289,.411)
        self.tower()

    def lines(self):
        self.frame(0,0)
        r,b = self.rod,self.box
        poles=[(-4.65,11.3,6.831),(4.75,22.3,6.414),(-4.763,31.914,6.037)]
        for x,y,h in poles:
            r('Madeira',(x,y,-.093),(x,y,h),.117,9,.076)
            b('Madeira',x,y,h-.262,1.296,.099,.116)
            for z in (h-.442,h-.312,h-1.536,1.342):
                self.profile('Ferro',x,y,z,[(0,.128),(.057,.128)],8)
            for dx in (-.543,.0,.543):
                b('Ferro',x+dx,y,h-.136,.068,.068,.252)
                self.profile('Vidro',x+dx,y,h-.18,[(.0,.087),(.064,.082),(.096,.046),(.132,.098),(.165,.096)])
            offset = .989 if x<0 else -.989
            r('Ferro',(x,y,h-1.372),(x+offset,y,h-1),.041,7)
            self.profile('Ferro',x+offset,y,h-1.228,[(0,.298),(.048,.318),(.227,.084)])
            self.profile('Luz',x+offset,y,h-1.387,[(0,.073),(.072,.128),(.178,.128)])
            self.curve('Ferro',[(x+.316+.188*cos(t*tau/14),y-.099,h-.632+.413*sin(t*tau/14))
                                for t in range(15)],.012)
        segments = [((-5.17,5.59,6.742),poles[0],2), (poles[0],poles[1],2),
                    (poles[1],poles[2],2), (poles[0],poles[2],2), (poles[2],(-6.1,37,5.153),1)]
        for a,c,count in segments:
            for k in range(count):
                dx = .543*(k-1)
                sag=self.rng.uniform(.45,1.116)+(1.124 if a==poles[0] and c==poles[1] else 0)
                path=[]
                for i in range(17):
                    t=i/16
                    path.append((a[0]+dx+t*(c[0]-a[0]),a[1]+t*(c[1]-a[1]),
                                 a[2]-.045+t*(c[2]-a[2])-4*t*(1-t)*sag))
                self.curve('Ferro',path,.013 if k else .019,5)


def build():
    if not bpy.data.materials.get('FolhaVaso'):
        leaf = bpy.data.materials.new('FolhaVaso')
        leaf.diffuse_color=(.063,.167,.035,1)
        leaf.roughness=.45
    m = Mason()
    # Side of street, setback, start/end stations, wall, jambs, joinery,
    # storeys, entrance bay, bay count, balcony bay, plinth height, detail.
    for house in [
        (-1,5.15,-4.0,7.5,'Azul','Cal','Indigo',2,3,4,3,.181,True),
        (-1,6.25,8.17,15.87,'Cal','Ocre','Madeira',1,0,3,None,.306,False),
        (-1,5.82,16.22,23.55,'Ocre','Cal','Madeira',2,1,3,1,.258,False),
        (-1,6.44,24.73,33.1,'Cal','Pedra','Indigo',1,1,3,None,.754,False),
        ( 1,5.90,-4.0,9.3,'Ocre','Cal','Madeira',1,1,5,None,.752,True),
        ( 1,6.71,10.53,17.15,'Cal','Pedra','Indigo',1,0,2,None,.272,False),
        ( 1,5.17,17.54,25.84,'Azul','Cal','Madeira',2,1,3,0,.181,False),
        ( 1,5.78,26.06,33.7,'Ocre','Cal','Indigo',1,2,3,None,.402,False),
    ]:
        m.house(*house)
    m.church()
    m.lines()
    m.finish()
