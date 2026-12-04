# Dependências e estratégia proposta

Estado: levantamento parcial em 2026-11-11. Não instalar, reconstruir ou atualizar SDK/ports nesta fase.

A [configuração do port web baseado em 0.9.16.1](https://github.com/midzer/chromium-bsu/blob/master/configure.ac) identifica C++, Autotools, OpenGL/GLU, alternativas de janela SDL/SDL2/GLUT, áudio OpenAL/ALUT ou SDL_mixer, imagens glpng/SDL_image e texto GLC/FTGL. Há integração gettext e fontconfig opcional. Revalidar opções e macros na tag oficial; não copiar a configuração desse fork sem revisão.

| Componente | Decisão preliminar para Dreamcast |
| --- | --- |
| KOS e SH-4 C++ | Obrigatórios; confirmar libstdc++, ABI e flags no build futuro |
| GLdc e GLU | Prioridade; receita libGL presente, instalação não comprovada |
| SDL 1.2 | Primeira alternativa de compatibilidade se integrar corretamente ao GLdc e preservar input; receita local presente |
| SDL2 | Código local e libSDL2.a presentes; avaliar backend Dreamcast/contexto GL antes de usar |
| Maple | Prioridade para controles; converter estados para ações originais, manter teclado/mouse opcionais |
| OpenAL | Avaliar libAL/ALdc local antes de descartar; receita presente, biblioteca não localizada |
| ALUT | Header alut.h aparece na receita libAL; isso não comprova cobertura nem equivalência a freealut |
| SDL_mixer | Alternativa para preservar interface; não localizada receita SDL_mixer no kos-ports inspecionado |
| SDL_image/glpng | Não presumir disponíveis; avaliar libpng+zlib ou stb_image preservando canais e alpha |
| GLC/FTGL | Risco de dependências e funções GL; avaliar FreeType/atlas com a interface Text original |
| Fontconfig | Evitar descoberta de fontes do host; fornecer fonte licenciada com caminho explícito |
| gettext | Preservar traduções; avaliar tabelas/catalogs sem depender de locale do desktop |
| GLUT, X11, áudio de desktop | Não necessários ao backend nativo proposto |
| Make/Autotools | Preservar arquivos originais; Makefile separado em dreamcast/ após autorização |

## Áudio AICA

Não escolher mixer sem medir recursos. Comparar o subconjunto OpenAL realmente usado com a implementação ALdc e seu carregamento WAV. Se compatível, essa pode ser a adaptação menor. SDL_mixer mantém uma alternativa de interface, mas pode implicar mixer em SH-4 e port adicional.

Se necessário, criar backend AICA que implemente a interface Audio do jogo: efeitos, música, volume, pan, pausa, loops e concorrência. Os headers locais KOS oferecem `snd_sfx_load`, `snd_sfx_play`, `snd_sfx_play_ex` em dc/sound/sfxmgr.h e `snd_stream_alloc` em dc/sound/stream.h. A presença das APIs não demonstra que atendem todas as operações do jogo. Não inicializar dois drivers/mixers concorrentes para a mesma AICA. Música deve usar streaming quando necessário, sem remover faixas.

## Dependências transitivas e preservação

Fixar commits, licenças e hashes antes do build. A versão de uma receita Git não garante um snapshot imutável. Preservar COPYING e licenças de recursos; verificar separadamente fontes, música, imagens e sons. Não confundir GLC (biblioteca de texto) com GLdc (renderização Dreamcast). Não usar bibliotecas de desktop acidentalmente via pkg-config; a primeira configuração cruzada deverá ter prefixos isolados.

A biblioteca estática libSDL2.a inspecionada tem 6.275.520 bytes em disco. Isso não é consumo de RAM: archive inclui membros que podem não ser linkados e metadados. Nenhuma medida de ELF ou memória em execução existe.
