"""Generate the same simplified body collisions for UE and WebAssembly."""
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def export(name,blocks):
    lines=['    {'+', '.join(f'{x:.5f}f' for x in block)+'},' for block in blocks]
    (root/'Source/HellishFrontier'/name).write_text('\n'.join(lines)+'\n')
base=json.loads((root/'Field/scene.json').read_text())
props=[[x,y,.9,.85] for x,y,h in base['boxes']]+[[x,y,1.8 if y<0 else 2.38,.52] for x,y in base['bags']]
props+=[[4.76,5.9,1.42,3.3],[-4.65,11.3,.34,.34],[4.75,22.3,.28,.28],
        [-4.68,24.47,.38,.56],[4.34,-5.04,.38,.54]]
export('HFProps.inl',props)
urban=json.loads((root/'Field/Campus/areas.json').read_text())
export('HFObstacles.inl',urban['walls'])
