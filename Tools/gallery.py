"""Pack the untouched captures from Tests/walk.cjs into one offline HTML file."""
from pathlib import Path
from base64 import b64encode
from html import escape
import sys

views = [
    ('Porta','Porta azul','Pintura gasta, painéis de madeira e aldravas'),
    ('Tronco','Coqueiro da picape','Relevo dos anéis e líquens'),
    ('Chuva','Pancada de chuva','Rajadas de vento e névoa na rua'),
    ('Gotas','Impactos na água','Reflexos e ondulações nas poças'),
    ('Capo','Capô da picape','Gotas no metal e na pintura descascada'),
    ('Respingos','Junto aos caixotes','A água atinge as tampas e as pedras'),
    ('Temporal','Beiral da casa azul','Sombra e chuva junto à sacada'),
    ('Cedro','Porta de cedro','Veios, almofadas e dobradiças'),
    ('Raizes','Pé do coqueiro','Raízes e fibras junto às pedras'),
    ('Casca','Casca do coqueiro','Cicatrizes das folhas antigas'),
    ('Campo','Campo de treino','Céu nublado · 6 alvos'),
    ('Entardecer','Fim de tarde','A mesma câmera, com sol baixo'),
    ('Vila','Rua da igreja','Entrada · modo de exploração'),
    ('Fachada','Casa azul','Venezianas, reboco e ferragens'),
    ('Jardim','Primavera em flor','Brácteas, nervuras e pétalas'),
    ('Pedras','Depois da chuva','Poça, juntas e musgo'),
    ('Picape','Picape','Metal exposto, grade e pintura oxidada'),
    ('Trincheira','Barricada','Fibras de juta, nós e costuras'),
    ('Caixas','Caixotes','Madeira, cintas e inscrições'),
    ('Sacada','Sobrado','Beiral, trepadeira e pintura gasta'),
    ('Beco','Beco','Tronco, argamassa e telhas'),
    ('Igreja','Fachada da igreja','Campanário e cantaria'),
    ('Escada','Escadaria','Juntas, lascas e marcas de umidade'),
    ('Retorno','Caminho de volta','Da igreja até o portão'),
    ('Entrada','Portão da vila','Telhas, dobradiças e puxadores'),
]

source=Path(sys.argv[1] if len(sys.argv)>1 else 'captures')
output=Path(sys.argv[2] if len(sys.argv)>2 else 'Serra-do-Sino.html')
page = """<!doctype html><html lang="pt-BR"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Serra do Sino · Hellish Frontier</title>
<style>
*{box-sizing:border-box}body{background:#111515;color:#fffaf1;margin:auto;max-width:1800px;font:16px Arial,sans-serif}
main{min-height:100svh;display:flex;flex-direction:column;justify-content:center;padding:0 3vw}
header,footer,nav{display:flex;align-items:center;justify-content:space-between;gap:1rem}
header,footer{padding:1.25rem 0}b{color:#ffbd37;letter-spacing:-.04em;font-weight:900;font-size:clamp(16px,2vw,25px)}
small,a,output{font:13px monospace;color:#c6ceca;letter-spacing:.08em}a{color:#ffbd37;text-underline-offset:5px}
button{cursor:pointer;font-size:26px;border:1px solid #667170;color:inherit;padding:.4rem .9rem;background:#1b2122}
button:hover,button:focus{background:#ffbd37;color:#121616}figure{margin:0}figure[hidden]{display:none}
img{display:block;object-fit:contain;width:100%;height:auto;max-height:calc(100svh - 215px);background:#0b1010;cursor:zoom-in}
img.inspect{position:fixed;inset:0;z-index:2;width:100%;height:100%;max-height:none;cursor:zoom-out}
figcaption{display:flex;align-items:baseline;flex-wrap:wrap;gap:.4rem 1rem;padding:1.1rem 0;border-bottom:1px solid #394340}
strong{font-size:clamp(18px,2vw,28px)}span{color:#c6ceca}output{color:#ffbd37}
@media(max-width:680px){header,footer{flex-wrap:wrap}header{gap:.4rem}nav{gap:.6rem}small,a,output{font-size:11px}img{max-height:65vh}button{padding:.25rem .72rem}}
</style>
<main>
<header><b>HELLISH FRONTIER</b><small>SERRA DO SINO &nbsp; / &nbsp; CAPTURAS WEBGL</small></header>
<section aria-live="polite">
"""
for i,(key,title,sub) in enumerate(views):
    data=b64encode((source/(key+'.png')).read_bytes()).decode('ascii')
    page+=f'<figure {"" if not i else "hidden"}><img alt="{escape(title)}" src="data:image/png;base64,{data}"><figcaption><strong>{escape(title)}</strong><span>{escape(sub)}</span></figcaption></figure>\n'
page+='''</section>
<footer><a id="save" download="Serra-01.png">Salvar PNG</a><small>Clique na foto para ampliar</small>
<nav><button id="prev" aria-label="Anterior">←</button><output></output><button id="next" aria-label="Próxima">→</button></nav></footer>
</main>
<script>
const all=[...document.querySelectorAll('figure')], save=document.querySelector('a');
let current=0;
function show(delta){
 const zoom=all[current].querySelector('img').classList.contains('inspect');
 all[current].hidden=true;
 current=(current+delta+all.length)%all.length;
 const photo=all[current].querySelector('img');
 all[current].hidden=false;
 photo.classList.toggle('inspect',zoom);
 const num=String(current+1).padStart(2,'0');
 document.querySelector('output').value=num+' / '+all.length;
 save.href=photo.src;save.download='Serra-'+num+'.png';
}
document.querySelector('#prev').onclick=()=>show(-1);
document.querySelector('#next').onclick=()=>show(1);
for(const photo of document.images)photo.onclick=()=>photo.classList.toggle('inspect');
document.onkeydown=e=>{
 if(e.key==='ArrowLeft')show(-1);
 if(e.key==='ArrowRight')show(1);
 if(e.key==='Escape')all[current].querySelector('img').classList.remove('inspect');
};
show(0);
</script></html>'''
output.write_text(page,encoding='utf-8')
