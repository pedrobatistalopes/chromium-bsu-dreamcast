# Etapas 2.2A e 2.2B — vídeo nativo e PNG

2026-11-11. Implementação e compilação das camadas autorizadas, sem integração de texto/áudio e sem execução gráfica. **36/40 módulos originais compilam para SH-4; ainda não há ELF executável do jogo.** Branch dreamcast-port, base 0.9.16.1, eb0469117ac4d1a4e0d58c6a06118924f69bc7e0.

## Resultado verificável

Quatro módulos adicionais passaram: **Image.cpp, MenuGL.cpp, GroundMetal.cpp e StatusDisplay.cpp**. MainSDL e a geometria original do título foram recompilados com as adaptações. Também compilaram os seis objetos de suporte: Video, Textures, TexturePixels, Title, SphereMap e LodePNG. Os 42 objetos resultantes foram inspecionados como ELF32 SuperH relocável; isto não é link ou boot.

Persistem erros em **Global.cpp e AudioOpenAL.cpp** (AL/al.h ausente), **MainGL.cpp e TextFTGL.cpp** (FTGL/ftgl.h ausente). Estes arquivos e seus backends não foram modificados ou substituídos: texto, áudio e integração completa estão fora da autorização atual. Lista integral e diagnósticos: [MODULOS.md](etapa-2.2/MODULOS.md), [compilation.csv](etapa-2.2/compilation.csv) e etapa-2.2/logs/.

Não houve ELF do jogo, CDI/GDI, execução Flycast, demonstração gráfica substituta ou resultado de FPS. Os arquivos .o têm formato ELF relocável, não são executáveis. O alvo `elf` continua recusando link incompleto.

## Vídeo e contexto

O caminho original inicializava SDL_INIT_VIDEO, criava janela/contexto SDL_GL e fazia swap dentro do laço original. A SDL2 instalada não tem suporte OpenGL, por isso esse caminho foi substituído condicionalmente, e não tratado como funcional.

`dreamcast/platform/Video.cpp` assume a propriedade do vídeo: vid_set_mode(DM_640x480, PM_RGB565), glKosInitConfig/glKosInitEx, glKosSwapBuffers e glKosShutdown. GLdc é o único inicializador PVR; autosort e FSAA desabilitados para preservar ordem de submissão e profundidade do renderizador original. Inicialização e encerramento são idempotentes. As APIs de inicialização GLdc são void: retornar do wrapper não é prova de hardware funcionando.

`MainSDL.cpp` usa SDL apenas para timer, eventos e joystick neste caminho. Não solicita SDL_INIT_VIDEO, não chama SDL_GL_CreateContext/SwapWindow/SetAttribute e deixa window/context explicitamente nulos. A configuração visual fica em 640×480, 4:3, preservando o caminho original de projeção em MainGL. Mudanças de resolução do menu são limitadas a esse modo físico. Não se implementou novo mapeamento Maple nesta etapa.

O trecho original desde o delay até a contabilização de frames/eventos permanece byte a byte igual: referência de 50 FPS, autoSpeed, speedAdj e ordem de eventos não foram alteradas. Nenhuma tentativa de converter a simulação para 60 Hz. MainGL, agendamento de fases, quarta fase e progressão permanecem intactos.

## Título, HUD e APIs

| API / comportamento | Tratamento nesta etapa | Limite |
| --- | --- | --- |
| glGenLists/NewList/EndList/CallList/DeleteLists | O caminho Dreamcast submete diretamente textGeometryChromium/BSU com a mesma seleção full/thin. | Não há implementação genérica de display lists; custo por frame precisa de perfil futuro. |
| glTexGeni, GL_SPHERE_MAP e GL_TEXTURE_GEN_S/T | SphereMap.cpp calcula UV por reflexão em espaço do olho, normal por inversa transposta e modelview atual. | Matemática testada; aparência e convenções GLdc ainda sem comparação visual. |
| glTexParameterfv / GL_TEXTURE_BORDER_COLOR | Helper valida que a textura está em CLAMP_TO_EDGE: a cor de borda não é amostrada nesse modo, inclusive no OpenGL original. | Cor de borda amostrada em outros modos continua não suportada e é rejeitada, não simulada com API vazia. |
| gluBuild2DMipmaps | Evitada a implementação que força RGB. Upload RGBA seguido de glGenerateMipmap do GLdc. | GLdc exige texturas quadradas com mipmaps; shields é armazenada em 128×128 com padding e escala UV. LODs distantes precisam comparação, pois padding influencia os níveis mais baixos. |
| GL_PACK_ALIGNMENT | Loader novo só ajusta/restaura UNPACK_ALIGNMENT. | Não implementa operações de readback ou pack. |
| GL_CLAMP legado | GLdc trata como edge clamp; há diagnóstico explícito no carregamento. | A semântica de meia borda do GL_CLAMP desktop ainda não é reproduzida exatamente. É pendência de fidelidade, não incompatibilidade ocultada. |
| glBlendFunc / alpha / profundidade | Chamadas originais mantidas, sem trocar blend aditivo por alpha convencional. | Transparência composta no framebuffer ainda não foi executada/verificada. |

As tabelas de vértices e normais do título não foram editadas; somente a submissão condicional usa o helper de UV. Não houve alteração dos textos do menu ou implementação de fontes. Todas as referências GL/GLU/dc* dos objetos compilados encontram definições nos objetos/archives construídos, conforme auditoria de símbolos; isso não certifica parâmetros, link final ou renderização.

## Dependências isoladas

Nenhum libpng.a, libz.a ou png.h/zlib.h de uma instalação de ports SH-4 foi encontrado nos prefixos examinados. Há headers zlib dentro dos fontes de construção do toolchain; não são instalação de biblioteca para o jogo.

Foi adotado **LodePNG**, commit **7b2893e35891c0c85bee5595caafaf3c2044b409**, em dreamcast/vendor/lodepng. Inclui decoder PNG e inflate próprios; não precisa instalar libpng/zlib no KOS. Compilado para SH-4 com encoder e chunks auxiliares desnecessários desabilitados. Cores grayscale, grayscale+alpha, RGB, RGBA e PNG de 16 bits presentes no conjunto original foram verificados. Licença zlib preservada no fonte fixado; dependência registrada em dependencies.lock.json.

GLdc/GLU continuam no commit d32a07cff0ce2954c8981b3e5092039e6e3b9776, compilados dentro do projeto, sem patch global. Fontes GLdc/LodePNG permanecem sem alterações locais.

SDL2 foi copiada como snapshot verificado (79 headers e libSDL2.a) para dreamcast/prefix, com hashes em sdl2-snapshot.lock.json e script que recusa sobrescrever uma cópia divergente. Continua sem OpenGL e é usada apenas por suas APIs não gráficas. O SDK não é alterado. Headers de ports usados nesta compilação vêm de vendor/prefix; KOS e toolchain são lidos do ambiente existente.

## PNG, formatos e coordenadas

Image::load continua sendo a interface do jogo e encaminha ao backend isolado. Decoder produz RGBA8 canônico, sem inverter linhas ou alterar data/. IMG_ALPHA mantém alpha; IMG_SOLID força 255; IMG_BLEND1/2/3 calculam min(255, (R+G+B)/divisor) com divisores 1/2/3. Isso mantém as regras do loader SDL original, corrigindo a suposição de altura igual à largura ao percorrer imagens retangulares. O ajuste de viewing gamma específico de glpng não foi introduzido neste backend, assim como não existia no loader SDL selecionado na Etapa 2.1.

Texturas opacas usam RGB565; aquelas com alpha usam ARGB4444, preservando alpha suave em vez de substituí-lo por alpha binário 1555. **Alpha8 é preservado exatamente na preparação CPU, mas a conversão para alpha4 quantiza a imagem**; não se afirma igualdade visual de 8 bits no PVR. Quantização, dithering opcional e banding dependem de avaliação visual futura.

powerUpTex.png continua logicamente 185×185: pixels não são redimensionados, há padding até 256×256 com repetição das bordas e escala UV 185/256. Bind aplica a escala na matriz de textura GLdc, que também permite a animação de matriz usada pelo menu. shields.png continua logicamente 32×128, com armazenamento quadrado para os mipmaps. Coordenadas originais dos objetos permanecem iguais.

gndMetalBlip.png mede 2×128, abaixo da largura mínima de oito texels do GLdc/PVR. O backend expande as duas colunas para oito por replicação, mantendo um período da imagem por intervalo UV [0,1]. Dimensões lógicas são preservadas no processamento, mas a filtragem linear dessa expansão pode diferir da textura original: pendência visual explícita.

Cache compartilha apenas chave idêntica de caminho, alpha, mipmap, wrap e filtros. Atribuições de aliases originais em EnemyFleet, Explosions e PowerUps ganharam retenção condicional; liberações correspondentes não destroem uma textura ainda compartilhada. Não se juntam instâncias com IMG_BLEND2/3 ou filtros diferentes. Buffers de pixels são liberados após upload; texturas POT usuais reutilizam o buffer decodificado, sem uma cópia adicional para preparação.

## Validação executada e limites

`python3 dreamcast/tools/validate_pixels.py` compila e executa uma ferramenta de CPU no host com o mesmo decoder/preparador usado no alvo. Um decoder independente em Python, usando apenas stdlib/zlib e filtros PNG, compara os pixels de todos os 65 arquivos nos cinco modos: **325 casos passaram**, incluindo alpha, grayscale, 16 bits, interface, nave, inimigos e efeitos. Padding, dimensões físicas POT/quadradas, expansão do blip e erros de arquivos inválidos/ausentes também foram testados. Há 128 casos de sphere mapping comparados com inversa de matriz por Gauss-Jordan independente.

Este teste **não executa SH-4, glTexImage2D, glGenerateMipmap, alocação VRAM nem blending PVR**. Decoder/upload e adaptadores compilaram realmente para SH-4, mas upload e resultado visual não foram executados. Assim, o carregamento PNG está validado na etapa de CPU no host; carregamento completo no Dreamcast e transparência no framebuffer permanecem sem evidência.

Logs: pixels.log, platform-final.log, summary.log e logs por módulo em etapa-2.2/logs. A primeira tentativa de Textures.cpp encontrou o protótipo GLdc não-const de glDeleteTextures; corrigido com variável local, sem cast permissivo. platform-pass1.log preserva o diagnóstico. O clone LodePNG inicialmente falhou por DNS no sandbox e concluiu após escalonamento para o mesmo diretório isolado.

## Memória e conversão offline

Contando cada PNG uma vez, com armazenamento usado pelo novo preparo: **969.856 bytes** de níveis base a 16 bits, mais **13.652 bytes** calculados para cadeias completas das duas imagens com mipmaps = **983.508 bytes (0,938 MiB)**. Isto não é residência real: existem imagens não usadas, instâncias com alpha/filtros distintos, alinhamentos e reservas do driver. Não incluir automaticamente todos esses arquivos na VRAM simultaneamente.

Maior buffer RGBA base: 256 KiB. Durante decode/conversão podem coexistir buffers; a combinação 185×185 + 256×256 ocupa 399.044 bytes só de pixels. Decoder, buffers compactados, conversão/twiddle GLdc e allocator adicionam memória. Reserva de scratch de 1 MiB continua meta, sem medição. Dois framebuffers RGB565 640×480 continuam 1.228.800 bytes calculados, fora das texturas; reservas PVR/TA não foram medidas.

Conversão offline para RGB565/ARGB4444 twiddled e mipmaps reduziria decode e scratch no console. Deve carregar os mesmos metadados de dimensões lógicas, UV, alpha, filtros e chave do cache. **Nenhum asset original foi convertido ou sobrescrito**, e não foram adotados VQ/1555 silenciosamente. Aprovar qualidade dos formatos e corrigir limites de clamp/LOD antes de fixar um pacote offline de distribuição.

## Parada e pendências

Somente A/B foram implementadas. Faltam paridade exata do GL_CLAMP, avaliação de filtragem do blip/mipmaps retangulares/alpha4 e a primeira execução gráfica. Texto, áudio, startup/link completo, controles Maple completos e VMU aguardam autorização própria. Sem texto/áudio reais não se produziu ELF parcial ou demo para contornar o bloqueio.

Próximo passo depende de nova autorização para os backends restantes; depois, linkar o núcleo completo, preparar recursos /cd e executar no Flycast com logs/capturas. Não declarar título, HUD ou transparência visualmente corretos antes dessa execução. A lógica de 50 FPS, a quarta fase, os recursos originais e o SDK global foram preservados.
