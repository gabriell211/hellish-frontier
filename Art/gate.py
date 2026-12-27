"""South entrance of Serra do Sino. Uses Mason's existing material palette."""
from joinery import stud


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
        # Open timber leaves are folded back into the street against the wall.
        m.frame(2.87*side,-6.02,side)
        for j in range(14):
            box('PortaAzul',(j+.5)*.164*side,0,1.426,.161,.102,2.852)
        for z in (.214,1.31,2.53):
            box('Madeira',1.143*side,0,z,2.29,.135,.153)
            box('Ferro',.82*side,-.081,z,1.64,.041,.093)
            for j in range(5):
                stud(m,(.09+.354*j)*side,.103,z,.013)
        m.frame(0,-6.32)
        m.c=-1
    m.frame(0,0)
    m.rng.setstate(state)
