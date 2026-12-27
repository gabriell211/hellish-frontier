# Hellish Frontier • Serra do Sino

![Combate no pátio do arsenal](Docs/Combate.png)

**Circuito de treinamento para um jogador · versão 0.6.1**
[Jogar no navegador](https://hellish-frontier.vercel.app/) · [Ver a praça](Docs/Praca.png) · [Ver a bancada](Docs/Bancada.png)

Você começa no arsenal. Escolha uma arma no menu ou aproxime-se da bancada à esquerda e pressione **E**. Teste a arma nas três placas à direita. Para entrar em combate, siga em frente pelo portão **Arena**. Saia pelos fundos da oficina para chegar à praça e explorar as demais provas. Abra o mapa com **M** para conferir sua posição ou ir direto a um setor.

## Equipamento de combate

![Seleção de arma, colete, faca, kit médico e granada](Docs/Equipamento.jpg)

Selecione os itens junto da arma no menu web ou pressione **I** no arsenal. Também dá para usar **E** na bancada. Cada escolha fica salva no navegador ou no perfil local da Unreal. Os quatro itens vêm equipados na primeira partida. A atualização inclui a granada sem mudar as escolhas anteriores.

| Item | Comando | Efeito |
| --- | --- | --- |
| Colete | Automático | Absorve até 50 pontos de dano antes de perder vida. O escudo mostra o saldo. |
| Faca | Q | Golpe a até 2,1 m. Mire no robô ou em uma placa de prática da oficina. |
| Kit médico | X | Recupera até 40 de vida em 1,2 s. Uma dose por tentativa na arena. |
| Granada HF-04 | T | Um arremesso por tentativa na arena. A explosão alcança até 4 m e também pode atingir o jogador. |

No celular, toque no ícone da faca, da cruz ou da granada. Com a vida cheia o kit não é consumido.

[Ver o arremesso na arena](Docs/Granada-HF04.mp4?raw=1)

A granada quica no piso, nas paredes e nas caixas. A barra âmbar indica quanto tempo falta até a explosão. Se aparecer **GRANADA PERTO**, afaste-se ou procure uma das seis barricadas. Elas bloqueiam o dano tanto para você quanto para os robôs. O colete absorve o dano antes da vida. O arremesso não altera a precisão dos tiros. Recuar até a oficina encerra a tentativa e repõe a granada.

[Danos na caminhonete e nas paredes](Docs/Danos-na-vila.mp4?raw=1) · [Chuva e tiros na vila](Docs/Chuva-e-impactos.mp4?raw=1) · [Recarga e silenciador](Docs/Recarga-e-silenciador.mp4?raw=1) · [Vídeo do circuito](Docs/Circuito-Serra.mp4?raw=1) · [Passos e disparos](Docs/Passos-e-disparos.mp3?raw=1) · [Poças de chuva](Docs/Chuva-na-Serra.mp4?raw=1) · [Café](Docs/Cafe.png) · [Livraria](Docs/Leitura.png) · [Robô em combate](Docs/Rajada.png) · [Arsenal](Docs/Bancada.png)

As imagens e os vídeos são capturas do renderizador WebGL. Os vídeos usam passos de tempo fixos e não medem a taxa de quadros do dispositivo.

## As seis provas e o arsenal

| Tecla | Setor | Objetivo |
| --- | --- | --- |
| 1 | Vila | Acerte as seis placas da rua. Uma fica na sacada à direita. |
| 2 | [Estande](Docs/Range.png) | Acompanhe quatro alvos móveis em distâncias de 9, 15, 21 e 27 metros. |
| 3 | [Casario](Docs/Urban.png) | Aproxime-se da porta do café ou da livraria e pressione E. Entre, acerte as duas placas e faça o mesmo no outro salão. |
| 4 | [Pista](Docs/Course.png) | Pule a barreira com Espaço. Use E no muro, depois Ctrl antes de entrar sob a grade. Cruze a linha de chegada. |
| 5 | Mirante | Use a mira avançada e compense a queda e o vento. As placas ficam a 40, 70 e 100 metros. |
| 6 | Arena | Enfrente três ondas de dois, três e três robôs. Mude de posição após o aviso de mira. O grupo final tem blindagem dupla. |
| 7 | Arsenal | Teste a carabina HF-07, a submetralhadora HF-09 e o fuzil HF-12 nas três placas reutilizáveis da oficina. Use G, V e B para ajustar o equipamento. |
| 8 | Praça | Siga as placas ao longo da avenida de 140 metros. Cada portão leva a um setor. |

### Combate com robôs

A arena mede 18 × 32 m. Os robôs patrulham o pátio com as três armas da oficina. A carabina dispara duas vezes por rajada, a submetralhadora dispara quatro e o fuzil de precisão dá um tiro por vez. Os robôs gastam munição e precisam recarregar. Os tiros acertam a primeira superfície no caminho. As barreiras A2 e B2 têm 1,90 m de altura. As outras quatro têm 1,25 m e podem deixar a cabeça exposta.

Atravessar um portão a pé preserva a arma, os acessórios, as balas no carregador e a recarga em andamento. Os danos na rua e na caminhonete permanecem durante a caminhada. Voltar ao arsenal ou à praça recupera a vida. Reentrar na arena inicia outra tentativa a partir da primeira onda. No navegador, depois de ganhar uma medalha, escolha **Continuar a pé** para ficar no mapa ou **Próxima prova** para avançar diretamente.

A cronometragem começa na entrada a pé ou, ao acessar uma prova por atalho, com o primeiro movimento ou disparo. Na arena a contagem começa imediatamente. Uma prova concluída concede até 1.000 pontos. São 400 pela conclusão, até 300 pela precisão e até 300 pelo tempo. Na pista, a sequência correta garante os 300 pontos de execução. Bronze exige terminar a prova, prata exige 700 pontos e ouro exige 850. Os melhores tempos, pontos e medalhas persistem no navegador ou no perfil local da Unreal. O progresso é independente em cada dispositivo e versão. Você pode realizar as provas em qualquer ordem.

## Comandos

| Controle | Ação |
| --- | --- |
| W A S D e mouse | Andar e olhar |
| Shift, Espaço, Ctrl | Correr, saltar e deslizar |
| E | Escolher arma na bancada, abrir ou fechar a porta, escalar na pista |
| I | Abrir ou fechar a bancada no arsenal |
| Z, N, J, K | Equipar ou retirar colete, faca, kit médico e granada no arsenal |
| Q, X, T | Atacar com a faca, usar o kit médico ou arremessar a granada |
| M | Abrir o mapa e escolher um destino |
| Botões esquerdo e direito | Disparar e mirar |
| Roda do mouse com o botão direito pressionado | Aumentar ou diminuir o zoom nos rifles |
| R | Trocar o carregador depois de disparar |
| G, V, B | Alternar arma, óptica e silenciador |
| F | Reiniciar a prova selecionada |
| Enter | Avançar depois da vitória |
| H | Alternar exploração e treino na vila |
| C | Ligar ou parar a chuva |
| L | Alternar luz e clima até o ciclo automático |
| Tab | Guia de comandos na web ou painel de etapas e recordes na Unreal |
| Esc | Pausar a prévia web |

A roda altera o zoom em passos de 0,5×. Use **V** para alternar a óptica. Cada combinação de arma e óptica mantém o último ajuste durante a sessão. No celular, toque em **Mira** e depois em **−** ou **+**.

| Arma | Padrão | Avançada |
| --- | --- | --- |
| HF-07 | 1,5× a 4× | 2× a 6× |
| HF-09 | 1,45× fixo | 4,5× fixo |
| HF-12 | 2× a 6× | 3× a 10× |

Durante a partida, **R** faz a mão de apoio retirar o carregador e encaixar outro em 1,45 s. **B** monta ou remove o silenciador em 1,15 s, com duas giradas do pulso. O efeito sobre o disparo muda ao fim do movimento. Pausar interrompe o som e a animação até a retomada.

No celular, toque em **Vila** para abrir o mapa e escolher um setor. Todos os treinos ficam na mesma vila. Use o controle da esquerda para andar e arraste o cenário para mirar. O botão de interação muda perto das portas e dos obstáculos.

Os passos acompanham a distância percorrida. Na vila, caminhe com e sem chuva para ouvir a diferença nas pedras. Atravesse a porta do café para ouvir o assoalho. No estande, avance até a areia. Saltar interrompe os passos até o impacto da aterrissagem. O deslize tem um efeito de atrito próprio.

Para comparar os disparos, entre no arsenal com **7**, atire e alterne entre as armas com **G**. Cada uma tem seu próprio som e cadência. Use **B** para conferir o efeito do silenciador. Na [amostra de áudio](Docs/Passos-e-disparos.mp3?raw=1) a sequência é pedra seca, pedra molhada, madeira, terra, deslize, HF-07, HF-09 e HF-12.

Em **Entardecer**, olhe acima da torre da igreja. O horizonte acompanha a posição dos olhos. A projeção da serra preserva a escala local da imagem e mantém o sol na mesma direção da luz do cenário. As nuvens usam coordenadas próprias no alto da cúpula. Na web, os morros atrás da vila são gerados pelo shader.

O ciclo automático dura dois minutos. Na web o dia passa pelo entardecer, anoitece, tem uma pancada de chuva e clareia. Em **Tempestade**, há clarões de relâmpago e trovões com atraso. Para conferir os respingos, entre em **Explorar a vila**, avance até a porta azul e olhe para o reflexo da sacada nas pedras. Aproxime-se da picape com fones de ouvido para ouvir os pingos na lataria.

Na vila, pressione **C** e observe a água acompanhando os canais das telhas. Ao passar da borda, os fios se separam em gotas e respingam no próximo obstáculo. Nas plantas, a água se acumula nas pontas, pesa sobre as folhas e escorre. O som se desloca conforme a câmera gira entre os beirais, as plantas e a picape.

### Danos na vila

Escolha **1 · Vila** e inicie o treino. A caminhonete fica à esquerda, atrás do primeiro alvo. O modo de exploração mantém a arma guardada.

- Acerte a borracha de um pneu. O ar escapa por cerca de 1,8 s, a base alarga e o centro da roda baixa 11,7 cm. A suspensão inclina a carroceria para o lado dos pneus vazios. Um tiro no aro não fura o pneu.
- Atire no para-brisa na altura do encosto. Espere os cacos caírem e repita o tiro sem mover a mira. O disparo seguinte alcança o banco. O vidro traseiro, os espelhos e as lentes dos faróis e lanternas também quebram separadamente.
- Atire no reboco ao lado da porta azul. Os impactos deixam o centro escuro, as bordas lascadas e fissuras na superfície. Repetir o tiro no mesmo ponto alarga a marca. A parede permanece sólida.
- Use **F** para reiniciar a prova e restaurar a cena. Pausar ou trocar a arma preserva os danos. Só as placas e os robôs pontuam.

Na chuva, os respingos acompanham a posição da carroceria e as aberturas dos vidros. Madeira solta lascas, a lataria solta faíscas e um tiro em uma poça espirra água.

[Impactos na poça](Docs/Gotas.png) · [Capô](Docs/Capo.png) · [Caixotes](Docs/Respingos.png) · [Porta azul](Docs/Porta.png) · [Coqueiro](Docs/Tronco.png) · [Entardecer](Docs/Entardecer.png) · [Horizonte da serra](Docs/Horizonte.png)

## Unreal Engine 5.9 para PC

O projeto C++ para Windows inclui as malhas, os materiais de origem, os efeitos sonoros e o código do importador. A configuração de renderização usa DirectX 12, Shader Model 6, Lumen, Virtual Shadow Maps e TSR.

1. Instale a [Unreal Engine 5.9](https://www.unrealengine.com/news/unreal-engine-5-9-is-now-available), o Visual Studio com as ferramentas de desenvolvimento de jogos em C++ e o Windows SDK compatível com a versão da engine.
2. Extraia o projeto inteiro. Execute `Abrir-Unreal.cmd` para compilar o alvo HellishFrontierEditor e abrir o projeto. Para outra pasta de instalação, use `Abrir-Unreal.cmd "D:\Epic Games\UE_5.9"`.
3. Na primeira abertura, acompanhe o log de importação até `Serra assets ready` e aguarde a compilação dos shaders. O módulo SerraEditor lê `Field/scene.json`, `Field/Campus/areas.json` e `Field/Armory/arms.json` e gera os arquivos nativos em `Content/Serra/V03`.
4. Clique em **Play**. O mapa inicial Entry é vazio. O modo de jogo coloca os edifícios, a vegetação, os obstáculos, as luzes e os alvos ao iniciar a partida.

O importador separa a carroceria, oito peças de vidro e 21 formas do pneu, do cheio ao vazio. A cada disparo, a versão nativa atualiza a colisão da peça atingida. As novas malhas usam o prefixo `SM_Pickup` e as marcas de parede usam `M_HFCrater`.

O arsenal usa os modelos `SM_Vest`, `SM_Knife`, `SM_KnifeHand`, `SM_Medkit`, `SM_Grenade`, `SM_GrenadeHand` e `SM_ThrowHand`. Os modelos articulados usam os pacotes `SM_Body07/09/12`, `SM_Mag07/09/12`, `SM_Grip`, `SM_Support` e `SM_Silencer_Threaded`. O editor cria `SM_Hills_Panorama` e `M_Vista_Panorama` para o horizonte e preserva o par de arquivos original. A versão 0.4 usa as malhas novas com sufixo _Linked, as armas montadas SM_MountedBody07/09/12, SM_Arena e SM_Plaza na mesma pasta V03. A importação conserva os arquivos nativos existentes. Depois de alterar a arte de origem, feche o editor e mova a pasta gerada `Content/Serra/V03` para uma cópia de segurança fora do projeto antes de reabrir. Guarde eventuais edições manuais. Faça a primeira importação no editor antes de empacotar o jogo.

**Estado da versão 0.6** — O editor da Unreal não estava disponível no ambiente de testes. A compilação dos módulos da engine, a importação de arquivos .uasset e o desempenho no Windows ainda precisam de validação. Esta distribuição contém o projeto-fonte.

## Prévia jogável no navegador

Com Node.js 22 ou mais recente e npm, execute na pasta do projeto

```sh
cd Tools/Playtest
npm ci
npm start
```

Abra [localhost na porta 3000](http://localhost:3000/) com WebGL 2 e aceleração gráfica. O carregamento inicial transfere cerca de 190 MB. A prévia inclui controles de toque.

O navegador usa Three.js e a simulação C++ de `HFTraining.h` compilada em WebAssembly. A interface, as luzes e a detecção dos impactos são implementadas separadamente em cada plataforma. Os dois caminhos leem a mesma geometria e as mesmas texturas. A prévia implementa iluminação própria, colisões simplificadas, reflexos, ondulações em poças, vento nas folhas e som estéreo de chuva. Na web, cada gota usa um mapa de alturas calculado na direção da chuva sobre as casas, a rua, o veículo, as copas e os obstáculos fixos. O código da Unreal calcula esses pontos por colisão com a geometria ao ativar a chuva pela primeira vez. As duas implementações lançam pequenas gotas a partir do contato e simulam a queda sob a gravidade. A Unreal também ajusta a neblina e os parâmetros de umidade nos materiais. As capturas mostram a prévia WebGL. A vegetação nativa é estática. No mirante, ambas as versões percorrem a trajetória em trechos de três metros para encontrar o primeiro contato.

A web calcula o escoamento a partir da geometria de cada setor. `Art/runoff.py` grava as trajetórias em `Runoff.png` e combina as copas com a cobertura da vila em `Canopy.png`. O movimento da folha altera a posição de saída da gota. O ponto de chegada usa a planta em repouso. Os disparos usam a posição de repouso das plantas. O traçado dos tiros na caminhonete usa a geometria atual das rodas e dos vidros. A chuva combina o piso descoberto de `Parking.png` com uma nova projeção da caminhonete após os danos. O espaço para caminhar em volta da picape permanece o mesmo. Na web, as marcas acompanham as portas e ocupam até 128 posições na alvenaria e 56 nas demais superfícies. Ao atingir o limite, a marca mais antiga daquela categoria dá lugar à nova.

## Arte e dados

- `Art/` contém os geradores da arquitetura, do veículo, da arma, da vegetação e dos objetos do treino. A geometria original foi construída em metros com o Blender.
- `Field/Meshes/`, `Field/Campus/` e `Field/Armory/` usam triângulos comprimidos com zlib. Cada vértice guarda oito números de 32 bits em little-endian, correspondentes a posição, normal e coordenadas UV. Os arquivos terminados em `_AO.hfm` guardam três bytes por vértice para oclusão e desgaste.
- `Field/Textures/` contém 16 conjuntos PBR. O sufixo `_D` indica a cor sRGB com rugosidade no canal alfa. O sufixo `_N` indica a normal em espaço tangente. `Cal.png` e `Mantiqueira.png` são imagens originais geradas com IA para o acabamento das paredes e a paisagem distante. As demais superfícies são procedurais.
- `Content/AudioPCM/` contém os efeitos de disparo e acerto, três recargas e dois movimentos do silenciador, além de um trovão e dez falas de um instrutor fictício em português brasileiro. O Sound gerou a voz, o trovão, os passos, o deslize, os sons de manuseio e as bases para os nove sons de impacto, o vidro quebrando, o vazamento de ar e as duas camadas de chuva local. Os sons de tecido e das peças foram editados e alinhados às animações de recarga e do silenciador. Os três disparos do jogador são sintetizados por `Art/weapon_sfx.py`. As falas receberam cortes, equalização e um toque curto de rádio.
- As dependências da prévia incluem Three.js (MIT) e as famílias Barlow Condensed e IBM Plex Mono (OFL 1.1) via Fontsource.

As malhas, as texturas e o WebAssembly já vêm prontos. Para reconstruir a arte, use Blender 4.3.2 e Python com NumPy, SciPy, Pillow e embreex. Na raiz, execute na ordem abaixo.

```sh
python Art/surfaces.py
python Art/botany.py
python Art/coqueiro.py
python Art/doors.py
python Art/masonry.py
python Art/clouds.py
python Art/supply.py
python Art/patina.py
python Art/effects.py
python Art/weapon_sfx.py
blender -b -t 4 --python-exit-code 1 -P Art/bake.py
python Art/occlusion.py
python Art/shelter.py
blender -b -t 4 --python-exit-code 1 -P Art/bakeCampus.py
python Art/bakeCampus.py
blender -b -t 4 --python-exit-code 1 -P Art/armory.py
python Art/armory.py --shade
python Art/colliders.py
python Art/roofs.py
python Art/runoff.py
python Tests/scene.py
```

## Verificação

O teste de dados verifica as malhas, normais, posições dos alvos, canais de textura e formatos de áudio. Os testes C++ das regras e da síntese estéreo de chuva são independentes da engine.

```sh
python Tests/scene.py
g++ -std=c++20 -Wall -Wextra -pedantic -Werror Tests/drill.cpp -o test-drill
./test-drill
g++ -std=c++20 -Wall -Wextra -pedantic -Werror Tests/training.cpp -o test-training
./test-training
g++ -std=c++20 -Wall -Wextra -pedantic -Werror Tests/rain.cpp -o test-rain
./test-rain
g++ -std=c++20 -Wall -Wextra -pedantic -Werror Tests/vehicle.cpp -o test-vehicle
./test-vehicle
```

Se alterar as regras em C++, recompile `Tools/Playtest/drill.wasm` com Clang e LLD 19 usando o comando em [Tests/bridge.cpp](Tests/bridge.cpp). Para testar o navegador, mantenha o servidor da prévia ativo e execute em outro terminal na raiz do projeto.

```sh
npm install --no-save --package-lock=false playwright
npx playwright install chromium
node Tests/play.cjs
node Tests/campaign.cjs
node Tests/campus.cjs
node Tests/menu.cjs
node Tests/audio.cjs
node Tests/handling.cjs
node Tests/controls.cjs
node Tests/weather.cjs
node Tests/collision.cjs
node Tests/damage.cjs
node Tests/surfaces.cjs
node Tests/walk.cjs
node Tests/horizon.cjs
```

`Tests/campaign.cjs` percorre as seis provas e a oficina com a simulação e o traçado de raios reais. `Tests/menu.cjs` verifica o menu, as variações de clima, o equipamento, a passagem da pista pelo teclado e os resultados depois de recarregar. `Tests/audio.cjs` observa quais amostras são de fato tocadas pelo Web Audio. Para gerar as sete miniaturas com o próprio renderizador, execute `node Tests/previews.cjs`.

`node Tests/grenade.mjs` verifica os perfis salvos, o arremesso em diferentes intervalos de quadro e o dano da granada nas três ondas.

`Tests/handling.cjs` testa a roda do mouse, o carregador, o silenciador e os efeitos de áudio com WebGL. `Tests/controls.cjs` isola os comandos da renderização e verifica interrupções, retomada do áudio e a disposição dos controles de toque nas telas pequenas.

`Tests/collision.cjs` compara a consulta acelerada com a interseção padrão do Three.js, verifica uma porta móvel e testa o limite das marcas. `Tests/damage.cjs` verifica as quatro rodas, a inclinação, as aberturas dos vidros e a altura dos respingos. `Tests/surfaces.cjs` confere os disparos através do para-brisa e os materiais atingidos na versão WebGL e aceita `HF_SCREENSHOTS` para salvar os quadros de impacto.

O teste de jogo controla o mouse e o teclado para verificar recarga, mira, contagem de acertos, reinício, pausa e controles de clima. O teste de chuva executa o código de trajetória no WebGL e compara cada ponto antes e depois do primeiro impacto, em áreas abertas e cobertas. O percurso da vila captura 26 imagens de 25 vistas, incluindo as variações de clima e de iluminação, em `captures/` para inspecionar os materiais a cada revisão. As variáveis `CHROME_PATH`, `HF_SCREENSHOTS` e `HF_WIDTH` permitem escolher o navegador, a pasta e a largura das capturas.

Para recalcular apenas as coordenadas da serra em uma malha já existente, execute `python Art/horizon.py`. O teste `python Tests/scene.py` mede a proporção dos triângulos na região da paisagem. Para repetir a captura ultralarga no Linux, use `HF_WIDTH=1552 HF_HEIGHT=640 node Tests/horizon.cjs Serra Vale Topo Retorno`.

As imagens `Gotas` e `Ondas` mostram a mesma poça em instantes diferentes. Para reunir as 25 vistas em uma galeria que funciona sem internet, execute `python Tools/gallery.py captures Serra-do-Sino.html` após o percurso. Use as setas para mudar de vista e clique na foto para ampliá-la.
