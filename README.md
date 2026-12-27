# Hellish Frontier • Serra do Sino

Um treino de tiro em primeira pessoa numa vila brasileira depois da chuva. O desafio é acertar seis placas laranja no menor tempo possível. O relógio começa com o primeiro movimento ou disparo. Cada carregador tem 12 tiros e o resultado mostra o tempo e a precisão.

![Chuva na entrada do treino, entre a casa azul e a igreja](Docs/Chuva.png)

*Captura da prévia WebGL com a interface oculta.* [Impactos na poça](Docs/Gotas.png) · [Capô molhado](Docs/Capo.png) · [Caixotes](Docs/Respingos.png) · [Porta azul](Docs/Porta.png) · [Tronco](Docs/Tronco.png) · [Nublado](Docs/Campo.png) · [Pôr do sol](Docs/Entardecer.png) · [Fachada](Docs/Fachada.png) · [Flores e folhas](Docs/Jardim.png) · [Degraus da igreja](Docs/Escada.png)

[Ver a chuva em movimento com som estéreo](Docs/Chuva-na-Serra.mp4?raw=1) · 4,95 s. O vídeo reúne 99 quadros da prévia WebGL em tempo simulado. A reprodução a 20 quadros por segundo não mede o desempenho do jogo.

## Novidades da versão 0.2

A porta azul sob a sacada tem aldravas, dobradiças com rebites e painéis de madeira com veios orientados por peça. Repare também na porta da igreja, nas raízes perto do beco e nas cicatrizes dos coqueiros. Os mapas de cor, rugosidade e relevo das duas madeiras e da casca têm resolução de 2048 × 2048.

O treino começa com a rua úmida e o céu fechado. Pressione **C** para ligar ou desligar a chuva. No navegador também há um botão de nuvem no menu. Durante o jogo, o céu, a visibilidade e o brilho das superfícies mudam gradualmente. Ao ativar o pôr do sol com **L**, a chuva cessa.

Para ver os impactos, escolha **Explorar a vila**, avance até a altura da porta azul, olhe para o reflexo da sacada nas pedras e aperte **C**. As gotas levantam respingos. Na prévia web, os anéis se abrem a partir do mesmo ponto e deformam o reflexo na poça. Suba o olhar até a picape para ver as gotas atingirem a lataria e os caixotes. Ao se aproximar da picape, gire a câmera para ouvir os pingos no capô mudarem de lado nos fones de ouvido.

## Jogar

**Explorar a vila** permite caminhar sem a arma, o painel e as placas. Experimente olhar de perto as venezianas azuis à esquerda, as flores junto à escada da direita e os blocos de pedra na entrada da igreja. O botão direito aproxima a vista.

| Controle | Ação |
| --- | --- |
| W A S D e mouse | Andar e olhar |
| Shift esquerdo e Espaço | Correr e pular |
| Botão esquerdo | Disparar. Segure para repetir |
| Botão direito | Mirar ou ampliar a vista na exploração |
| R | Recarregar |
| F | Reiniciar o treino na entrada |
| H | Alternar exploração e treino, zerando o placar |
| C | Ativar ou parar a chuva |
| Esc e L, na prévia web | Pausar e alternar entre céu nublado e pôr do sol |

### Unreal Engine 5.9 para PC

O projeto C++ para Windows inclui as malhas, os materiais de origem, os efeitos sonoros e o código do importador. A configuração de renderização usa DirectX 12, Shader Model 6, Lumen, Virtual Shadow Maps e TSR.

1. Instale a [Unreal Engine 5.9](https://www.unrealengine.com/news/unreal-engine-5-9-is-now-available), o Visual Studio com as ferramentas de desenvolvimento de jogos em C++ e o Windows SDK compatível com a versão da engine.
2. Extraia o projeto inteiro. Execute `Abrir-Unreal.cmd` para compilar o alvo HellishFrontierEditor e abrir o projeto. Para outra pasta de instalação, use `Abrir-Unreal.cmd "D:\Epic Games\UE_5.9"`.
3. Na primeira abertura, acompanhe o log de importação até `Serra assets ready` e aguarde a compilação dos shaders. O módulo SerraEditor lê `Field/scene.json` e gera os arquivos nativos em `Content/Serra/V02`.
4. Clique em **Play**. O mapa inicial Entry é vazio. O modo de jogo coloca os edifícios, a vegetação, os obstáculos, as luzes e os alvos ao iniciar a partida.

A versão 0.2 gera os arquivos em uma pasta própria na primeira execução e preserva os arquivos da versão anterior. A importação conserva os arquivos nativos existentes. Depois de alterar a arte de origem, feche o editor e mova a pasta gerada `Content/Serra/V02` para uma cópia de segurança fora do projeto antes de reabrir. Guarde eventuais edições manuais. Faça a primeira importação no editor antes de empacotar o jogo.

**Estado da versão 0.2** — O editor da Unreal não estava disponível no ambiente de testes. A compilação dos módulos da engine, a importação de arquivos .uasset e o desempenho no Windows ainda precisam de validação. Esta distribuição contém o projeto-fonte.

### Prévia jogável no navegador

Com Node.js 22 ou mais recente e npm, execute na pasta do projeto

```sh
cd Tools/Playtest
npm ci
npm start
```

Abra [localhost na porta 3000](http://localhost:3000/) com WebGL 2 e aceleração gráfica. O carregamento inicial transfere cerca de 145 MB. A prévia inclui controles de toque.

O navegador usa Three.js e as regras de pontuação e recarga de `HFDrill.h` compiladas em WebAssembly. Os dois caminhos leem a mesma geometria e as mesmas texturas. A prévia implementa iluminação própria, colisões simplificadas, reflexos, ondulações em poças, vento nas folhas e som estéreo de chuva. Na web, cada gota usa um mapa de alturas calculado na direção da chuva sobre as casas, a rua, o veículo e os obstáculos fixos. O código da Unreal calcula esses pontos por colisão com a geometria ao ativar a chuva pela primeira vez. As duas implementações lançam pequenas gotas a partir do contato e simulam a queda sob a gravidade. A Unreal também ajusta a neblina e os parâmetros de umidade nos materiais. As capturas mostram a prévia WebGL. O cenário é uma rua externa para um jogador, com vegetação estática na versão nativa.

## Arte e dados

- `Art/` contém os geradores da arquitetura, do veículo, da arma, da vegetação e dos objetos do treino. A geometria original foi construída em metros com o Blender.
- `Field/Meshes/` usa triângulos comprimidos com zlib. Cada vértice guarda oito números de 32 bits em little-endian, correspondentes a posição, normal e coordenadas UV. Os arquivos terminados em `_AO.hfm` guardam três bytes por vértice para oclusão e desgaste.
- `Field/Textures/` contém 16 conjuntos PBR. O sufixo `_D` indica a cor sRGB com rugosidade no canal alfa. O sufixo `_N` indica a normal em espaço tangente. `Cal.png` e `Mantiqueira.png` são imagens originais geradas com IA para o acabamento das paredes e a paisagem distante. As demais superfícies são procedurais.
- `Content/AudioPCM/` contém os três efeitos sintetizados para disparo, acerto e recarga.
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
blender -b -t 4 --python-exit-code 1 -P Art/bake.py
python Art/occlusion.py
python Art/shelter.py
python Tests/scene.py
```

## Verificação

O teste de dados verifica as malhas, normais, posições dos alvos, canais de textura e formatos de áudio. Os testes C++ das regras e da síntese estéreo de chuva são independentes da engine.

```sh
python Tests/scene.py
g++ -std=c++20 -Wall -Wextra -pedantic -Werror Tests/drill.cpp -o test-drill
./test-drill
g++ -std=c++20 -Wall -Wextra -pedantic -Werror Tests/rain.cpp -o test-rain
./test-rain
```

Se alterar as regras em C++, recompile `Tools/Playtest/drill.wasm` com Clang e LLD 19 usando o comando em [Tests/bridge.cpp](Tests/bridge.cpp). Para testar o navegador, mantenha o servidor da prévia ativo e execute em outro terminal na raiz do projeto.

```sh
npm install --no-save --package-lock=false playwright
npx playwright install chromium
node Tests/play.cjs
node Tests/weather.cjs
node Tests/walk.cjs
```

O teste de jogo controla o mouse e o teclado para verificar recarga, mira, contagem de acertos, reinício, pausa e controles de clima. O teste de chuva executa o código de trajetória no WebGL e compara cada ponto antes e depois do primeiro impacto, em áreas abertas e cobertas. O percurso captura 26 imagens de 25 vistas, incluindo as variações de clima e de iluminação, em `captures/` para inspecionar os materiais a cada revisão. As variáveis `CHROME_PATH`, `HF_SCREENSHOTS` e `HF_WIDTH` permitem escolher o navegador, a pasta e a largura das capturas.

As imagens `Gotas` e `Ondas` mostram a mesma poça em instantes diferentes. Para reunir as 25 vistas em uma galeria que funciona sem internet, execute `python Tools/gallery.py captures Serra-do-Sino.html` após o percurso. Use as setas para mudar de vista e clique na foto para ampliá-la.
