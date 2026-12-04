# Auditoria de Chromium B.S.U. para Dreamcast

Data: 2026-11-11. Fase 1 **parcial, bloqueada por ambiente**. Nenhuma compilação SH-4, execução no Flycast ou alteração de código upstream foi realizada. Não há ainda checkout upstream nem branch dreamcast-port.

## Escopo e localização

Preservar o jogo completo: regras, fases, inimigos, chefes, menus, pontuação, efeitos e áudio. Adaptar as interfaces de plataforma; não substituir por demonstração.

Destino solicitado: `/home/pedro/Dreamcast/projetos/chromium-bsu` (`~` resolve para `/home/pedro`). A criação retornou `Read-only file system`. Destino provisório dos documentos: `/mnt/c/Users/Pedro/Dreamcast/projetos/chromium-bsu`. Esta pasta contém documentação, não um clone. Não substituir nem apagar estes documentos ao obter o upstream.

## Upstream e versão escolhida

Upstream identificado: [Chromium B.S.U. no SourceForge](https://sourceforge.net/p/chromium-bsu/code/ci/master/tree/).
URL Git: `https://git.code.sf.net/p/chromium-bsu/code`.
Base escolhida para o futuro checkout: tag **0.9.16.1**, listada no upstream; SHA completo ainda não verificado. A escolha é documental, não um checkout concluído.

Preferir release fixa ao master para reproduzir a análise. A série 0.9.16 permite SDL2 sem exigir sua adoção; o histórico também registra SDL 1.2 e correções acumuladas. Não retroceder para uma versão anterior à introdução da quarta fase. Referência auxiliar: [NEWS do port web](https://github.com/midzer/chromium-bsu/blob/master/NEWS). Esse fork não foi escolhido como upstream e não teve equivalência de conteúdo verificada. O master oficial contém commits posteriores à release; avaliar apenas correções pertinentes após estabelecer a base.

O comando de clone foi tentado e falhou com `Could not resolve host: git.code.sf.net`. A navegação web funciona separadamente, mas não disponibilizou uma árvore local completa. Não criar repositório vazio para simular o clone ou o branch solicitado.

## Ambiente inspecionado em modo somente leitura

- GCC: `/opt/toolchains/dc/sh-elf/bin/sh-elf-gcc --version` informou 13.2.0. Consultar versão não compila código. O executável não estava no PATH inicial.
- KOS: `/home/pedro/Dreamcast/sdk/kos/include/kos/version.h` declara 2.2.3; `git describe --tags --always --dirty` informou `v2.2.2-92-g74faced4-dirty`. Não equivale a uma tag limpa 2.2.3; não atualizar ou limpar esse SDK.
- Existem modificações prévias no SDK, inclusive no exemplo hello. Não foram tocadas.
- `environ.sh` aponta KOS_BASE para o caminho informado, KOS_PORTS para `../kos-ports` e toolchain para `/opt/toolchains/dc/sh-elf`.
- kos-ports contém receitas de SDL 1.2, libGL/GLdc, libAL, libpng, freetype, zlib e codecs. Receita presente não comprova instalação.
- Em `kos/addons/lib/dreamcast` há libSDL2.a. Não foram encontrados libGL.a, libGLU.a, libSDL.a, libAL.a, libpng.a ou libfreetype.a na busca de arquivos em `/opt/toolchains/dc`, kos-ports e kos/addons. Outros prefixos não foram descartados.

## Mapa preliminar dos módulos

Nomes observados na [árvore do port web](https://github.com/midzer/chromium-bsu/tree/master/src), a reconfirmar na tag oficial. Isto é localização preliminar, não auditoria do corpo de cada arquivo.

| Área | Arquivos candidatos |
| --- | --- |
| Entrada e ciclo principal | main.cpp, MainToolkit.cpp, MainSDL.cpp, MainSDL_Event.cpp |
| Renderização | MainGL.cpp, Image.cpp, MenuGL.cpp, Text*.cpp, StatusDisplay.cpp |
| Áudio | Audio.cpp, AudioOpenAL.cpp, AudioSDLMixer.cpp |
| Jogador e projéteis | HeroAircraft.cpp, HeroAmmo.cpp, Ammo.cpp |
| Inimigos e fases | EnemyFleet.cpp, EnemyAircraft*.cpp, EnemyAmmo.cpp; localizar tabelas e progressão no checkout |
| Cenário e efeitos | Ground*.cpp, Explosions.cpp, PowerUps.cpp, ScreenItem*.cpp |
| Configuração e pontuação | Config.cpp, HiScore.cpp |
| Temporização | investigar MainToolkit/MainSDL e todas as consultas de relógio; localização exata pendente |
| Recursos | Image.cpp, Audio*.cpp, Text*.cpp e data/; inventário pendente |

Build observado na árvore oficial: configure.ac, autogen.sh, Makefile.am, m4/, src/, data/, po/. Reexaminar src/Makefile.am e listas de fontes na tag antes de propor o Makefile KOS.

## OpenGL e GLdc

O [projeto GLdc](https://github.com/Kazade/GLdc) descreve implementação parcial de OpenGL 1.2 e migração para GitLab. A receita local libGL usa `https://gitlab.com/simulant/GLdc.git`, PORTVERSION 1.1.1, produz libGL.a/libGLU.a. Esse número da receita não fixa por si só o commit Git nem prova a versão instalada.

**Não foi possível enumerar as chamadas OpenGL do jogo nem verificar sua implementação no GLdc local.** Não há relatório de símbolos completo ou prova de compatibilidade. Matriz de investigação, sem afirmar que estas chamadas ocorrem no jogo:

| Família a procurar | Verificação necessária / adaptação proposta |
| --- | --- |
| glBegin/glEnd, vértices, cores e UV | Confirmar primitivas e semântica; preservar geometria e ordem |
| Matrizes e projeção, funções GLU | Comparar projeção, clipping e convenções; portar apenas helpers realmente usados |
| Texturas, formatos, filtro e wrap | Conferir dimensões POT, bordas, mipmaps, alpha, alinhamento e conversão para PVR |
| Blend, alpha, profundidade | Conferir fatores, depth write e ordem de transparência; validar halos e explosões |
| Listas de exibição e arrays | Conferir implementação real; substituir cache por arrays apenas se necessário |
| Leitura de pixels, stencil, linhas/pontos | Identificar usos e ausência de suporte; não remover efeitos silenciosamente |
| Texto FTGL/GLC | Auditar GL gerado pela biblioteca, não apenas o GL diretamente no jogo |
| Contexto e swap | Escolher um único proprietário da inicialização PVR/GLdc; conferir integração SDL |

No checkout, extrair gl*/glu*/glc* por arquivo, incluir macros/wrappers e chamadas das dependências, comparar com headers, implementação e stubs do commit fixado do GLdc. Compilar e renderizar serão validações futuras, dependentes de autorização.

## Ports Dreamcast existentes

Buscas web por Chromium B.S.U./BSU + Dreamcast/port não identificaram fonte primária verificável de um port específico. Isso não prova inexistência. O fork midzer é para web e Chromium JSU é uma reescrita, portanto não constituem base comprovada de port Dreamcast. Antes de encerrar esta etapa, ampliar a pesquisa em Dreamcast-Talk, DCEmulation, Dreamcast.wiki e repositórios de autores; registrar URL, commit, licença e diferenças de conteúdo de qualquer candidato.

## Parecer

O port completo é uma hipótese tecnicamente plausível, ainda **não demonstrada**. Os bloqueios decisivos são compatibilidade gráfica real, texto, orçamento de memória, áudio simultâneo e manutenção da velocidade da simulação. Não há evidência para prometer FPS, memória final ou equivalência integral. A fase 1 não está concluída enquanto clone, branch, inventário e auditoria de chamadas estiverem pendentes. Ver DEPENDENCIAS.md, MEMORIA.md, PLANO_PORT.md e CONTINUIDADE.md.
