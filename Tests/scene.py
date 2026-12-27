"""Validate the on-disk data consumed by the editor and by the web playtest."""
from pathlib import Path
import json, math, re, wave, zlib, struct

root = Path(__file__).resolve().parents[1]
field = root/'Field'
scene = json.loads((field/'scene.json').read_text())
assert scene['version'] == 1 and len(scene['plates']) == 6
modules = json.loads((root/'HellishFrontier.uproject').read_text())['Modules']
for item in modules:
    name = item['Name']
    assert (root/'Source'/name/(name+'.Build.cs')).exists()

layout = (root/'Source/HellishFrontier/HFLayout.inl').read_text()
coords = [[float(c) for c in v.split(',')] for v in re.findall(r'FVector\(([^)]+)\)',layout)]
assert coords == [[round(y*100,2),round(x*100,2),round(z*100,2)] for x,y,z in scene['plates']]
assert set(scene['meshes']) == {'Stands','Palms','Hills','Carbine','Village','Outpost','Plate','Pickup'}
total = 0
for name,spec in scene['meshes'].items():
    raw = zlib.decompress((field/'Meshes'/f'{name}.hfm').read_bytes())
    assert len(raw) == spec['bytes'] and len(raw)%96 == 0
    count = sum(m['vertices'] for m in spec['sections'])
    assert count*32 == len(raw)
    for m in spec['sections']:
        assert m['material'] in scene['materials'] and m['vertices']%3 == 0
    if name not in ('Hills','Plate'):
        assert (field/'Meshes'/f'{name}_AO.hfm').stat().st_size == count*3
    for v in struct.iter_unpack('<8f',raw):
        assert all(map(math.isfinite,v))
        assert .94 < v[3]*v[3]+v[4]*v[4]+v[5]*v[5] < 1.06, (name,v)
    total += count//3

def png(name):
    with (field/'Textures'/(name+'.png')).open('rb') as image:
        header=image.read(26)
        assert header[:8] == b'\x89PNG\r\n\x1a\n'
        return struct.unpack('>IIBB',header[16:])

surfaces = set(m['surface'] for m in scene['materials'].values()) - {''}
high_detail = {'Portal', 'Cedro', 'Coqueiro'}
assert high_detail <= surfaces, high_detail - surfaces
for tile in surfaces:
    w,h,b,d=png(tile+'_D')
    assert b==8 and d==6
    if tile in high_detail:
        assert (w,h) == (2048,2048), (tile,w,h)
    assert png(tile+'_N') == (w,h,8,2)
for image in ('Mantiqueira','Nuvem','Cal'):
    png(image)
assert png('Contact') == (1024,2816,8,0)
assert png('Abrigo') == (512,1408,8,0)
for name in ('Shot','Hit','Reload'):
    with wave.open(str(root/'Content/AudioPCM'/(name+'.wav'))) as wav:
        assert wav.getnchannels()==1 and wav.getsampwidth()==2 and wav.getframerate()==44100
        assert 0.3<wav.getnframes()/44100<1.5
print(f"OK: {len(scene['meshes'])} meshes, {total} unique triangles, {len(scene['materials'])} materials, "
      f"{len(surfaces)} PBR sets, three cues, six plate transforms.")
