# Memória — inventário real e estimativa de projeto

## Atualização — Etapa 2.1

Asserts compilados para o alvo confirmaram ActiveAmmo=36 bytes, Explo=56 bytes, ponteiro=4 e double=8 com ABI m4-single. Não houve link do jogo, mapa ELF ou execução: nenhum pico RAM/VRAM/AICA foi medido. Archives GLdc/GLU em Debug ocupam 883.414/8.112 bytes em disco e não substituem os orçamentos abaixo. Ver [ETAPA_2_1.md](ETAPA_2_1.md) e etapa-2.1/logs/layout.log. Os números de residência continuam metas/estimativas.

2026-11-11. Inventário calculado diretamente da tag 0.9.16.1; nenhum ELF ou medição em execução. MiB = 1.048.576 bytes. RAM principal (16 MiB), VRAM (8 MiB) e AICA (2 MiB) são domínios separados.

## Dados observados e contas reproduzíveis

`python3 dreamcast/tools/audit_assets.py` gera ASSETS.csv, IMAGENS.csv, AUDIO.csv e CHAMADAS.csv. Só lê fontes/recursos e escreve os relatórios. ASSETS.csv inclui também documentação e Makefile.am; tamanho em disco não é residência.

| Inventário | Resultado |
| --- | ---: |
| Arquivos de data/ | 92; 1.450.775 bytes em disco |
| PNG | 65 |
| Todos os PNG em RGBA8888, dimensões originais | 1.762.244 bytes = 1,681 MiB |
| Todos os PNG com padding POT, 16 bits, nível base | 943.744 bytes = 0,900 MiB |
| WAV | 9, todos mono 22.050 Hz; mistura de 8 e 16 bits |
| PCM original, todos os WAV | 798.053 bytes = 0,761 MiB |
| WAV convertidos para saída SDL_mixer 22.050 Hz estéreo S16 | 1.935.168 bytes = 1,846 MiB (estimativa sem overhead) |
| Dois loops de música, PCM original | 461.314 bytes = 0,440 MiB |
| Sete efeitos, PCM original | 336.739 bytes = 0,321 MiB |

music_game.wav: 6,512 s, 287.194 bytes PCM; music_menu.wav: 3,948 s, 174.120 bytes. Portanto os exemplos provisórios de faixas longas não descrevem estes recursos. Carregamento completo pode ser adequado; streaming fica como opção para playlist/faixas maiores.

O CSV de imagens não inclui decodificação de chrome.jpg; seu arquivo consta no manifesto. Não foram localizadas chamadas ao JPEG no loader do jogo; não exigir decoder JPEG para um caminho não demonstrado. Nenhuma fonte está incluída: memória do futuro atlas ainda é reserva.

## Residência e picos

Global::createGame cria juntos menu, HUD, inimigos, munições, efeitos, jogador, power-ups e cenário. Texturas desses objetos permanecem ao alternar menu/jogo. GroundMetal::setVariation apaga texturas anteriores antes de carregar novas; só uma das três bases 256×256 é necessária por vez. GroundSea tem loader próprio, mas não é o cenário criado nesse fluxo. Não somar três bases como residência obrigatória.

Por outro lado, o loader não mantém cache por filename: enemyExplo.png é carregado duas vezes em Explosions.cpp; heroShields.png tem instâncias com IMG_BLEND2 e IMG_BLEND3; powerUpTex.png existe em PowerUps e Explosions, e heroAmmoFlash00.png também aparece em menu/HUD. Somar cada arquivo uma única vez não equivale à VRAM efetiva. Não mesclar texturas de alpha derivado diferente só para economizar memória.

Há NPOT real: powerUpTex.png mede 185×185. Padding para 256×256 exige ajustar UV; resampling muda pixels e precisa comparação visual. Checar todos os NPOT no CSV. Os valores POT não garantem compatibilidade do upload GLdc.

Image.cpp libera SDL_Surface depois do upload. Durante conversão, superfície original e convertida coexistem; GLdc/decoder também podem copiar dados. Maior PNG: bases 256×256, 256 KiB RGBA cada. Um scratch de 1 MiB é meta inicial razoável para conversão serial, não medição do pico. Image.cpp:113 contém `int w = tmp->w, h = tmp->w`: pressupõe imagem quadrada nos modos de alpha derivado; corrigir para altura real na adaptação e validar contra referência.

MenuGL carrega reflect com mipmaps e HUD carrega shields com mipmaps. Para cada nível calcular W×H×bytes; 4/3 é aproximação, sobretudo para texturas retangulares. Cache de texto, display lists, comandos/vértices e cópias internas GLdc ficam fora dos totais de PNG.

## Orçamento proposto para FASE 2

| RAM principal | Meta MiB |
| --- | ---: |
| Código, dados, KOS e bibliotecas linkadas | 3,0 |
| Entidades, agenda completa de ondas e pools | 2,0 |
| Buffers do renderizador e comandos | 2,0 |
| Decodificação/conversão serial de imagens | 1,0 |
| Cópias de áudio/mixer/streaming | 2,0 |
| Pilhas, filesystem, configuração, texto | 1,0 |
| Margem para picos e fragmentação | 5,0 |
| Total | 16,0 |

Isto distribui o limite, não prevê que o jogo consumirá exatamente 11 MiB antes da margem. O subtotal de áudio assume o custo do mixer estéreo em RAM principal, mesmo se um backend AICA posterior o reduzir. Imagens não devem permanecer integralmente em RAM depois do upload. Não embutir todo data/ em romdisk sem contabilizar duplicações.

| VRAM | Meta MiB |
| --- | ---: |
| Dois framebuffers RGB565 640×480 | 1,172 (1.228.800 bytes calculados) |
| Texturas do jogo, duplicações, mipmaps e atlas | 2,0 |
| Reservas PVR/driver/alinhamento | 1,828 (provisório) |
| Margem | 3,0 |
| Total | 8,0 |

2 MiB de texturas é meta conservadora em relação ao inventário de 0,900 MiB POT16, mas não limite matemático de residência. Formatos 4444 para alpha suave, 1555 só para alpha binário, 565 para opaco: validar qualidade por recurso. Não assumir que GLdc escolherá automaticamente esses formatos nem adicionar um Z-buffer desktop arbitrário ao orçamento PVR.

AICA: se converter todos os WAV para mono S16 na frequência original, os 483.792 frames somam 967.584 bytes = 0,923 MiB. Reservar inicialmente até 1,25 MiB para samples/alinhamentos e 0,75 MiB para driver, buffers e margem. Não enviar o conjunto estéreo do mixer (1,846 MiB) à AICA e assumir que caberá com o driver. Compartilhar samples entre as 15 sources; observar suporte a mono8 e conversões reais do backend.

## Estado dinâmico e lacunas

Ammo.h: ActiveAmmo possui sete floats e dois ponteiros: expectativa SH-4 ILP32 de 36 bytes. Explo tem dez floats, int age, float size e dois ponteiros: expectativa de 56 bytes. São contas de layout assumindo alinhamento de 4 bytes, não sizeof medido no alvo; allocator e listas adicionam custo. Mil tiros + mil efeitos seriam 92.000 bytes de payload, sem representar pico observado.

Pools de Ammo/Explosions crescem por new e retêm itens reciclados; não há teto fixo seguro dedutível só desses structs. ScreenItemAdd agenda inimigos antecipadamente e mantém dead pools. Instrumentar contagens e máximo residente por fase, incluindo a quarta, transições e partidas repetidas. A reserva de 2 MiB para entidades continua hipótese.

Após autorização: mapa do linker e tamanho das seções; depois heap livre/mínimo/maior bloco, memória de texturas e AICA, contagem de entidades e vazamentos. Medir menu, fases densas, chefes, game over, transições e reconexão de controle. Recursos pequenos favorecem viabilidade, mas não demonstram pico total nem velocidade de renderização.
