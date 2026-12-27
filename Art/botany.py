"""Author PBR leaf lamina, bark and old fired-clay material maps."""
import numpy as np
import surfaces as s
s.grid(512)
x,y=s.x,s.y
grain=s.grain
blur=s.noise
# A waxy blade with a soft midrib, lateral veins and a net of tertiary veins.
side=abs(x-.5)*2
phase=8.2*y-1.83*side**1.5-.044*blur(4)-.04*np.sin(y*19)
lateral=np.exp(-460*np.sin(phase*np.pi)**2)
secondary=np.exp(-43*np.sin(phase*np.pi*4+.8*blur(14))**2)
spine=np.exp(-1550*(side+.001*blur(33))**2)
spots=np.clip((blur(39)+.29*grain-2.1)*1.35,0,1)
detail=blur(14)*.029+blur(68)*.036+grain*.019
flat=.727+detail+.119*spine+.056*lateral+.026*secondary-.086*side-.12*spots
s.save('Folha',flat,.046*spine+.013*lateral+.004*secondary+.036*detail,
       .364+.09*side+detail*1.56,4.45,
       (1+.4*spots+.057*y+.05*spine,1-.32*spots,1-.37*spots-.25*side))
# Vertical peeling bark ridges and lichen on damp tree trunks.
long=blur(65,8)+.56*blur(143,6)+.42*blur(13,3)
ridge=np.clip(-long+.38*blur(121),0,1)
bark=blur(32)*.49+blur(10,4)*.65+grain*.18
lichen=np.clip(blur(12)+.61*blur(39)+.14*grain-1.,0,1)
s.save('Casca',.69+.075*long+.09*bark-.15*ridge,.11*long+.135*bark+.071*ridge,
       .79+.067*bark,1.12,(1-.33*lichen,.95+.19*lichen,.81-.02*lichen))
fired=blur(6)+blur(16)*.6+blur(34)*.32
pores=blur(177)+grain*.57
flakes=np.clip(blur(38)+.21*pores-1.45,0,1)
s.save('Tijolo',.71+.083*fired+.055*pores-.22*flakes,.066*fired+.029*pores-.119*flakes,
       .74+.05*pores,1.95,(1,1+.21*flakes,1+.15*flakes))

# Coconut trunk. Shallow scars from old petiole sheaths spiral around the stem.
# The radius varies slowly, and the scar tissue is greyer than the cork.
s.grid(1024)
x,y,g=s.x,s.y,s.grain
warp = .048*blur(6,4) + .021*blur(17,9) + .008*blur(64,14)
phase = (y*9+warp+.063*blur(4,9))%1
edge = np.minimum(phase,1-phase)
scar = np.exp(-253*edge**2)
brow = np.exp(-164*(phase-.104)**2)
ridge = .44*blur(31,147)+.23*blur(132,28)+.44*g+.54*blur(72,71)
web = blur(15,4)+.82*blur(36,19)+.58*ridge
lichen = s.sat((web+.74*blur(7)-1.22)*2.)
tone = .699+.052*web+.088*ridge-.229*scar+.09*brow+.056*lichen
s.save('Coqueiro',tone, .25*ridge+.67*web-2.8*scar+1.6*brow,
       .774+.057*ridge,1024/1540,(1-.21*lichen,.94+.02*lichen,.89-.13*lichen))
