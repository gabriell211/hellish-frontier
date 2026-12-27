"""Quartz, gneiss banding and colonies of small crustose lichens, a 1.27 m tile."""
import numpy as np
import surfaces as s

s.rng = np.random.default_rng(12803)
size=1024
s.grid(size)
n, sat, g = s.noise, s.sat, s.grain
grain = .48*n(462) + .42*g + .21*n(179)
silt = .48*n(25) + .39*n(68) + .19*n(174) + .22*grain
seams = n(6,14) + .31*n(13,22) + .13*n(39) + .03*silt
hairline = sat(1.09 - 22*abs(seams)) * sat(.57*n(8)+.41*silt)
pebbles = sat(1.72*(n(188) + .38*grain - 1.22))
pitting = sat(1.98*(grain + .31*silt - 1.04))
outcrop = n(5) + .47*n(13) + .16*silt
lime = sat((outcrop + .52*silt - 1.56)*4)
moss = sat(1.82*(.56*n(8) + .44*silt + .29*grain - .82))
tone = (.694 + .042*outcrop + .038*seams + .063*silt + .058*grain
        + .128*pebbles - .13*pitting - .233*hairline + .13*lime - .19*moss)
depth = 1.28*outcrop + .59*seams + .39*silt + .23*grain + .21*pebbles - .53*pitting - .95*hairline
s.save('Cantaria',tone,depth,.64+.08*silt+.1*grain-.11*pebbles+.11*moss,size/2540,
       (1-.14*moss+.034*silt,1+.053*moss,1-.34*moss-.066*silt-.093*lime))
