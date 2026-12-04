# Etapa 2.3 — primeiro ELF do núcleo original

Data: 2026-11-11. Branch dreamcast-port, Chromium B.S.U. 0.9.16.1, base eb0469117ac4d1a4e0d58c6a06118924f69bc7e0.

**Primeiro ELF executável SH-4 gerado: 40/40 unidades originais selecionadas compilam e o link não deixa símbolos indefinidos. A GDI foi executada no Flycast, mas a captura é preta e não há evidência de entrada no main do jogo.** Parada neste ponto, sem otimizações avançadas, áudio definitivo ou mudança de gameplay.

## Arquivos e validação estática

- ELF: `dreamcast/build/chromium-bsu.elf`, **11.156.448 bytes** com símbolos/debug.
- Mapa: `dreamcast/build/chromium-bsu.map`.
- GDI: `dreamcast/build/gdi/chromium-bsu.gdi`; manter junto track01.iso, track02.raw e track03.iso.
- ELF32 little-endian, tipo EXEC, máquina SuperH, entrada **0x8c010000**. Readelf marca flags 0xc/sh4a com as flags padrão KOS m4-single/mfsrra/mfsca. Não foi comprovada execução das instruções do jogo no teste atual.
- Seções reportadas por size: text **1.533.749**, data **163.348**, bss **61.812** bytes; soma **1.758.909 bytes**. Isso não é consumo total de RAM: faltam heap, pilhas, drivers, entidades, decoder, fontes e buffers PVR.
- `nm -u` vazio. Símbolos presentes incluem chromiumOriginalMain, Global::createGame, MainGL::drawGameGL, MainSDL::runNative, pollMaple, TextFTGL::Render e AudioOpenAL::update.

[MODULOS.md](etapa-2.3/MODULOS.md) e [compilation.csv](etapa-2.3/compilation.csv) registram as 40 unidades. As quatro antes bloqueadas agora compilam: Global.cpp, MainGL.cpp, TextFTGL.cpp e AudioOpenAL.cpp. **TextFTGL e AudioOpenAL usam implementações Dreamcast condicionais**, não as bibliotecas FTGL/OpenAL desktop. A classe Text base vazia não substitui texto funcional. As três alternativas GLUT/GLC/SDL_mixer continuam não selecionadas e não entram na contagem.

Há 11 objetos de suporte/decoder adicionais, totalizando 51 objetos da aplicação inspecionados como SuperH, além dos membros das bibliotecas. Logs de compilação, link, size, readelf e símbolos em etapa-2.3/logs; hashes do ELF/mapa/GDI/faixas em [artifacts.json](etapa-2.3/artifacts.json).

## Texto e dependências

A receita kos-ports oferece FreeType 2.13.3, mas não havia biblioteca/header instalado para o jogo. Foi obtida a tag oficial VER-2-13-3, commit **42608f77f20749dd6ddc9e0536788eaad70ea4b5**, e construída em dreamcast/build/freetype. Zlib, bzip2, PNG, HarfBuzz e Brotli opcionais foram desabilitados para essa biblioteca de TTF. Nenhuma instalação global. Commit/URL em dependencies.lock.json; biblioteca e includes gerados ficam no projeto. GLdc/GLU, LodePNG e snapshot SDL2 permanecem isolados como na etapa anterior.

A interface Text::Render/Advance/LineHeight é preservada. O ramo nativo de TextFTGL encaminha para platform/Font: FreeType rasteriza glifos a 24 px, cache por codepoint, métricas e kerning; GLdc desenha quads com cobertura alpha. O backend interpreta UTF-8 e len, informa glifo ausente e usa .notdef em vez de omitir silenciosamente o caractere. Salva/restaura binding, matriz de textura, unpack e habilitação de textura; herda cor e blending do renderizador original.

Foi incluída **DejaVuSans-Bold.ttf**, 708.920 bytes, com licença e SHA-256 em dreamcast/assets/fonts. O disco fornece `/cd/fonts/DejaVuSans-Bold.ttf`. A fonte difere de Gothic Uralic; métricas/aparência ainda precisam comparação visual. Não se implementou shaping complexo nem se habilitou gettext/NLS nesta etapa: os textos originais em inglês continuam compilados, e os arquivos de traduções não foram removidos do repositório. Não se afirma cobertura visual de todas as traduções.

Glifos usam ARGB4444, como as texturas com alpha do estágio anterior: há quantização de cobertura. O cache é por glifo, sem otimização avançada de atlas. FreeType e o novo backend compilaram/linkaram, mas a renderização do texto **não foi observada** no teste atual.

## Áudio provisório autorizado

ALdc não está instalado no prefixo examinado; a receita libAL existe, mas não demonstra cobertura do contrato AL/ALUT usado pelo jogo, incluindo carregamento ALUT, posicionamento, pausas e fontes sobrepostas. Os headers KOS oferecem snd_sfx_load/play e snd_stream_alloc (auditoria em logs/aica-api-audit.log). Essas APIs exigem backend próprio e validação de formatos, loops, volumes e concorrência; não equivalem automaticamente ao OpenAL original.

Para não bloquear o primeiro executável, o ramo AUDIO_DREAMCAST_SILENT foi implementado explicitamente em AudioOpenAL e platform/SilentAudio. Mantém modo musical, índice, play/stop/pausa, volumes, posição dos pedidos, fila por atraso em frames e política de uma solicitação por tipo/frame. Audio::nextMusicIndex continua chamando o setter virtual. Não se inicializam dispositivos AL/AICA ou mixers concorrentes. O constructor anuncia em log que não há saída sonora.

Este backend **não toca WAV/MID, não implementa as 15 vozes físicas OpenAL nem playlist/CD externos**. É provisório e não comprova paridade sonora. Configurações e chamadas permanecem, e nenhum arquivo de áudio foi removido. Os testes CPU de fila/atrasos passaram; não há teste auditivo. Não foram definidos símbolos AL/ALUT fictícios para satisfazer o linker.

## Startup e recursos

platform/Startup.cpp fornece o main nativo com KOS_INIT_FLAGS(INIT_DEFAULT) e chama chromiumOriginalMain, a mesma função original com nome condicional. Não há substituição do núcleo por uma cena de teste. O original continua criando os sistemas, fases, inimigos, chefes, HUD, menu e recursos.

Startup define CHROMIUM_BSU_DATA=/cd/data e HOME=/ram, verifica hero.png e chama o original com --debug. Configuração/recordes ficam **voláteis em RAM**, sem integração VMU persistente nesta etapa. O wrapper captura exceções e informa falhas; não retorna uma tela de sucesso fictícia quando recursos faltam.

Vídeo/PVR continuam com único proprietário em Video.cpp: 640×480 RGB565, inicialização GLdc, autosort desligado, swap e shutdown nativos. SDL não inicializa vídeo/GL; mantém timers/eventos. A instrumentação compila mensagens `[startup]`, `[text]`, `[audio]`, `[loop]`, `[memory:*]` e erros GL. Mallinfo informa alocação/espaço livre na arena/topo liberável, não RAM total livre; pvr_mem_available é consultado após inicialização gráfica.

**Correção identificada na integração:** o relatório anterior pressupunha GL_CLAMP_TO_EDGE visível em todas as unidades. Font e os call sites mostraram que faltava incluir glext.h de forma consistente; alguns módulos podiam selecionar o fallback GL_REPEAT. O adaptador GL agora inclui glext.h em todas as unidades, tornando consistente a seleção CLAMP_TO_EDGE de HUD/cenário e a validação de cor de borda. Não se alterou o SDK. Persistem os limites de GL_CLAMP legado, blip sub-8 e mipmaps/alpha4 registrados na Etapa 2.2.

## Maple e cadência de 50 Hz

Maple enumera o primeiro controle disponível em qualquer porta, lê cont_state_t com bits ativos em 1 e trata conexão/ausência/liberação de tiro. Poll acontece a cada passo do núcleo. SDL joystick foi desabilitado nesse caminho para evitar duplicação. O analógico tem deadzone ±24, escala máxima ±16 e suavização 0,8/0,2 do caminho original de joystick; direcional também movimenta o jogador. Movimento chama HeroAircraft::moveEvent, não altera física ou colisões.

| Entrada | Jogo | Menu / transições |
| --- | --- | --- |
| Direcional | Movimento | Navegação, repetição a cada 10 passos |
| Analógico | Movimento com deadzone | Navegação após limiar ±70 |
| A | Manter tiro; soltar interrompe | Confirmar; mesmas transições do Enter original |
| B | Usar item | Escape original / voltar |
| X | Próximo item | Esquerda / ajustar opção |
| Y | Próxima música (estado silencioso) | Direita / ajustar opção |
| START | Pausa/retoma | Confirmar/iniciar pelo fluxo original |

Ausência/desconexão zera movimento e tiro. O mapeamento está compilado e ligado; **não foi validado com entrada real no jogo**, pois não se observou o menu no primeiro boot. Teclado/mouse e VMU continuam sem validação nativa.

O loop Dreamcast usa prazos absolutos de **20.000 µs**, preservando a referência original de 50 passos/s. Cada chamada a MainGL::drawGL ainda executa o update original uma vez; apresentação não define novo timestep. speedAdj permanece no valor-base 1, sem multiplicar física pelo FPS de apresentação. O laço desktop/adaptativo permanece atrás de seu ramo original. Os corpos de update/render de MainGL não foram reescritos.

Atrasos acumulam passos devidos; não há salto de gameFrame ou descarte de simulação. A instrumentação informa backlog se o hardware não sustentar a carga. Isso evita a aceleração deliberada por vsync/refresh, mas **não prova desempenho de 50 FPS ou ausência de atraso sob carga**. A cadência em execução precisa ser medida após o boot ser diagnosticado. Não houve alteração das regras, progressão ou lógica das entidades.

## GDI e teste real no Flycast

mkdcdisc v0.0.4 existente foi usado somente como ferramenta, sem modificar seu projeto. A imagem tem três faixas, dados 2048 bytes/setor e **--gdi-truncate**, para tamanho reduzido de teste em emulador/ODE. Não é um GD-ROM de tamanho padrão e não foi certificada em hardware. Contém todos os 92 arquivos originais de data/, a fonte/licença, avisos e o executável real. O validador independente percorreu ISO9660/Rock Ridge e confirmou **100 arquivos de conteúdo byte a byte, mais a presença de 1ST_READ.BIN**. Rock Ridge preserva nomes com hífen e maiúsculas usados pelo KOS, apesar dos aliases ISO básicos.

Não havia Flycast Linux no PATH. Foi copiado o **Flycast Windows 2.7** disponível para dreamcast/build/flycast-sandbox e executado via interoperabilidade WSL/PowerShell, sem usar a configuração original do usuário. Somente essa instância foi fechada/reiniciada. A tentativa final usou a GDI correspondente ao ELF final; emu.cfg portátil selecionou HLE REIOS, renderer OpenGL e console serial/log. A execução curta foi encerrada após captura.

**Resultado observado:**

- Flycast reconheceu o disco final como **IND-173970**, abriu a janela “Flycast - chromium-bsu” e inicializou seu renderer OpenGL.
- O log chega a **REIOS: Booting up**. A captura da janela em primeiro plano está preta: [captura final](etapa-2.3/flycast-first-window.png).
- Nenhum menu, nave ou HUD foi observado. Não há validação visual de PNG, texto ou transparência.
- guest-stdout.log e guest-stderr.log ficaram vazios, mesmo com console habilitado. Não se capturou nenhuma mensagem `[startup]` do jogo: não é possível afirmar que o main KOS foi alcançado ou localizar o bloqueio pelo log atual.
- Os números RAM/VRAM/ARAM do log Flycast descrevem a configuração emulada, **não consumo medido do jogo**. Não há FPS do jogo, heap ou VRAM residente medidos.

Evidências: logs/flycast-final.log, flycast-final-test.log, guest-stdout.log, guest-stderr.log, gdi-final.log, gdi-contents.log e a captura PNG. Uma tentativa intermediária foi preservada em flycast-reios-first.log e flycast-initial-black.png. Não se atribui a tela preta a FreeType, GLdc ou GDI sem diagnóstico adicional.

## Preservação, verificações e próximo passo

Os 92 recursos originais mantêm os hashes da FASE 1. ScreenItemAdd.cpp, entidades, chefes, armas e corpos de MainGL::drawGL em diante continuam iguais à tag. **A quarta fase não foi modificada ou habilitada**: o seletor original continua %3. O linker mantém explicitamente loadLevel4 no ELF, para que garbage collection de código não elimine esse conteúdo inacessível no seletor atual.

Testes CPU novos passaram: 50 prazos em um segundo, retenção de backlog, 256 valores de analógico/deadzone, fila silenciosa e pedidos por frame. Isso testa as rotinas compartilhadas, não emula o jogo. Permanecem warnings upstream de sequência em HeroAircraft e avisos GCC na construção de FreeType, sem correção de gameplay nesta etapa. Os erros reais do primeiro build Font/GL e sua correção estão nos logs de passagens.

Bibliotecas globais KOS/SDL2 mantêm SHA-256 anteriores; fontes GLdc/FreeType continuam limpos e commits fixados. Nenhum outro projeto ou instalação KOS foi modificado.

**Próximo passo:** diagnosticar a transição do boot para 0x8c010000/main, com debugger/serial e um teste direto do ELF; comparar a imagem reduzida com GDI padrão se necessário. Depois validar carregamento, GL, texto, controles, memória e cadência. Não iniciar otimizações ou áudio definitivo antes de resolver esse boot. O objetivo do primeiro ELF foi atingido; funcionamento do jogo ainda não foi demonstrado.
