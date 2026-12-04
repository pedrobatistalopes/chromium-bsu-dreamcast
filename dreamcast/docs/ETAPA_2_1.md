# FASE 2 — resultado da Etapa 2.1

Data: 2026-11-11. Etapa 2.1 executada sob autorização explícita do usuário. Parada antes da Etapa 2.2 completa; nenhum jogo executado e nenhum ELF do jogo gerado.

## Base preservada e escopo

Branch dreamcast-port; HEAD/tag 0.9.16.1: eb0469117ac4d1a4e0d58c6a06118924f69bc7e0. Estado inicial: apenas dreamcast/ não rastreado, da auditoria anterior. `git diff --exit-code 0.9.16.1 -- src data configure.ac` confirmou fonte, recursos e configuração upstream intactos ao final. Nenhum commit, reset ou limpeza do checkout. A quarta fase continua exatamente como a tag, inclusive o seletor `%3`. Temporização e lógica original de gameplay não foram alteradas.

As únicas escritas foram em dreamcast/. KOS, kos-ports e SDL2-Dreamcast existentes foram apenas lidos. GCC SH-4 13.2.0 confirmado; flags herdadas do KOS incluem `-m4-single -ml`, C++ gnu++11, exceptions e RTTI. KOS continua v2.2.2-92-g74faced4-dirty (header 2.2.3). Não limpar suas modificações prévias. Ambiente exato em etapa-2.1/environment.json.

## Build isolado e primeira compilação

Makefile próprio, wrapper build.sh, configuração manual de alvo em include/chromium-bsu-config.h e script compile_report.py. Nada de configure/autodetecção do host. Objetos/logs em build/, dependências em vendor/, prefixo reservado em prefix/. Sem alvo de instalação global. O alvo padrão só compila objetos; o alvo elf recusa link nesta etapa.

**32 dos 40 módulos originais selecionados compilaram.** Inclui main, MainSDL/MainSDL_Event, ScreenItemAdd com todas as funções de fase, todos os EnemyAircraft e ambos os chefes, Ammo/EnemyAmmo/HeroAmmo, HeroAircraft, Explosions, PowerUps, Config/HiScore, cenários/segmentos e geometria do título. Lista individual e logs completos: [MODULOS.md](etapa-2.1/MODULOS.md) e [compilation.csv](etapa-2.1/compilation.csv).

Os 32 arquivos foram conferidos com sh-elf-readelf: ELF32, little-endian, SuperH, tipo REL. São objetos relocáveis, não executáveis. O header observado marca flags `0xc, sh4a`, com as flags padrão KOS incluindo mfsrra/mfsca; não houve validação da ISA por execução no hardware. AudioSDLMixer, MainGLUT e TextGLC são alternativas não selecionadas e não contam como compiladas.

Primeira passagem: 31/40. Erro real de main.cpp:118: PACKAGE_STRING ausente. Correção: definir o identificador da release na configuração isolada, sem editar main.cpp. Segunda passagem: 32/40. Logs da primeira passagem preservados, incluindo main-pass1.log. Nenhum erro foi mascarado com protótipos fictícios, -fpermissive ou implementações vazias.

| Arquivo ainda com erro | Diagnóstico real / motivo |
| --- | --- |
| AudioOpenAL.cpp | AL/al.h ausente; cobertura ALUT também pendente. |
| Global.cpp | Inclui AudioOpenAL.h e encontra a mesma ausência; não desligado áudio para forçar sucesso. |
| Image.cpp | SDL_image.h ausente. Loader PNG/alpha/NPOT ainda precisa ser integrado. |
| TextFTGL.cpp | FTGL/ftgl.h ausente. |
| MainGL.cpp | Mesmo header FTGL ausente; não foi usado Text base vazio como substituição. |
| GroundMetal.cpp | GL_TEXTURE_BORDER_COLOR e glTexParameterfv não existem no header GLdc escolhido. |
| StatusDisplay.cpp | Mesmas APIs de border color ausentes. |
| MenuGL.cpp | glTexGeni, sphere map/texgen e display lists ausentes no GLdc. |

Existem warnings upstream preservados nos logs, incluindo sequência de incremento/atribuição em HeroAircraft.h:46, formatos printf no SDL2 e variáveis potencialmente não inicializadas. Compilar com warning não demonstra comportamento correto. Não corrigidos nesta etapa para evitar mudança inadvertida do gameplay.

## Dependências realmente verificadas

GLdc foi obtido no repositório oficial indicado pela receita e fixado em **d32a07cff0ce2954c8981b3e5092039e6e3b9776**. O primeiro clone falhou no sandbox com DNS; repetição autorizada fora dele concluiu, sempre no diretório vendor/ deste projeto. Lock e script de obtenção permitem repetir a preparação. Licença preservada no checkout; nenhuma dependência foi instalada sobre o SDK.

GLdc e GLU compilaram para o alvo com CMake/KOS em build/gldc, Debug, samples/tests desligados. Archives gerados: **libGL.a 883.414 bytes; libGLU.a 8.112 bytes**. São tamanhos em disco com debug, não RAM ou tamanho final linkado. SHA-256 das bibliotecas locais e globais lidas em [LIBRARIES.txt](etapa-2.1/LIBRARIES.txt).

[GLDC_SYMBOLS.csv](etapa-2.1/GLDC_SYMBOLS.csv) compara chamadas lexicais da auditoria com exports reais dos archives construídos. Export presente não certifica semântica ou desempenho. glTexCoord2f_M0/M1 são macros EXPERIMENTAL do jogo, não funções que deveriam existir no archive. Multitextura ARB aparece no snapshot, mas o caminho experimental permanece desabilitado.

Lacunas gráficas concretas:

- Display lists, glTexGeni e glTexParameterfv não exportadas; título e border color continuam bloqueados, sem remover os efeitos originais.
- GLU/glu.c:20 implementa gluBuild2DMipmaps, mas ignora format/type/internalFormat e força GL_RGB/UNSIGNED_BYTE com internalFormat 3. Não serve diretamente para shields com alpha nem garante leitura correta de buffers LA/RGBA. Corrigir via adaptação isolada com conversão e upload corretos na próxima etapa; não usar sucesso de build como validação.
- GL/state.c:962 aceita unpack alignment/row length; PACK_ALIGNMENT usado pelo loader SDL do jogo não é aceito por glPixelStorei. Revisar loader antes de integração.

SDL2: headers e libSDL2.a existem. O SDL_config.h instalado deixa SDL_VIDEO_OPENGL indefinido; `nm` do archive contém APIs públicas SDL_GL_*, mas não contém DREAMCAST_GL_* nem referências glKos*. O membro SDL_dreamcastopengl.c.obj existe, porém não fornece esses símbolos, coerente com o bloco compilado sob SDL_VIDEO_OPENGL. Portanto a SDL2 instalada **não comprova nem oferece o backend GLdc esperado pelos fontes auditados**. Não foi reconstruída ou sobrescrita. Próxima etapa deve construir SDL2/GL em prefixo isolado ou definir backend KOS direto, preservando SDL de input/tempo onde couber.

OpenAL/ALUT, SDL_image, FTGL, GLC, SDL_mixer e SDL 1.2 continuam sem headers/bibliotecas instalados comprovados no SDK examinado. Não foram substituídos por mocks. A escolha provisória dos backends no config visa expor falhas; não é decisão final de integração.

## Memória, inicialização e executável

check-layout compilou asserts no alvo: ponteiro 4 bytes, double 8 bytes, ActiveAmmo 36 bytes e Explo 56 bytes. Isso confirma as contas de layout, sem medir o allocator ou as quantidades residentes. Totais de assets da FASE 1 permanecem válidos; não há mapa de linker ou pico de RAM/VRAM/AICA.

**ELF executável do jogo: não gerado; tamanho não aplicável.** Não houve tentativa de link parcial ou ELF de demonstração. Não houve inicialização KallistiOS no jogo, criação de contexto GLdc, leitura Maple, áudio AICA ou execução no Flycast. Compilar MainSDL não inicializa hardware. Nenhuma CDI/GDI produzida.

## Próximo passo para chegar ao Flycast

A Etapa 2.2 completa requer nova instrução, conforme a parada solicitada. Primeiro resolver o backend de vídeo SDL2/GL isolado ou KOS direto; adaptar título/listas/texgen e border color preservando aparência; integrar PNG e texto reais; definir isolamento do áudio com estado explícito de indisponibilidade até AICA/ALdc, sem apresentar build mudo como port completo. Depois acrescentar entrada KOS e mapeamento Maple, resolver link do núcleo inteiro e gerar ELF/mapa. Só então montar recursos no caminho /cd e executar no Flycast para obter evidências de boot e gameplay.

Não alterar quarta fase, progressão ou referência de 50 FPS como parte de uma correção de link. Seguir comparações e critérios do PLANO_PORT.md em etapa apropriada. Os erros atuais estão documentados e reproduzíveis; não equivalem a uma falha de execução, pois ainda não existe executável.
