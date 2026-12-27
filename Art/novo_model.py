"""Shared Blender helpers. Author in mm, commit as metric static meshes."""
import bpy
from mathutils import Vector as V, Matrix
from carbine import Part, X, Y, Z, engraving


def mat(name):
    return bpy.data.materials[name]


def rot(theta, axis='X'):
    return Matrix.Rotation(theta,3,axis)


class Model(Part):
    def box(self, key, at, size, edge=0, turn=None, steps=1):
        self.block(mat(key), at, size, edge, turn, steps)

    def pin(self, key, at, axis, r, depth, sides=16, bevel=0):
        self.disc(mat(key),at,axis,r,depth,sides,bevel)

    def pipe(self, key, a, b, r, sides=12, end=None):
        a,b = V(a),V(b)
        self.lathe(mat(key),a,b-a,[(0,r),((b-a).length,r if end is None else end)],sides)

    def rail(self, key, a, b, width, thickness, edge=0):
        a,b = V(a),V(b)
        v=b-a
        # Keep width on the XZ silhouette, including on inclined beams.
        z=v.normalized()
        x=(Y if abs(z.y)<.98 else X).cross(z).normalized()
        self.box(key,(a+b)*.5,(width,thickness,v.length),edge,
                 Matrix((x,z.cross(x),z)).transposed())

    def ring(self,key,center,axis,outer,inner,depth,bevel=0,n=32):
        a=depth*.5
        profile=[(-a,outer),(a,outer),(a,inner),(-a,inner)]
        if bevel:
            profile=[(-a,outer-bevel),(-a+bevel,outer),(a-bevel,outer),
                     (a,outer-bevel),(a,inner),(-a,inner)]
        self.lathe(mat(key),center,axis,profile,n,True)

    def screw(self,at,n,r=4):
        q=V(at)
        self.pin('Car_Carbon',q,n,r*1.26,r*.5,12)
        self.pin('Rebite',q+n*(r*.29),n,r,r*.35,12,r*.1)
        self.pin('Car_Barrel',q+n*(r*.5),n,.55*r,r*.11,6)

    def text(self,key,text,at,right,up,size,stroke):
        # The bench's seven-segment style 9 is a rotated 6.
        engraving(self,mat(key),text.replace('9',' '),at,right,up,size,stroke)
        for i,digit in enumerate(text):
            if digit=='9':
                center=V(at)+right*((i-(len(text)-1)/2)*size*.87)
                engraving(self,mat(key),'6',center,-right,-up,size,stroke)
