# Dependências — verificação do fonte oficial

## Estado atual — Etapa 2.1

Compilação autorizada para Etapa 2.1 e realizada em isolamento. GLdc fixado em d32a07cff0ce2954c8981b3e5092039e6e3b9776; libGL.a e libGLU.a construídas em dreamcast/build/gldc. Sem instalação global. SDL2 global tem SDL_VIDEO_OPENGL indefinido e archive sem exports DREAMCAST_GL_*; precisa de build isolado ou backend KOS direto na próxima etapa. AL/ALUT, SDL_image e FTGL faltam e causaram erros reais. Display lists, sphere map e border color não têm as APIs exigidas nesse GLdc; GLU mipmaps força RGB e exige adaptação para alpha. Nenhuma dependência removida ou substituída por stub. Detalhes, lock, hashes e logs em [ETAPA_2_1.md](ETAPA_2_1.md). O levantamento abaixo é o histórico anterior à compilação.

Data: 2026-11-11; base eb0469117ac4d1a4e0d58c6a06118924f69bc7e0. Não houve instalação ou build.

configure.ac e src/Makefile.am confirmam C++, OpenGL + GLU obrigatórios no build desktop, texto GLC ou FTGL >= 2.1.3, janela SDL2/SDL >= 1.1.6/GLUT, áudio OpenAL + freealut ou SDL2_mixer/SDL_mixer e imagem glpng/SDL_image. gettext externo integra traduções. Fontconfig é opcional quando se fornece fonte explícita. A seleção prefere GLC, SDL2, OpenAL e glpng quando disponíveis; não deixar autodetecção do host definir o alvo.

| Componente | Evidência local / decisão proposta |
| --- | --- |
| KOS/toolchain | KOS em /home/pedro/Dreamcast/sdk/kos: git describe v2.2.2-92-g74faced4-dirty, preservado. Versão GCC 13.2.0 e header KOS 2.2.3 são registros provisórios; versão do header não representa checkout limpo. Nenhum compilador invocado nesta sessão. |
| GLdc/GLU | Receita kos-ports/libGL 1.1.1, repositório Git não fixado em commit. Fontes/headers/bibliotecas não encontrados no SDK examinado. Cobertura pendente. |
| SDL2 | libSDL2.a e libSDL2main.a presentes em kos/addons/lib/dreamcast. Fonte SDL2-Dreamcast HEAD ba6fd40d05ac2b327c71aa96596c9fc631833a65, com alterações prévias em cmake/sdlplatform.cmake e backup. Não tocados. |
| Contexto SDL2/GLdc | src/video/dreamcast/SDL_dreamcastopengl.c:115 chama glKosSwapBuffers; :120 glKosInit; CreateContext chama Initialize; Shutdown chama glKosShutdown. Não inicializar PVR/GLdc novamente no jogo. Attributes são copiados para contexto; isso não prova que o framebuffer real os atende. Falta comprovar opções de build/proveniência do archive instalado. |
| SDL 1.2 | Receita disponível, libSDL.a não encontrada no SDK. Alternativa; SDL2 é agora o primeiro candidato pela integração local observada. |
| Imagem | libpng+zlib ou decoder equivalente atrás de Image::load; não presumir SDL_image ou glpng instalados. Preservar regras IMG_BLEND1/2/3, incluindo alpha derivado da intensidade. |
| Texto | FTBufferFont e GLC exigem auditoria transitiva; nenhum TTF/OTF acompanha data/. Backend de atlas com métricas e cobertura UTF-8 é candidato, com fonte licenciada explícita. Não substituir textos por ASCII silenciosamente. |
| Áudio | Receita libAL 1.0.0 aponta ALdc, mas libAL.a/fontes não localizados no SDK. SDL_mixer não comprovado instalado. Comparar APIs antes de escolher ALdc ou backend AICA próprio. |
| Arquivos / VMU | Separar recursos em /cd da configuração/recordes persistentes; evitar dependência de HOME. |
| Build | Makefile isolado em dreamcast/ futuramente. Não executar configure desktop para reaproveitar detecções. Não alterar KOS ou outros projetos. |

## Áudio: contrato real

Audio.cpp:41–49 mapeia nove WAV. Os MID são distribuídos, mas não são os arquivos escolhidos pelo runtime. AudioOpenAL::loadSounds carrega todos os nove buffers de uma vez, inclusive os dois loops curtos de música. Usa ALC device/context, listener/source position, gain, loop, play/stop/pause, erro, consulta de estado e ALUT. Extensões LOKI são opcionais, não requisitos dos sons padrão. ALUT moderno usa alutInitWithoutContext, alutCreateBufferFromFile, alutGetError e alutGetErrorString; apenas existir alut.h não basta.

Audio.h define 9 tipos, NUM_EXPLO=2, NUM_EXPLO_POP=6: OpenAL solicita 15 sources (9 + 1 + 5), com buffers compartilhados, não 15 cópias de WAV. O backend limita uma solicitação por tipo/frame, mantém fila de atrasos e posicionamento. Backend alternativo deve preservar isso.

AudioSDLMixer.cpp:65 abre 22050 Hz, estéreo S16, bloco 512; carrega todos com Mix_LoadWAV, reserva canal 0 para música. Seu playSound ignora posição e atraso. pauseGameMusic usa Mix_PauseMusic/ResumeMusic, mas música toca via Mix_PlayChannel: potencial bug upstream, não evidência de pausa correta. Preferir contrato mais completo do OpenAL para paridade.

Os loops originais são pequenos: streaming não é obrigatório para estes WAV. Playlist externa e CD de áudio são funcionalidades desktop separadas; decidir suporte/equivalência antes de declarar port completo. Não inicializar mixers concorrentes na AICA.

## Preservação

COPYING registra Clarified Artistic License; data/wav/license.txt contém aviso de Brian Redfern. Preservar avisos originais e documentar alterações; completar inventário de avisos da fonte e das futuras dependências antes de distribuição. Escolha de nova fonte e sua licença é pendência concreta. Receitas e tamanho de archives não provam ABI, conteúdo linkado, licença de todos os recursos ou consumo em RAM.
