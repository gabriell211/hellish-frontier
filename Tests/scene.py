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
folders={name:'Meshes' for name in scene['meshes']}
for folder, file, required in [
    ('Campus','areas.json',{'Door','Range','Course','Urban','Plaza','Arena'}),
    ('Armory','arms.json',{'SMG','Silencer','Marksman','Workshop','Bot','Grip','Support',
        'Vest','Knife','KnifeHand','Medkit','Grenade','GrenadeHand','ThrowHand',
        *(prefix+code for prefix in ('Body','Mag') for code in ('07','09','12'))})
]:
    package=json.loads((field/folder/file).read_text())
    assert set(package['meshes'])==required
    for name in required:
        folders[name]=folder
        scene['meshes'][name]=package['meshes'][name]
    if folder=='Campus':
        source=(root/'Source/HellishFrontier/HFObstacles.inl').read_text()
        for block in package['walls']:
            assert ', '.join(f'{x:.5f}f' for x in block) in source
def check_horizon(data):
    # Measure texture pixels per radian in both tangent directions, using the
    # actual triangles delivered to both engines. Don't count the cap or seams.
    points = list(struct.iter_unpack('<8f',data))
    checks = 0
    for i in range(0,len(points),3):
        tri = points[i:i+3]
        spans = []
        for p in tri:
            x,y,z = p[:3]
            u,v = p[6:]
            if y>0 and abs(math.atan2(x,y))<.85 and .1<z/175<.57:
                spans.append((x,y,z,u,v))
            if z>174.99:
                assert v==0, 'Panorama reaches the zenith'
            if y<0 and abs(u-588/1774)<.01:
                assert abs(v-319/887)>.03, 'Duplicate sun on rear horizon'
        if len(spans)!=3:continue
        scale=[]
        for j,a in enumerate(spans):
            b=spans[j-1]
            du,dv=abs(b[3]-a[3]),abs(b[4]-a[4])
            if min(du,dv)<1.e-5:
                scale.append(math.hypot(1774*du,887*dv)/math.dist(a[:3],b[:3]))
        assert len(scale)==2 and min(scale)>.1 and max(scale)<1.05*min(scale)
        checks+=1
    assert checks>100

total = 0
for name,spec in scene['meshes'].items():
    raw = zlib.decompress((field/folders[name]/f'{name}.hfm').read_bytes())
    assert len(raw) == spec['bytes'] and len(raw)%96 == 0
    if name=='Hills':
        check_horizon(raw)
    count = sum(m['vertices'] for m in spec['sections'])
    assert count*32 == len(raw)
    for m in spec['sections']:
        assert m['material'] in scene['materials'] and m['vertices']%3 == 0
    if name not in ('Hills','Plate'):
        assert (field/folders[name]/f'{name}_AO.hfm').stat().st_size == count*3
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
assert png('Mantiqueira')[:2]==(1774,887)
for image in ('Nuvem','Cal'):
    png(image)
assert png('Contact') == (1024,2816,8,0)
assert png('Canopy') == png('Abrigo') == (512,1408,8,0)
assert png('Parking') == (116,184,8,0)
w,h,b,d=png('Runoff')
assert w==7 and 0<h<4096 and (b,d)==(8,2)
for name in ('Course','Range','Urban','Workshop','Arena'):
    assert png('Cover'+name)==(512,1408,8,0)
for i in range(7):
    assert png(f'Preview{i}')[:2]==(480,270)
for code in ('07','09','12'):
    assert png('HF'+code)==(576,210,8,6)
sounds={'Shot','Hit','ThreadOn','ThreadOff','Reload07','Reload09','Reload12','Clear','Final','Retry','Thunder','Shot07','Shot09','Shot12','Slide',
        'RainEaves','RainLeaves','TireLeak','GlassBreak','ArmorHit','KnifeSwing','Medkit','GrenadeThrow','GrenadeBounce','GrenadeBlast',
        *('Impact'+kind for kind in ('Stone','Metal','Glass','Wood','Leaf','Earth','Rubber','Cloth','Water')),
        *(f'Brief{i}' for i in range(7)),
        *(f'Step{floor}{i}' for floor in ('Wet','Dirt','Wood','Stone') for i in (1,2))}
audio_cpp=(root/'Source/HellishFrontier/HFAudio.cpp').read_text()
assert set(re.findall(r'ReadClip\(TEXT\("([A-Za-z0-9]+)\.wav"\)\)',audio_cpp))==sounds
samples=set()
for name in sounds:
    with wave.open(str(root/'Content/AudioPCM'/(name+'.wav'))) as wav:
        assert wav.getnchannels()==1 and wav.getsampwidth()==2 and wav.getframerate()==44100
        assert 0.3<wav.getnframes()/44100<8.0
        pcm=wav.readframes(wav.getnframes())
        assert len(pcm)+44==(root/'Content/AudioPCM'/(name+'.wav')).stat().st_size
        assert any(pcm) and pcm not in samples
        samples.add(pcm)
print(f"OK: {len(scene['meshes'])} meshes, {total} unique triangles, {len(scene['materials'])} materials, "
      f"{len(surfaces)} PBR sets, {len(sounds)} audio clips and six original targets.")
