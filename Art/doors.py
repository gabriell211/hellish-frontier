"""Weathered, vertically sawn cedar and old blue enamel. 91 cm square tiles."""
import numpy as np
from scipy.ndimage import map_coordinates
import surfaces as s


def finish(blue):
    s.rng=np.random.default_rng(6139 if blue else 5740)
    size=2048
    s.grid(size)
    x,y,dust=s.x,s.y,s.grain
    noise,sat=s.noise,s.sat
    # Irregular cathedral grain and elliptic whorls around knots.
    annual=x+.0035*noise(7,3)+.0019*noise(18,5)
    dark=np.zeros_like(x)
    for a,b,r in zip(s.rng.uniform(.03,.97,8),s.rng.uniform(.1,.9,8),s.rng.uniform(.004,.016,8)):
        dx,dy=(x-a+.5)%1-.5,(y-b+.5)%1-.5
        rho=np.sqrt((dx+.156*dy)**2+(dy*.51)**2)/r
        annual+=dx*np.exp(-.13*rho*rho)*.77
        dark+=sat(1.4-rho)*(.78+.22*np.sin(19*rho))
    fibres=annual+.00042*noise(89,7)+.00009*dust
    early=np.sin(2*np.pi*137*fibres+noise(32,6)*2.1)
    striae=sat((early-.68)*4)
    def grain(num,ny):
        # Warp the fibre channels together, preserving seamless UV boundaries.
        return map_coordinates(s.rng.standard_normal((ny,num),dtype='f'),[ny*y,num*fibres],
                               order=3,mode='grid-wrap')
    lines=.44*grain(310,6)+.34*grain(681,17)+.18*grain(1024,42)
    low=grain(33,3)
    high=grain(831,97)+.38*dust
    pores=sat((-high-1.42)*2.94)
    checking=sat((-grain(539,7)-1.64+.3*noise(46,5))*4.)
    seams=sat((-grain(460,4)-2.05+.31*lines)*4)*sat(.82+.84*noise(36,9))
    stroke=noise(191,5)+.62*noise(433,26)
    mottled=.55*noise(10)+.32*noise(26)+.24*noise(81)+.23*noise(233)
    chip_noise=.51*noise(26,13)+.44*noise(60,44)+.38*noise(130,74)
    chip_noise+=.27*noise(327)+.14*noise(770)+.11*dust-.22*lines+.26*mottled
    erosion=chip_noise+.4*checking+.33*pores
    flake=sat((erosion-(1.48 if blue else 1.66))*6)
    ridge=sat((erosion-(1.24 if blue else 1.39))*4)*(1-flake)
    pigment=.035*stroke+.093*mottled+.032*lines+.018*dust+.009*high
    wood=.55+.067*low+.062*lines+.021*high-.055*striae-.36*dark-.18*checking-.106*pores
    if blue:
        # Remnants of iron oxide primer and light, sun-bleached wood underneath.
        red=.157+pigment*.73-.038*dark
        green=.289+pigment-.061*dark
        azure=.364+pigment*1.19-.057*dark
        value=np.stack([red,green,azure],axis=2)
        bare=np.stack([wood*1.10,wood*.91,wood*.708],axis=2)
        paint=(value+ridge[...,None]*np.array([.082,.06,.037],dtype='f'))
        rgb=paint+(bare-paint)*flake[...,None]
    else:
        red=wood*.884+.36*pigment
        rgb=np.stack([red,red*(.699+.048*mottled),red*(.484+.06*low)],axis=2)
        rgb+=flake[...,None]*np.array([.109,.141,.145],dtype='f')
    rgb*=1.-(.44*seams+.093*checking+.067*pores)[...,None]
    relief=.104*lines+.081*low+.048*early+.032*high-.072*pores-.19*checking-.54*seams
    relief+=.048*stroke+.073*ridge-.26*flake+.053*mottled+.013*dust
    rough=(.49 if blue else .585)+.073*mottled+.051*lines+.18*flake+.075*pores+.061*checking
    s.save('Portal' if blue else 'Cedro',np.ones_like(x),relief,rough,size/1820,
           tuple(rgb[:,:,i] for i in range(3)))


if __name__=='__main__':
    for enamel in (True,False):
        finish(enamel)
