"""Serra field carbine. Render-only first-person prop, local axis +Y, origin at eye."""
from math import sin, cos, pi, tau, radians
from random import Random

import bmesh
import bpy
from mathutils import Matrix, Vector

X, Y, Z = (Vector(v) for v in ((1,0,0), (0,1,0), (0,0,1)))


def finish(name, color, metal, rough):
    mat = bpy.data.materials.get("Car_" + name) or bpy.data.materials.new("Car_" + name)
    mat.diffuse_color = (*color, 1.)
    mat.metallic, mat.roughness = metal, rough
    return mat


class Part:
    """Batch the little bevelled details into a few coherent rigid parts."""

    def __init__(self, name):
        self.name = "HF_" + name
        self.mesh = bmesh.new()
        self.mats = []

    def make(self, material, points, faces, bevel=0., steps=1, smooth=False):
        b = self.mesh
        if material not in self.mats:
            self.mats.append(material)
        idx = self.mats.index(material)
        verts = [b.verts.new(p) for p in points]
        polys = [b.faces.new([verts[i] for i in face]) for face in faces]
        bmesh.ops.recalc_face_normals(b, faces=polys)
        for poly in polys:
            poly.material_index = idx
            poly.smooth = smooth
        if bevel:
            edges = list({edge for v in verts for edge in v.link_edges})
            result = bmesh.ops.bevel(b, geom=verts + edges, offset=bevel, segments=steps,
                                     profile=.5, clamp_overlap=True, material=idx)
            for f in result["faces"]:
                f.material_index = idx

    def block(self, mat, center, size, bevel=0., rot=None, steps=1):
        a, b, c = (v * .5 for v in size)
        pts = [Vector((x, y, z)) for z in (-c, c) for y in (-b,b) for x in (-a,a)]
        center = Vector(center)
        self.make(mat, [center + (rot @ p if rot else p) for p in pts],
                  [(0,1,3,2),(4,6,7,5),(0,4,5,1),(1,5,7,3),(3,7,6,2),(2,6,4,0)], bevel, steps)

    def lathe(self, mat, center, axis, profile, sides=36, hollow=False):
        """A sequence of (axial position, radius) pairs, optionally a closed annulus."""
        axis = Vector(axis).normalized()
        u = (Z if abs(axis.z) < .95 else Y).cross(axis).normalized()
        w = axis.cross(u)
        center = Vector(center)
        rings = len(profile)
        circles = [u*cos(tau*i/sides)+w*sin(tau*i/sides) for i in range(sides)]
        verts = [center+axis*d+v*r for d,r in profile for v in circles]
        faces = []
        for k in range(rings if hollow else rings-1):
            a,b = k*sides, ((k+1)%rings)*sides
            for i in range(sides):
                j = (i+1)%sides
                faces.append((a+i,a+j,b+j,b+i))
        if not hollow:
            faces += [tuple(range(sides)), tuple(range((rings-1)*sides, rings*sides))]
        self.make(mat, verts, faces, smooth=True)

    def disc(self, mat, center, axis, r, length, sides=20, bevel=0.):
        a = length*.5
        profile = [(-a,r),(a,r)]
        if bevel:
            profile = [(-a,r-bevel),(-a+bevel,r),(a-bevel,r),(a,r-bevel)]
        self.lathe(mat, center, axis, profile, sides)

    def body(self, mat, profile, base_z=0, bevel=0):
        """Machined octagonal cross-sections running lengthwise."""
        vertices = []
        for y, x, h, c, offset in profile:
            vertices.extend((xx, y, base_z+offset+z) for xx,z in
                ((x,h-c),(x-c,h),(-x+c,h),(-x,h-c),(-x,-h+c),(-x+c,-h),(x-c,-h),(x,-h+c)))
        faces = [tuple(range(8)),tuple(range(len(vertices)-8,len(vertices)))]
        for ring in range(len(profile)-1):
            for i in range(8):
                j = (i+1)%8
                a = ring*8
                faces.append((a+i,a+j,a+j+8,a+i+8))
        self.make(mat,vertices,faces,bevel)

    def sweep(self, mat, profile, up=Z, sides=14, detail=2, wrinkled=False, seams=()):
        """Loft elliptical fabric sections along a spline."""
        rows = []
        data = [Vector(p) for p in profile]
        data = [data[0]] + data + [data[-1]]
        for i in range(1,len(data)-2):
            a,b,c,d = data[i-1:i+3]
            for j in range(detail):
                t = j/detail
                rows.append((2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t*t*t)*.5)
        rows.append(data[-1])
        verts, faces = [], []
        for i, row in enumerate(rows):
            center = Vector(row[:3])
            direction = Vector((rows[min(i+1,len(rows)-1)]-rows[max(i-1,0)])[:3]).normalized()
            right = direction.cross(up).normalized()
            local_up = right.cross(direction)
            for j in range(sides):
                a = j*tau/sides
                rumple = 1.
                if wrinkled:
                    rumple += .049*sin(6*a+.36*i) + .042*cos(4*a-.45*i)+.032*sin(5*a+1.7*i)
                verts.append(center+(cos(a)*right*row[3]+sin(a)*local_up*row[4])*rumple)
                if i:
                    k,l = i*sides+j, i*sides+(j+1)%sides
                    faces.append((k-sides,l-sides,l,k))
        faces += [tuple(range(sides)),tuple(range(len(verts)-sides,len(verts)))]
        self.make(mat, verts, faces, smooth=True)
        for index, trim in seams:
            profile = [(*verts[i*sides+index],.89,.89) for i in range(len(rows))]
            self.sweep(trim,profile,up=up,sides=6,detail=1)
            if not wrinkled:
                continue
            for j in range(1,len(rows)-1):
                a,b = verts[j*sides+index],verts[(j+1)*sides+index]
                tangent = (b-a).normalized()
                normal = (a-Vector(rows[j][:3])).normalized()
                left = normal.cross(tangent).normalized()
                rot = Matrix((tangent,left,tangent.cross(left))).transposed()
                self.block(trim,a+(b-a)*.42+left*2.1+normal*.08,((b-a).length*.64,.78,.83),
                           rot=rot@Matrix.Rotation(.26,3,'Z'))

    def commit(self):
        bm = self.mesh
        bm.normal_update()
        for e in bm.edges:
            if e.is_manifold and e.calc_face_angle() > radians(36):
                e.smooth = False
        bmesh.ops.scale(bm, vec=(.001, .001, .001), verts=bm.verts[:])
        mesh = bpy.data.meshes.new(self.name)
        for mat in self.mats:
            mesh.materials.append(mat)
        bm.to_mesh(mesh)
        bm.free()
        mesh.update()
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.collection.objects.link(obj)
        return obj


def build(split=False):
    steel = finish("Steel", (.079,.095,.105), .78,.36)
    barrel = finish("Barrel", (.038,.045,.051),.74,.39)
    edge = finish("Edge", (.20,.20,.18), .83,.30)
    web = finish("Webbing", (.171,.15,.086), .04,.72)
    polymer = finish("Polymer", (.115,.087,.055), .24,.55)
    brass = finish("Brass", (.54,.253,.058),.70,.36)
    white = finish("White", (.65,.65,.52),.12,.49)
    black = finish("Carbon", (.010,.013,.016),.22,.53)
    glove = finish("Glove", (.078,.076,.045), .09,.69)
    sleeve = finish("Sleeve", (.104,.118,.075), .02,.82)
    rng = Random(6313)

    def fastening(p, anchor, normal, size=4):
        anchor = Vector(anchor)
        p.disc(black, anchor,normal,size*1.24,1.8,16)
        p.disc(edge, anchor+normal*.95,normal,size,1.9,16,.45)
        p.disc(black, anchor+normal*1.91,normal,size*.54,.3,6)

    # Rigid casing. The broad bevels catch low-angle lighting.
    p = Part("Upper")
    p.body(steel, [(35,25,26,7,-2),(115,25,27,7,-1),(125,29,29,8,0),
                  (288,29,29,8,0),(305,25,26,7,3),(332,25,26,7,3)],-97,1.2)
    p.body(polymer, [(20,28,30,10,-2),(121,28,29,9,-1),(132,31,30,9,0),
                    (149,31,30,9,0)],-97,2)
    p.body(barrel, [(95,29,30,10,-2),(105,29,30,10,-1)],-97,.7)
    p.body(steel, [(139,29,31,10,0),(152,29,31,10,0)],-97,1)
    p.block(barrel,(0,222,-134),(52,165,33),4)
    p.block(polymer,(0,286,-153),(54,82,44),6)
    p.block(steel,(0,289,-174),(55,86,13),3)
    if not split:
        p.block(barrel,(0,302,-212),(42,68,105),4,Matrix.Rotation(.24,3,'X'))
        p.block(black,(0,313,-256),(46,70,15),3,Matrix.Rotation(.24,3,'X'))
    p.block(polymer,(0,151,-177),(38,56,107),7,Matrix.Rotation(-.31,3,'X'))
    p.block(steel,(0,211,-178),(17,80,9),2)
    p.block(steel,(0,242,-159),(17,6,38),2)
    p.block(black,(0,200,-160),(10,10,25),2,Matrix.Rotation(-.3,3,'X'))
    for sign in (-1,1):
        n = sign*X
        if not split:
            for j in range(4):
                p.block(polymer,(sign*20.7,272+14*j,-213),(3,7,63),1.1,Matrix.Rotation(.24,3,'X'))
        for j in range(5):
            p.block(black,(sign*18,144+5*j,-205+16*j),(3,43,4.5),.9,Matrix.Rotation(-.31,3,'X'))
        p.block(barrel,(sign*29,217,-95),(4,107,22),1.8)
        p.block(black,(sign*31,216,-95),(2,96,12),.8)
        p.block(steel,(sign*32,236,-95),(2,51,8),.8)
        p.block(polymer,(sign*31,219,-119),(6,104,16),2)
        for j in [178,260]:
            fastening(p,(sign*34,j,-119),n,3)
        p.block(barrel,(sign*31,199,-130),(6,30,12),1.2)
        p.disc(steel,(sign*35,185,-131),n,8,5,24,1)
        p.block(edge,(sign*39,181,-124),(4,10,23),1,Matrix.Rotation(.52,3,'X'))
        for j in range(4):
            p.block(black,(sign*41,177+2*j,-120-3*j),(1,9,1),0,Matrix.Rotation(.52,3,'X'))
        p.block(black,(sign*31,142,-94),(3,18,26),1.2)
        fastening(p,(sign*33,142,-94),n,5)
        for j in range(8):
            p.block(steel,(sign*30.5,111-6*j,-96),(1.5,2,25),.25)
    # Sight mounting track.
    p.block(barrel,(0,352,-66),(21,437,6),1)
    p.block(steel,(0,352,-62),(28,436,4),1)
    for j in range(44):
        p.block(steel,(0,138+j*9.98,-58.7),(28,6.1,5),1.15)
    for j in range(6):
        p.block(edge,(0,139.7+j*9.98,-56.18),(24,.35,.14))
    for j in (157,272,348,465,538):
        p.disc(black,(0,j,-59.98),Z,4,.4,12)
    # Worn finish on the shoulders of the receiver and rail edges.
    for side in (-1,1):
        for _ in range(23):
            y = rng.uniform(160,275)
            d = rng.uniform(.12,.85)
            p.block(edge,(side*(20+d),y,-67.92),(.33,rng.uniform(.48,3.8),.21))
        for _ in range(19):
            y = 138+rng.randrange(8)*9.98 + rng.uniform(-1.6,1.6)
            d = rng.uniform(.08,.87)
            p.block(edge,(side*(12.85+d),y,-56.15-d),(.37,rng.uniform(.5,2.2),.18),
                    rot=Matrix.Rotation(side*.785,3,'Y'))
    p.commit()

    # Forward shroud with inset vents and embossed side grips.
    p = Part("Forend")
    p.body(barrel, [(306,26,27,9,2),(557,26,27,9,2),(575,21,23,7,2)],-97,.8)
    p.body(steel, [(314,30,30,10,0),(333,30,30,10,0)],-97,1.2)
    p.body(polymer,[(334,28,28,9,1),(558,28,28,9,1)],-97,1)
    p.body(steel,[(554,29,30,9,1),(571,29,30,9,1)],-97,1)
    for sign in (-1,1):
        for j in range(8):
            y = 349+27*j
            rot = Matrix.Rotation(sign*radians(45),3,'Y')
            p.block(barrel,(sign*23.85,y,-72.35),(11.5,20,2.1),.8,rot)
            p.block(black,(sign*24.55,y,-71.65),(8.5,16,1.6),.7,rot)
            for k in range(2):
                p.block(steel,(sign*24.95,y-4+k*8,-71.25),(8,1.25,.78),.3,rot)
            p.block(barrel,(sign*28,y,-88),(1.5,20,10),.6)
        p.block(black,(sign*28,442,-109),(5,200,17),2)
        for j in range(17):
            p.block(steel,(sign*31,347+11.65*j,-109),(5,7,19),1.15)
        for y in (324,563):
            fastening(p,(sign*30,y,-92),X*sign)
            fastening(p,(sign*30,y,-113),X*sign,2.8)
    p.lathe(steel,(0,0,-97),Y, [(560,15),(597,15),(599,13),(624,13),(629,17),(637,17),
                                 (638,14),(641,14),(643,20),(690,20),(694,18)],28)
    p.lathe(black,(0,0,-97),Y,[(693,18),(699,17),(700,13),(700,6),(694,6)],32,True)
    for j in range(4):
        p.disc(barrel, (0,603+4*j,-97),Y,14.2,2.5,24,.35)
    for j in range(3):
        p.disc(edge if j==0 else barrel, (0,649+17*j,-97),Y,20.5,4,30,.65)
    p.block(barrel,(0,552,-52),(38,27,16),2)
    for sign in (-1,1):
        p.block(steel,(sign*16,552,-43),(6,16,17),2)
        fastening(p,(sign*19,552,-48),X*sign,4)
    p.commit()

    # The open sight is transparent along its entire optical axis.
    p = Part("Reflex")
    p.block(barrel,(0,268,-55),(51,77,15),2)
    p.block(steel,(0,268,-44.4),(48,76,11),2)
    p.block(black,(0,268,-37.5),(38,64,10),2)
    p.block(steel,(0,268,-30.6),(35,69,12),3)
    for side in (-1,1):
        p.block(steel,(side*23,267,-53),(12,65,17),1.6)
        for y in (245,287):
            fastening(p,(side*29,y,-53),X*side,5.25)
    p.lathe(barrel,(0,0,0),Y,[(220,32),(221,34),(232,34),(234,32),(242,32),
                              (244,34),(279,34),(285,30),(311,30),(314,28),
                              (314,25),(222,25),(220,26)],56,True)
    p.lathe(steel,(0,0,0),Y,[(220,32),(223,34.7),(230,34.7),(231,32),(231,31),(220,31)],56,True)
    p.lathe(black,(0,0,0),Y,[(219.2,31.15),(220,32.5),(222,32.5),(222,25),
                              (220,25),(219.2,26)],56,True)
    p.lathe(edge,(0,0,0),Y,[(219.1,31.55),(219.5,31.55),(219.5,31.1),(219.1,31.1)],56,True)
    p.lathe(steel,(0,0,0),Y,[(257,34.8),(259,35.5),(273,35.5),(275,34.8),
                             (275,32),(257,32)],44,True)
    p.lathe(steel,(0,0,0),Y,[(291,30),(293,32),(302,32),(303,30),(303,29),(291,29)],44,True)
    p.lathe(brass,(0,0,0),Y,[(304,30.5),(305,30.5),(305,29),(304,29)],44,True)
    for angle in [0,pi/2,pi,3*pi/2]:
        p.block(white, (28.3*sin(angle),219,28.3*cos(angle)),(.9,.3,2.4),
                rot=Matrix.Rotation(angle,3,'Y'))
    for n in (-X,Z,X):
        size = 1 if n == Z else .8
        at = Vector((0,265,0))
        p.disc(barrel,at+n*34,n,16*size,10,32,1)
        p.disc(edge,at+n*38.5,n,14*size,1.5,32)
        p.disc(steel,at+n*42,n,17*size,6,32,1)
        p.disc(black,at+n*45.1,n,13.2*size,.9,32)
        p.disc(steel,at+n*45.5,n,12.3*size,1,32)
        for i in range(28):
            a = tau*i/28
            delta = n.cross(Y)*cos(a)+Y*sin(a)
            rot = Matrix((delta,n.cross(delta),n)).transposed()
            p.block(barrel,at+n*42+delta*17*size,(1.3,1.8,5.5), .22,rot)
        p.block(brass,at+n*46.1,(size*12,1.4,.5),.14,Matrix((n.cross(Y),-Y,n)).transposed())
    p.block(steel,(0,230,34),(23,16,7),2)
    p.block(black,(0,221,34),(13,3,4),.6)
    p.block(brass,(0,219.35,34),(8,.7,1.65),.3)
    for side in (-1,1):
        fastening(p,(side*18,229,-45),-Y,2.6)
    # Outboard protector struts.
    for side in (-1,1):
        p.block(steel,(side*21,266,25),(12,63,8),1.9,Matrix.Rotation(side*.72,3,'Y'))
        p.disc(edge,(side*21,234,25),Y,2.3,1,12)
    for i in range(36):
        angle = tau*i/36
        if i%9 and not (2<=i<=6 or 30<=i<=34):
            p.block(edge,(28.7*sin(angle),219,28.7*cos(angle)),(.48,.26,1),
                    rot=Matrix.Rotation(angle,3,'Y'))
    for i in range(35):
        angle = rng.uniform(0,tau)
        p.block(edge,(32.35*sin(angle),219.87,32.35*cos(angle)),
                (rng.uniform(.35,1.9),.25,rng.uniform(.11,.58)),
                rot=Matrix.Rotation(angle,3,'Y'))
    coated_lens(p, steel, edge, black, brass, white, rng)
    p.commit()

    if not split:
        hands(glove,web,black,sleeve)


def hands(glove,web,black,sleeve):
    p = Part("Support")
    # Forearm: broad folds narrowing toward the webbed gauntlet.
    p.sweep(sleeve,[(-329,109,-270,66,61),(-298,146,-251,70,65),
                    (-268,182,-232,72,62),(-262,191,-227,65,59),
                    (-247,205,-218,68,64),(-240,215,-216,67,61),
                    (-218,232,-205,58,52),(-208,243,-201,64,55),
                    (-197,252,-197,60,54),(-172,272,-187,55,51),
                    (-159,284,-181,57,52),(-146,294,-176,49,45),
                    (-133,306,-172,54,47),(-120,316,-168,46,42),
                    (-110,323,-164,43,43),(-94,337,-157,39,38)],sides=32,wrinkled=True,seams=[(3,glove),(4,glove),(9,web)])
    # Cuff reinforcement and double seam.
    v = Vector((.74,.61,.29)).normalized()
    start = Vector((-120,316,-168))
    p.lathe(glove,start,v,[(-6,44),(-4,49),(6,48),(29,46),(31,43),(33,39)],36)
    p.lathe(web,start,v,[(-1,48),(0,50),(25,48),(27,46)],36)
    for shift in (2,23):
        p.disc(glove,start+v*shift,v,50.5-shift*.081,1.6,36,.6)
    axis = v.cross(Z).normalized()
    h = axis.cross(v)
    for shift in (5,20):
        for i in range(40):
            angle = tau*i/40
            d = -axis*cos(angle)+h*sin(angle)
            rot = Matrix((v,d.cross(v),d)).transposed()
            p.block(sleeve,start+v*shift+d*(50-shift*.081),(1.3,4.75,.95),0,rot)

    d = (axis*.65+h*.73).normalized()
    rot = Matrix((v,d.cross(v),d)).transposed()
    p.block(glove,start+v*12+d*49,(35,47,7),2.3,rot)
    p.block(web,start+v*12+d*53,(29,40,3),.95,rot)
    for i in (-1,0,1):
        p.block(glove,start+v*12+d*55+d.cross(v)*10*i,(14,4,2),.55,rot)
    # Supporting hand. Palm turns up into a cradle under the shroud.
    p.sweep(glove,[(-108,327,-163,34,34),(-86,345,-156,36,37),
                   (-66,365,-147,40,36),(-44,389,-142,42,34),
                   (-26,410,-140,40,27),(-8,424,-140,33,19),
                   (9,438,-139,25,13)],sides=24,detail=4,seams=[(1,web),(2,web)],wrinkled=True)
    p.sweep(web,[(-115,332,-139,22,11),(-86,358,-130,28,14),
                 (-69,373,-121,29,16),(-57,391,-115,25,15),
                 (-49,410,-114,21,13),(-45,425,-108,12,11)],sides=22,detail=4,seams=[(1,glove),(4,glove)],wrinkled=True)
    # Articulated fingers curled around the opposite side.
    for i in range(4):
        y = 394+i*20
        dt = 4 if i==0 else 0
        p.sweep(glove,[(-43,y,-146,10,12),(-17,y+1,-139,12,14),
                       (12,y+2,-138,11.8,12),(30,y+3,-134,11.3,11),
                       (40,y+4,-124,10.6,11),(42,y+4,-112,10.7,10),
                       (39,y+4,-98+dt,10.3,10),(36,y+4,-92+dt,6.8,6.6),
                       (35,y+4,-91+dt,2.6,2.5)],up=Y,sides=14)
        p.sweep(web,[(35,y+3,-131,6,3),(45,y+3,-125,7,5),(48,y+4,-115,7,5),
                     (47,y+5,-110,6,3)],up=Y,sides=12)

    # Thumb, joint reinforcement, and piping on the exposed back.
    p.sweep(glove,[(-64,364,-132,19,17),(-54,385,-110,19,20),
                   (-48,403,-94,17,17),(-45,420,-86,15.3,15.6),
                   (-42,438,-83,14.8,14),(-41,452,-80,15,14),
                   (-38,470,-79,13.4,13),(-36,477,-79,10,9),
                   (-35,481,-79,3,2)],sides=24,detail=5,seams=[(5,web),(10,web)],wrinkled=True)
    p.sweep(web,[(-67,380,-119,10,8),(-63,396,-103,9,10),
                 (-57,416,-91,10,8),(-56,422,-89,8,5)],
                 up=X,sides=14)
    p.sweep(web,[(-54,441,-84,8,3),(-53,452,-81,10,5),
                 (-51,466,-80,9,4),(-48,471,-81,6,3)],up=X)
    p.sweep(glove,[(-102,341,-122,3,2.5),(-86,352,-116,3,2.5),
                   (-74,366,-109,3,2.5),(-69,384,-108,3,2.5),
                   (-64,398,-96,3,2.5),(-56,409,-81,2,2)],
                   sides=8)
    for j in range(3):
        p.sweep(glove,[(-86+j*11,366+j*9,-149,7,5),(-81+j*11,378+j*9,-137,8,6),
                       (-76+j*11,387+j*9,-124,7,4)],up=X,sides=10)
    p.commit()

def engraving(part, mat, text, baseline, right, up, height, stroke):
    """Custom single-line strokes for tiny markings, independent of fonts."""
    paths = {
        'H':'0004 0222 2024', 'F':'000424 0222', 'X':'0024 0420',
        'R':'00041423221202 1220', 'S':'240402222000', 'A':'0003142320 0222',
        '0':'0004242000', '1':'03141410 0020', '2':'042422020020',
        '3':'04242000 0222', '4':'040222 2420', '5':'240402222000',
        '6':'240400202202', '7':'042410', '8':'0004242000 0222', '9':'200424202200',
        '-':'0222', ' ':''
    }
    normal = right.cross(up)
    for i, char in enumerate(text):
        local = Vector(baseline)+right*((i-(len(text)-1)/2)*height*.87)
        for polyline in paths[char].split():
            pts = [local+(right*(int(u)-1)+up*(int(v)-2))*height*.25
                   for u,v in zip(polyline[0::2], polyline[1::2])]
            for a,b in zip(pts,pts[1:]):
                direction = (b-a).normalized()
                rot = Matrix((direction,normal.cross(direction),normal)).transposed()
                part.block(mat,(a+b)*.5,((b-a).length+stroke,stroke,.15),rot=rot)


def coated_lens(p, steel, edge, black, brass, white, rng):
    """Curved optical stack with the central viewing cone left clear."""
    teal = finish("Optic", (.014,.104,.12), .84,.085)
    flare = finish("Flare", (.051,.267,.33), .78,.14)
    amber = finish("Amber", (.51,.271,.047), .77,.12)
    def ring(mat, a, b, r1, r2):
        p.lathe(mat,(0,0,0),Y,[(a,25.2),(b,25.2),(b,r2),(a,r1)],44,True)
    ring(amber,220.3,221.9,25,23.4)
    ring(flare,221.91,223.7,23.4,23.1)
    ring(teal,223.71,232,23.1,24.72)
    ring(black,232,235,24.72,24.73)
    # Coating changes with the angle of each curved optical element.
    ring(teal,235,245,24.72,22.65)
    ring(flare,245,246.2,22.65,22.34)
    ring(teal,246.2,249,22.34,22.5)
    ring(amber,249,251,22.5,22.62)
    ring(teal,251,259,22.62,24.76)
    ring(black,259,271,24.76,24.76)
    ring(amber,271,275,24.76,23.45)
    ring(teal,275,296,23.45,23.1)
    ring(flare,296,302,23.1,24.8)
    # Threaded exterior, interrupted by witness marks and a plate.
    for i in range(6):
        y = 232.2+i*1.78
        p.lathe(steel if i!=2 else edge,(0,0,0),Y,
                [(y,31.2),(y+.41,33.25),(y+.84,33.25),(y+1.16,31.2)],48,True)
    for y in (250,253,277,280):
        p.lathe(black,(0,0,0),Y,[(y-.3,33.5),(y,34.55),(y+.95,34.55),(y+1.2,33.5)],48,True)
    for i in range(13):
        angle = -.95-.055*i
        rot = Matrix.Rotation(angle,3,'Y')
        p.block(white if i%4==0 else edge,rot@Vector((0,226,34.77)),
                (.57,4 if i%4==0 else 2,.22),rot=rot)
    for side in (-1,1):
        p.block(steel,(side*28,251,-50),(4,42,12),1.4)
        for j in range(4):
            p.block(edge,(side*28,232+j*3,-48),(2,1,6),.28,Matrix.Rotation(.39,3,'X'))
    # Anti-slip cuts along the top turret.
    for i in range(28):
        angle = (i+.5)*tau/28
        tangent = Vector((-sin(angle),cos(angle),0))
        axis = Vector((cos(angle),sin(angle),0))
        rot = Matrix((tangent,Z,axis)).transposed() @ Matrix.Rotation(.24,3,'Z')
        p.block(steel if i%7 else brass,Vector((0,265,42))+axis*17.16,(.8,4.45,.67),0,rot)
    # A manufacturer plate inset into the saddle above the rail.
    p.block(steel,(0,226,-42),(25,3,8),1.2)
    p.block(black,(0,224.6,-42),(22,.6,5.5),.22)
    engraving(p, white, 'HF-07', (0,224.19,-42),X,Z,4,.53)
    for side in [-1,1]:
        p.disc(brass,(side*10,224.17,-42),Y,.67,.3,9)
    # Paint index stencils on the dial's oblique outer shoulder.
    for i, char in enumerate('RX-4'):
        angle = -.78+i*.14
        rot=Matrix.Rotation(angle,3,'Y')
        engraving(p,white,char,rot@Vector((0,218.99,28.50)),rot@X,rot@Z,2.95,.42)
    for i, char in enumerate('025'):
        angle = .49+i*.14
        rot=Matrix.Rotation(angle,3,'Y')
        engraving(p,white,char,rot@Vector((0,218.99,28.50)),rot@X,rot@Z,2.95,.42)

    # Individual scuffs and chipped enamel, mostly near raised edges.
    for i in range(80):
        angle=rng.uniform(-2.2,1.1)
        rot=Matrix.Rotation(angle,3,'Y')
        y=rng.choice([223.55,229.76,228.6])+rng.uniform(-.48,.48)
        p.block(edge,rot@Vector((0,y,34.71)),(rng.uniform(.22,1.7),rng.uniform(.12,.65),.18),
                rot=rot@Matrix.Rotation(rng.uniform(-.65,.65),3,'Z'))
    # A scattering of rain beads clings to the upper face of the optic.
    for i in range(48):
        angle=rng.uniform(-1.67,.52)
        y,base=rng.choice([(rng.uniform(224,229),34.69),(rng.uniform(245,278),34),
                           (rng.uniform(293,301),31.98)])
        axis=Vector((sin(angle),0,cos(angle)))
        r=rng.uniform(.17,.82)
        location=Vector((0,y,0))+axis*base
        p.lathe(steel,location,axis,[(-.21,r),(.28*r,r*.84),(.5*r,.55*r),(.61*r,.20*r)],7)
