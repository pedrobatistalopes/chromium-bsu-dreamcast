# VMU — 17/11/2026

Usuário testou a GDI hardware-perf-1 no Dreamcast físico: ainda cerca de 40 FPS, sem melhora significativa; desempenho permanece aberto. Pediu imagem no VMU e save compacto de pontuação. Implementado LCD 48×32 e ícone de save 32×32 a partir do PNG fornecido, sem alterar a imagem original. Save `CHROMIUM.SCO`: **2 blocos exatos**, cinco posições por nove dificuldades com datas e última pontuação/dificuldade, inclusive abaixo do ranking. Carrega no startup; salva após game over, sem inserir duas vezes ao reiniciar; falhas mantêm dados em RAM, com status no menu/game over. Não salva progresso/configurações. API KOS nativa com CRC, leitura de verificação e proteção de arquivos inesperados. Display só é enviado na conexão, sem escrita periódica de flash.

Artefato `build/chromiumV1.zip`. Build SH-4, testes host com backend/HiScore reais e flash/Maple simulados (ASan/UBSan), teste dos chefes e validações byte a byte das duas sessões GDI passaram. Não executado no VMU real nem Flycast; falta confirmar LCD/ícone, layout do aviso, dois blocos e persistência após reiniciar. Ver [VMU.md](VMU.md) e logs/previews em `docs/vmu/`. Chefes continuam com confirmação anterior positiva no hardware físico.

---

# Hardware real — desempenho, 17/11/2026

Usuário confirmou os três encontros de chefes OK no Dreamcast físico. Captura `IMG/DesempenhoHardwareReal.jpeg`: 40,0 FPS em gameplay; relato de 40 FPS ou menos e menu muito lento. Nova GDI `build/chromium-bsu-gdi-hardware-perf-1.zip`: matriz de reflexão preparada uma vez por mesh, remoção de matriz UV aplicada duas vezes por bind e GLdc local em RelWithDebInfo/NDEBUG/LTO, sem fast-math e sem strict aliasing. O wrapper KOS já adicionava O2 à build anterior; não alegar ganho de O0 para O2. Geometria, simulação e chefes preservados. Build SH-4, testes CPU e validações das duas sessões GDI passaram. Não há execução nem FPS medido desta nova build. Próximo passo é comparação manual no mesmo hardware, menu e gameplay. Ver [HARDWARE_PERF_1.md](HARDWARE_PERF_1.md).

---

# Chefe com posição infinita — 16/11/2026

Serial do usuário confirma Boss00 agendado em 11141 e ativo aos 127 passos, com `pos=0.38,inf`, dano -10000. A fila esvaziou porque o chefe foi liberado, não porque faltava conteúdo. A posição Y infinita explica o desaparecimento. A origem exata do primeiro valor não finito ainda não foi capturada.

Boss00/Boss01 agora usam constantes float e sinf/fabsf em seus cálculos, coerentes com o estado de gameplay float e a ABI SH-4 `-m4-single`. O código anterior gerava várias conversões e trocas de FPSCR entre precisão simples/dupla; a inspeção do novo objeto confirma que move() de ambos não contém fcnvsd/fcnvds. Esta é uma correção candidata para o problema numérico, sem alegar comprovação no SH-4. Não há teleport/reset para mascarar posições inválidas, nem mudanças nos agendamentos, dano ou conteúdo das fases.

Novo log `[boss-motion]` aos passos 1/10/30/60/120 e no primeiro estado inválido, com posição, skill, speed e validade. Enviar junto de `[progress:boss]` após testar. Teste host extrai os corpos reais de move() dos dois arquivos: `python3 dreamcast/tools/check_boss_motion.py`; 640000 passos, habilidades 0.5/1/1.5/1.9 e posições verticais da nave -8/-3/3/8. Verifica posições finitas e limites X; entrada na tela é exigida quando a nave está na metade inferior (a perseguição original depende da posição da nave). Passou com UBSan. Este teste não reproduz o infinito da build SH-4 anterior e não valida o transporte/execução SH-4.

Build/link SH-4, GDI e validações byte a byte das duas sessões passaram; ZIP verificado: `build/chromium-bsu-gdi-boss-float.zip`. Nenhuma execução do Flycast por nós. Áudio, HUD e menu preservados.

---

# Menu e progressão — 16/11/2026

Usuário confirmou HUD/molduras corrigidos. `IMG/MenuLento.png` mostra ~11,8 FPS no Flycast; `IMG/NãoApareceMaisNada acho que é chefe.png` está pausada, sem inimigos visíveis, ~50 FPS. Chefes Boss00/Boss01 estão compilados, têm factory, texturas e são agendados no código original. Há 3 sequências selecionadas por `(gameLevel-1)%3`, repetidas com dificuldade crescente; loadLevel4 existe mas é inalcançável no original. Não alterar para %4 sem decisão de design. A fase 1 agenda o chefe perto do final de ~12000 passos (~4 min a 50 Hz). A captura não identifica o gameFrame nem a fase.

Corrigida a atualização de `game->fps` no laço Dreamcast: antes só a cada 3000 apresentações (cerca de 4 min a 12 FPS), agora a cada 50, independentemente dos logs longos. O menu original usa esse valor para trocar o título completo pelo modelo fino abaixo de 30 FPS. Não há benchmark novo; o custo restante da geometria/reflexão não foi otimizado nesta rodada.

Incluído `[progress]` a cada 500 apresentações durante gameplay sem pausa: fase, frame, inimigos ativos, inimigos na fila, frame do próximo inimigo e do chefe (-1 significa ausente na fila). `[progress:boss]` informa posição, dano e idade de chefes ativos. A fila e os tempos originais foram preservados; ainda não há causa confirmada para a ausência de inimigos. Para investigar, executar a nova build até o trecho e enviar essas linhas do serial, além da fase/tempo aproximado. Não houve execução do Flycast por nós.

Build/GDI e validações de ambas as sessões passaram. Artefato `build/chromium-bsu-gdi-menu-progress.zip`, com GDI e três faixas. Áudio e correção de filtro do HUD mantidos.

---

# Atualização — filtro do HUD, 16/11/2026

Usuário confirmou música e efeitos OK. As novas imagens marcadas em `IMG` mostram molduras laterais e prismas azul/vermelho ainda ausentes. Todos usam `shields.png`. O filtro anterior `GL_LINEAR_MIPMAP_LINEAR` seleciona apenas `TRILINEAR2` no GLdc local; foi trocado, somente para essa textura no Dreamcast, por `GL_LINEAR_MIPMAP_NEAREST` (bilinear com mip mais próximo). Hipótese consistente com os desenhos ausentes, ainda sem confirmação visual da nova build.

Build/GDI e validações de ambas as sessões passaram. Testar `build/chromium-bsu-gdi-hud-filter.zip`; o áudio confirmado foi mantido. Relatório: [HUD_FILTER.md](HUD_FILTER.md). Nenhum Flycast executado nesta rodada.

---

# Atualização 2026-11-16 — áudio AICA e estado de textura

Build atual usa `AUDIO_DREAMCAST`, com stream estéreo AICA de 22050 Hz, WAVs originais decodificados uma vez em RAM, 16 vozes de efeitos, música em loop, volumes e pausa. O backend silencioso permanece somente como referência histórica/testes antigos. Nenhuma playlist externa ou CDDA foi implementada.

Corrigida a restauração de textura em `platform/Font.cpp`: `glIsEnabled(GL_TEXTURE_2D)` retorna falso no GLdc instalado; `glGetBooleanv` consulta o estado correto. Antes, cada texto podia desligar a textura dos desenhos seguintes, incluindo os prismas laterais e o efeito do menu. Logs e restauração do diagnóstico também usam a consulta correta. Os assets e modos globais de blend foram preservados. A correção é fundamentada no código; a fidelidade das capturas ainda depende de teste manual.

Artefato: `build/chromium-bsu-gdi-audio-visual.zip`. Detalhes, verificações e roteiro em [AUDIO_VISUAL.md](AUDIO_VISUAL.md). Não executamos Flycast nesta atualização.

---

# Continuidade — atualizado após Etapa 3.0

## Etapa 3.0 — comparação dos indicadores 3D

As novas imagens `IMG/jogoOriginal.png` e `IMG/ComoEsta.png` mostram ausentes os prismas 3D dos medidores de escudo (azul) e vida (vermelho), desenhados no bloco `gfxLevel > 0` de `StatusDisplay::drawGL()`. Os painéis/strips de `darkenGL()` são outra geometria; o diagnóstico magenta anterior só confirmava esses strips e não estes prismas. A causa visual ainda não está isolada. Gerei `chromium-bsu-gdi-etapa-3.0-status-prism-diag.zip`, que sobrepõe prismas opacos ciano/magenta na posição do draw original, com textura/blend/alpha-test/culling desligados localmente e restaurados depois. Testar sem pausa e mandar captura e `[render-state:status-prisms]`. O ELF atual foi restaurado à build padrão; GDI de diagnóstico validada estruturalmente nos dois tracks. Sem Flycast executado por nós e sem FPS novo.

## Etapa 3.0 — capturas novas e teste UV

`IMG/IMGMAgenta.png` confirma as faixas magenta nos locais esperados. Geometria e visibilidade estão certas; investigar textura/UV/tint. A linha serial de entrada mostra `texture2d-before=0`, `blend=1`, `alpha-test=0`, `gfx=2`. A matriz `1,1` era consultada antes do bind, não depois. Adicionei log pós-bind e outra GDI diagnóstica com `shields.png` em branco para verificar o sampling.

Serial/captura adicional recebidos: `texture2d=0` antes do título (`binding=143`) e HUD (`binding=127`). `IMG/Novo.png` é gameplay pausado; confirma nave/HUD visíveis, mas não permite avaliar o brilho da nave nem as laterais sem a sobreposição da pausa.

Build SH-4: [chromium-bsu.elf](../build/chromium-bsu.elf). Próximo teste: [GDI com textura lateral em branco](../build/chromium-bsu-gdi-etapa-3.0-sidebar-texture-diag.zip); o teste magenta confirmou a geometria. GDI normal [aqui](../build/chromium-bsu-gdi-etapa-3.0-sidebars.zip). Capturar gameplay sem pausa e enviar `[render-state:sidebars-bound]`. Detalhes em [ETAPA_3_0.md](ETAPA_3_0.md).

## Etapa 2.9 — relatório histórico

## Etapa 2.9 — profiling recebido; comparação 2.9b pendente

O perfil recebido da GDI 2.9 tem cinco janelas (12,87; 20,47; 17,79; 18,64; 27,45 FPS), média ponderada **18,32 FPS** e 427 prazos descartados. A primeira janela mistura mudança de modo, 30 uploads e stall de input de 798 ms; nas quatro seguintes a média ponderada é ≈20,50 FPS. Update varia de 11,3 a 26,7 ms, HUD de 1,2 a 10,8 ms, e swap agregado de 9,8 a 14,6 ms. Nenhuma amostra mede diretamente tempo de GPU.

Foi confirmada uma fonte de carga: o startup passava `--debug` ao original, ativando `fprintf` por movimento de inimigo e logs de inimigos/munição. Removi o argumento obrigatório e mantive o profiler ativo. A GDI de comparação está em `dreamcast/build/chromium-bsu-gdi-etapa-2.9b.zip`; executar manualmente em cena estável para medir o efeito dessa alteração.

O retângulo sob a nave coincide com o quad da chama `heroAmmoFlash[0]` no HUD; o quadrado inferior direito coincide com o overlay do slot `useFocus.png`/`useItem00.png`. São candidatos por posição e textura, ainda não isolados individualmente. O HUD recebe blend aditivo herdado da sequência de efeitos original, mas sua responsabilidade visual não foi demonstrada. Alpha, assets e lógica continuam intactos.

Profiling mede grupos e chamadas selecionadas. `swap_submit_sync` continua agregado, sem tempo GPU isolado. Próximo passo: comparar quatro janelas da GDI 2.9b com a cena anterior e enviar captura para isolar primeiro a chama, depois o foco do item. Não executar Flycast automaticamente nem alterar globalmente alpha/blend.

2026-11-12. **Etapa 2.8 recebeu telemetria manual do usuário.** Quatro janelas de 50 quadros no Flycast registraram 13,04, 20,49, 29,38 e 32,27 FPS, média ponderada de aproximadamente **21,0 FPS** em 200 apresentações/9,53 s. A apresentação e a simulação ficam abaixo de 50 Hz; foram descartados 312 prazos vencidos. É desempenho emulado, sem medida de Dreamcast físico.

O custo muda por janela: update chegou a 25,1 ms; nas janelas posteriores render CPU ficou em 13,2–13,7 ms e swap/submissão/sincronização agregados em 9,2–9,8 ms. Há um outlier inicial de input de 798 ms sem causa identificada. Não há um único gargalo confirmado. Dívida final observada: 112,9–146,2 ms; o limite de 100 ms roda no começo da iteração, logo o trabalho do quadro pode elevar o valor registrado depois. Passo lógico segue 20 ms.

O usuário relata que as transparências continuam ruins. A captura existente `dreamcast/IMG/jogo.png` mostra as faixas laterais intencionais de `darkenGL()`, mais um retângulo rosa/branco sob a nave e um quadrado branco inferior direito. Os últimos dois não têm draw call/textura atribuídos. Nenhuma alteração de alpha foi aplicada; os cinco modos e PNGs originais permanecem intactos. Próximo passo visual: instrumentar draw calls dos efeitos e HUD, com texture ID, modo alpha, blend, depth e UV, separando os painéis de `darkenGL()`.

Serial também mediu arena alocada de 1.376.128 B no menu, 1.376.856 B no gameplay e 1.381.064 B durante running. Uso do pool GLdc: 681.728 B em menu/gameplay, 687.104 B running; `pvr_allocator_free_outside_gldc` é memória livre fora do pool, não VRAM total. Aumento pontual durante gameplay foi 4.208 B de arena e 5.376 B do pool GLdc, sem amostras suficientes para inferir vazamento.

## Estado Etapa 2.8

- ELF: `dreamcast/build/chromium-bsu.elf`, 11.236.528 bytes com debug DWARF (build 2.9b). Seções SH-4: text 1.544.789, data 163.384, BSS 63.444 (total 1.771.617 bytes).
- GDI: `dreamcast/build/gdi/chromium-bsu.gdi`; arquivo de transferência [chromium-bsu-gdi-etapa-2.8.zip](../build/chromium-bsu-gdi-etapa-2.8.zip). 100 arquivos de recursos validados na baixa densidade; `1ST_READ.BIN` validado na alta. Imagem high-density reduzida/truncada no LBA 46.006.
- Contadores históricos do serial após recursos: arena alocada 1.061.584 bytes, livre 15.160; no startup, alocada 102.464 e livre 3.528. `pvr_mem_available=65.480` é livre fora do pool de texturas GLdc, não VRAM total. A nova execução não forneceu os contadores segmentados por menu/gameplay.
- Estado de renderer KOS reforçado por quadro com `GL_MODELVIEW`, `GL_TEXTURE_2D` e `GL_MODULATE`. O código GLdc de `glIsEnabled()` não implementa consulta de `GL_TEXTURE_2D`; diagnóstico usa `glGetBooleanv()`.
- `GL_QUADS`, `GL_TRIANGLES` e `GL_TRIANGLE_STRIP` são suportados no GLdc. Os cinco modos de alpha e PNGs originais não foram alterados. Permanecem os limites conhecidos do `GL_CLAMP` legado e artefatos localizados de alpha/ordem/UV a investigar.
- Passo simulado continua 20 ms. A telemetria enviada confirma média de 21 FPS e 312 prazos descartados em quatro janelas. Não é benchmark de hardware físico.
- Build: [etapa-2.8-build.log](etapa-2.8-build.log). Validações: [low](etapa-2.8-validate-low.log), [high](etapa-2.8-validate-high.log). Nenhuma otimização foi aplicada, pois ainda não há baseline nova.

**Próximo passo:** com a captura visual existente como referência, instrumentar os draw calls suspeitos e os estados GL (textura, alpha, blend, depth, UV), isolando `darkenGL()`. Para desempenho, instrumentar por grupos o custo de update e geometria/render e medir outra vez no mesmo estado antes de qualquer otimização. Não reescrever GLdc nem trocar por PVR nativo sem evidência. Áudio continua silencioso.

## Base e artefatos

Projeto /home/pedro/Dreamcast/projetos/chromium-bsu, branch dreamcast-port, HEAD/tag 0.9.16.1 = eb0469117ac4d1a4e0d58c6a06118924f69bc7e0. Mudanças anteriores preservadas; não houve commit/reset/limpeza.

- ELF atual: `dreamcast/build/chromium-bsu.elf`, 11.221.272 bytes com debug, SuperH EXEC little-endian, entrada 0x8c010000. O build continua com script `shlelf.xc`; size atual `text+data+bss` = 1.766.477 bytes, BSS 61.940 bytes. O arquivo com debug não é RAM residente.
- Mapa: `dreamcast/build/chromium-bsu.map`.
- GDI atual: `dreamcast/build/gdi/chromium-bsu.gdi` + três faixas raw2352. A faixa 1 tem a ISO de recursos para `/cd`; a faixa 3 mantém `1ST_READ.BIN`. É truncada para Flycast/ODE. Validações das duas sessões estão em `dreamcast/docs/etapa-2.5/logs/`.
- **40/40 unidades originais selecionadas compiladas**, com ramos Dreamcast explícitos para TextFTGL e AudioOpenAL. Onze objetos de suporte adicionais; 51 objetos da aplicação verificados. Não confundir esses backends com FTGL/OpenAL desktop funcionando.

Leia [ETAPA_2_6.md](ETAPA_2_6.md), [ETAPA_2_5.md](ETAPA_2_5.md), [ETAPA_2_3.md](ETAPA_2_3.md), [etapa-2.3/MODULOS.md](etapa-2.3/MODULOS.md), logs e artifacts.json antes de agir. Build/, vendor/ e prefix/ são ignorados pelo Git; o código/documentação em dreamcast/ e as modificações condicionais em src/ ainda não foram commitados.

## Integração implementada

Startup nativo KOS com INIT_DEFAULT chama o main original renomeado condicionalmente para chromiumOriginalMain. Recursos /cd/data; fonte /cd/fonts/DejaVuSans-Bold.ttf; HOME=/ram (scores/config voláteis, VMU persistente pendente). Vídeo/PVR com único proprietário GLdc, 640×480 RGB565. SDL somente timer/eventos, sem SDL GL ou joystick duplicado.

Texto: FreeType 2.13.3, commit 42608f77f20749dd6ddc9e0536788eaad70ea4b5, construído localmente sem dependências opcionais. Cache de glifos, UTF-8, métricas/kerning e quads GLdc pela interface Text original. Fonte DejaVuSans-Bold licenciada em assets/fonts; aparência ainda não validada. NLS não habilitado; fontes/traduções originais não apagadas.

Áudio: backend **silencioso provisório autorizado**, com modos/índice/volumes/pausa e pedidos/posição/atrasos por frame. Não carrega/toca os WAV/MID ou inicializa AL/AICA. Não há mocks de símbolos AL/ALUT. Áudio definitivo e playlist/CD permanecem pendentes.

Maple: analógico/direcional movem; A atira/confirma; B usa item/Escape; X próximo item/esquerda; Y próxima música/direita; START pausa/confirma. Deadzone ±24, desconexão libera tiro/movimento. Não foi testado dentro do jogo.

Cadência: prazos absolutos de 20.000 us, speedAdj base 1. Atualizações originais permanecem dentro de drawGL. A dívida agora é limitada a 100.000 us e os prazos vencidos descartados são contados, para evitar catch-up ilimitado; isso pode reduzir a velocidade de gameplay em tempo real quando o custo de quadro exceder 20 ms. O laço adaptativo desktop permanece em seu ramo.

Correção importante da Etapa 2.2: GL_CLAMP_TO_EDGE não estava visível em todos os arquivos. O adaptador GL agora inclui glext.h consistentemente, evitando o fallback para GL_REPEAT em HUD/cenário. Permanecem limites de GL_CLAMP legado, alpha4, blip sub-8 e mipmaps retangulares.

## Acesso ao CD e execução do Chromium (Etapa 2.5)

O erro original era a diferença entre as duas ISOs da GDI: a ferramenta colocava `data/` apenas na faixa de alta densidade, enquanto o sistema de arquivos KOS montado em `/cd` mostrava a raiz da faixa baixa, que continha só os metadados. O teste runtime mostrou `/cd` montado e `/cd/data` ausente (`ENOENT`). `build_disc.py` agora põe os recursos na faixa baixa com `--gdi-lda-directory-contents`; `1ST_READ.BIN` permanece na alta. Os 100 arquivos empacotados foram validados byte a byte, sem renomear assets.

O probe KOS separado e o jogo passaram `stat`, `opendir`, `readdir`, `fopen` e `fread`: `hero.png` retornou 32 bytes com assinatura PNG correta; `info.html` em outro diretório também retornou 32 bytes. O caminho com nome retornado por `readdir` e a variante em maiúsculas abriram. Sufixo `;1` retorna `ENOENT`, mas não é usado pelos nomes Rock Ridge nem pelo jogo.

No serial do Chromium aparecem `boot-marker:3` (entrada no main original), `:9` (entidades/recursos construídos) e `:10` (loop nativo). A telemetria após recursos carregados reporta 1.059.184 bytes alocados pelo mallinfo e 65.480 bytes disponíveis em VRAM naquele instante; isso não é memória total. O loop registra backlog de 3.304.581 µs. A captura do usuário em [IMG/jogo.png](../IMG/jogo.png) mostra uma cena ativa com HUD e entidades, mas a imagem tem formas/cores distorcidas; aparência correta não está validada.

Relatório detalhado: [ETAPA_2_5.md](ETAPA_2_5.md). Excerto do serial fornecido: [flycast-chromium-serial-excerpt.log](etapa-2.5/logs/flycast-chromium-serial-excerpt.log). Não houve correções de SDL/GLdc, renderização, gameplay, 50 FPS ou áudio nesta etapa.

## Diagnóstico Flycast da Etapa 2.4 (histórico)

O teste KOS separado, construído com mkdcdisc v0.0.4 e o exemplo instalado, exibiu tela azul/retângulo branco no mesmo Flycast. No Chromium, quadros sequenciais registraram: ciano (construtor após startup KOS), vermelho (`main` nativo), amarelo (imediatamente antes de abrir `hero.png`) e magenta (ramo `fopen` falhou). Verde pós-abertura e os marcadores Chromium/SDL/GLdc não ocorreram.

A GDI contém `1ST_READ.BIN`; o IP.BIN contém seu nome de boot, o mkdcdisc passou as verificações e a validação ISO/Rock Ridge conferiu 100 arquivos byte a byte, incluindo `data/png/hero.png`. A falha é localizada no acesso do wrapper ao primeiro recurso, não apenas inferida da tela preta. A causa interna (mount/lookup/leitura KOS) continua pendente porque serial, stdout e stderr do convidado não expuseram erro/errno. A conexão GDB de Flycast na porta 3263 foi recusada e não há debugger SH-4 instalado.

Evidências, logs, valores completos de memória/segmentos e próximo passo estão em [ETAPA_2_4.md](ETAPA_2_4.md). O controle KOS está em [kos-hello.png](etapa-2.4/kos-hello.png); os marcos relevantes estão em [pré-abertura](etapa-2.4/fopen-failure-10.png) e [fopen falho](etapa-2.4/fopen-failure-14.png).

## Histórico do teste Flycast da Etapa 2.3

Flycast Windows 2.7 foi copiado para build/flycast-sandbox, configurado apenas nessa cópia e executado via WSL/PowerShell. A instância própria foi encerrada ao final; não alterar o Flycast original do usuário.

A GDI final daquela etapa foi reconhecida como **IND-173970** e a captura estava preta. Naquela altura não havia instrumentação funcional e a ausência de log não permitia localizar a execução. Essa conclusão foi superada pelos testes e marcadores da Etapa 2.4 acima; a execução do Chromium ainda não chega ao núcleo original.

Evidências em docs/etapa-2.3/logs e flycast-first-window.png. Nenhuma medição de heap/VRAM/FPS do jogo. Size soma 1.758.909 bytes de text/data/bss, sem heap/drivers. Os valores 16/8/2 MiB no log são configuração do emulador, não uso.

## Reprodução

```sh
python3 dreamcast/tools/fetch_dependencies.py
python3 dreamcast/tools/snapshot_sdl2.py
./dreamcast/build.sh dependencies
./dreamcast/build.sh report
./dreamcast/build.sh elf
./dreamcast/build.sh disc
python3 dreamcast/tools/validate_gdi.py --gdi dreamcast/build/gdi/chromium-bsu.gdi --track low
python3 dreamcast/tools/validate_gdi.py --gdi dreamcast/build/gdi/chromium-bsu.gdi --track high --boot-only
```

DC_KOS_ENV pode selecionar outro environ.sh compatível; o snapshot SDL2 deve ser revisado se hashes/origem diferirem. DC_MKDCDISC aponta a ferramenta GDI, se fora do caminho padrão. O alvo disc gera imagem reduzida e pode sobrescrever apenas os artefatos gerados em build/gdi. As cópias FreeType/GLdc/SDL2/LodePNG e bibliotecas novas ficam no projeto; sem instalação global.

Teste Windows opcional: usar a cópia isolada em build/flycast-sandbox com tools/test_flycast.ps1. Os testes da Etapa 2.5 e a captura fornecida pelo usuário estão registrados nos documentos/logs; não são validação visual de fidelidade.

## Preservação e próxima ação

Dados originais e entidades/chefes/progressão preservados, SDK/outros projetos não modificados. ScreenItemAdd e quarta fase continuam idênticos à tag (%3). O linker retém explicitamente loadLevel4 sem ativá-la. Hashes das bibliotecas globais KOS/SDL2 conferidos.

Na telemetria manual mais recente da GDI 2.9b, as janelas após a transição inicial ficaram aproximadamente entre 35 e 42 FPS. `update_avg` ficou na ordem de dezenas de microssegundos, `render_cpu_avg` em geral ~1,7–4,4 ms, enquanto `swap_submit_sync_avg` ficou ~13–18 ms. No código GLdc consultado, `glKosSwapBuffers()` fecha e submete as listas PVR; o valor agregado não prova espera de VBlank nem mede GPU. A instrumentação também registrou uploads tardios de glifos e picos de até ~60 ms em texto/HUD.

Como correção experimental, o backend Dreamcast de fonte agora pré-carrega ASCII imprimível (95 codepoints) no startup. ELF e GDI 2.9c foram gerados; validação estrutural das sessões passou. Artefato transferível: `dreamcast/build/chromium-bsu-gdi-etapa-2.9c.zip`. O Flycast não foi executado automaticamente; falta o teste manual para confirmar se o custo dos uploads tardios desapareceu e quantos engasgos permanecem. O pacote é uma GDI truncada para emulador/ODE, não GD-ROM padrão.

Próxima ação: testar a GDI 2.9c em condições parecidas, enviar janelas `[timing]`/`[render-profile]` e uma captura com a nave/HUD. Depois, isolar visualmente a chama `heroAmmoFlash[0]` e o `useFocus` antes de alterar transparência. O código continua usando a simulação lógica de 20 ms; não foi alterada a quarta fase, lógica de gameplay, alpha global ou áudio. A execução do jogo já foi observada anteriormente, mas esta build e sua qualidade visual/performance ainda aguardam validação do usuário.

## Estado após logs 2.9c e build 2.9d

O usuário reportou travadas perceptíveis a cada ~2 s. A GDI 2.9c não apresentou uploads de textura nas janelas estáveis, mas ficou ~36–41 FPS. Como 2.9c imprimia listas extensas de texturas a cada 50 quadros (~1,2–1,4 s nessa execução), saída serial KOS síncrona é suspeita para as pausas periódicas, ainda não causa comprovada. A build 2.9d agora emite perfil compacto a cada 250 apresentações e inclui `serial_output_prev` na telemetria para medir o tempo gasto com a saída anterior. A nova GDI está em `dreamcast/build/chromium-bsu-gdi-etapa-2.9d.zip`, com ELF e validações estruturais gerados; nenhum teste Flycast foi executado por nós.

Próximo: teste manual 2.9d para verificar frequência das pausas e comparar `serial_output_prev`, `presented_fps`, `frame_period_avg` e prazos vencidos. Persistindo pausas com serial curto, medir internamente o tempo de `_glSubmitQueuedScene` e revisar o pacing KOS; não inferir que a GPU é o gargalo. Transparências continuam abertas e precisam de captura/isolamento próprio. Relatório: [ETAPA_2_9.md](ETAPA_2_9.md).

O usuário testou a GDI 2.9d e confirmou melhora, ainda com travadas menos frequentes. Quatro janelas estáveis: 49,47 / 49,57 / 48,42 / 48,49 FPS (média 48,99); uploads em gameplay = 0; 2–8 ticks vencidos por 250 apresentações. `serial_output_prev` = 160–163 ms por relatório (a cada 250 quadros), confirmando que a própria telemetria causa uma pausa serial longa quando imprime. O swap/submissão segue 14–18 ms em média; sua parcela interna ainda não foi separada.

Nova build 2.9e diminui os relatórios a cada 3.000 quadros (~60 s) e remove `memory:running` periódico, preservando contadores e métricas. GDI: `dreamcast/build/chromium-bsu-gdi-etapa-2.9e.zip`; ELF/GDI gerados e sessões ISO verificadas estruturalmente; sem execução Flycast por nós. Próximo passo manual: testar 60–90 s, verificar se pausas fora do relatório persistem, mandar FPS/dropped ticks/`serial_output_prev`. Se persistirem, instrumentar internamente fechamento/submissão GLdc e revisar pacing. Transparências não foram alteradas e continuam pendentes de isolamento visual. Consulte [ETAPA_2_9.md](ETAPA_2_9.md).

Validação manual recebida da 2.9e: usuário considera o desempenho aceitável. Primeira janela (transição/input) 47,32 FPS e 169 ticks descartados; janela estável seguinte **49,97 FPS**, 3.000 passos lógicos, 2 ticks descartados, 20.013 µs por apresentação e zero uploads. Render CPU 3.216 µs, swap/submissão 16.086 µs. `serial_output_prev=107.346 µs` é a pausa da telemetria, agora só aproximadamente uma vez por minuto. Nenhuma mudança adicional de desempenho necessária no momento; manter 2.9e como referência. Ainda não é medição no Dreamcast físico; transparências/áudio seguem abertos. Detalhes em [ETAPA_2_9.md](ETAPA_2_9.md).
