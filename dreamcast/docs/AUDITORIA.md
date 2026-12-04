# Auditoria FASE 1 — Chromium B.S.U. 0.9.16.1 / Dreamcast

## Atualização após autorização — Etapa 2.1

A Etapa 2.1 foi autorizada e executada em 2026-11-11. Resultado: 32/40 módulos originais compilados para SH-4, oito bloqueados por dependências/APIs. GLdc e GLU foram obtidos e construídos somente em dreamcast/; SDL2 instalada tem OpenGL desabilitado. Nenhum ELF do jogo ou execução. A quarta fase e a lógica de 50 FPS permanecem intactas. Ver [ETAPA_2_1.md](ETAPA_2_1.md) para evidências e correções. O texto abaixo é o registro histórico da FASE 1; suas afirmações de ausência de compilação e de fontes GLdc descrevem aquele momento.

Atualização: 2026-11-11. Auditoria estática do checkout concluída para orientar a FASE 2; compatibilidade e desempenho em execução ainda não demonstrados. Nenhuma compilação, instalação, execução em emulador ou modificação do SDK foi realizada. Apenas dreamcast/ foi acrescentado.

## Base e evidências

- Repositório Linux: `/home/pedro/Dreamcast/projetos/chromium-bsu`; branch `dreamcast-port`.
- HEAD e tag `0.9.16.1^{commit}`: `eb0469117ac4d1a4e0d58c6a06118924f69bc7e0`; configure.ac confirma 0.9.16.1.
- origin: `https://git.code.sf.net/p/chromium-bsu/code`.
- Checkout inicialmente limpo. Nenhum AGENTS.md encontrado na busca no diretório pai do projeto. As cinco fontes provisórias foram copiadas e preservadas sem edição em `provisorios/`; estes cinco documentos principais substituem suas conclusões antigas. Escrita e clone já não são bloqueios.
- Análise local, sem depender do fork web. Referências arquivo:linha referem-se ao commit acima.
- Inventário reproduzível: `python3 dreamcast/tools/audit_assets.py`. Não usa compilador nem bibliotecas externas. ASSETS.csv registra tamanho/SHA-256 de todos os 92 arquivos em data/; IMAGENS.csv e AUDIO.csv leem os cabeçalhos; CHAMADAS.csv registra ocorrências lexicais sem comentários, inclusive macros e ramos condicionais. Não é rastreamento de execução nem pré-processamento C++.

## Núcleo e conteúdo

| Área | Evidência e implicação |
| --- | --- |
| Inicialização e residência | Global.cpp:208 cria renderizador, efeitos, inimigos, jogador, munições, HUD, power-ups, cenário, menu e áudio juntos. Menu e jogo compartilham recursos; não somar apenas o que está visível. |
| Fases | ScreenItemAdd.cpp:138 seleciona `(gameLevel-1)%3`, embora declare case 3 e implemente loadLevel4 em :520. A quarta fase está no código mas é inacessível pelo seletor normal. FASE 2 deve preservar todo o conteúdo e tratar a correção para `%4` como mudança explícita e verificável, sem aplicá-la nesta auditoria. |
| Inimigos e chefes | EnemyAircraft.h enumera Straight, Omni, RayGun, Tank, Gnat e Boss00/Boss01; ScreenItemAdd.cpp define ondas e agenda de recursos em C++, não em arquivos externos de fases. EnemyAircraft_Boss00/01.cpp contêm o comportamento dos chefes. |
| Tempo | MainSDL.cpp:154 desenha antes do input; :175 usa SDL_Delay; :208 calcula FPS e ajusta speedAdj com referência de 50 FPS. MainGL.cpp:208–223 atualiza entidades e incrementa gameFrame junto ao desenho. Não é simulação já independente do render. Vsinc 60 Hz exige preservar a cadência de eventos, inclusive sons atrasados em frames, e rever pausa/transições. |
| Persistência | Config.cpp:150 e HiScore.cpp:170 dependem de HOME/arquivos desktop. Implementar caminhos de mídia e VMU com tratamento de ausência/erro. |
| Dados | main.cpp:194 procura CHROMIUM_BSU_DATA, HOME, PKGDATADIR e ../data. Fixar caminho `/cd/...` no backend; preservar nomes e maiúsculas. |

## OpenGL / GLdc

Render fixo imediato: glBegin/glEnd com QUADS, TRIANGLES e TRIANGLE_STRIP, vértices/UV/cores, matrizes, texturas e blending. Não há pipeline de shaders. A lista por arquivo/linha está em CHAMADAS.csv. Ausência de chamadas diretas de framebuffer readback/stencil não comprova ausência em FTGL/GLC.

| Família real | Local principal | Situação e ação |
| --- | --- | --- |
| Transformações/projeção | MainGL.cpp:456, glMatrixMode/Push/Pop/Translate/Rotate/Scale; gluPerspective | Validar convenções, clipping e viewport no snapshot GLdc a selecionar. |
| Texturas e upload | Image.cpp:46–190; glGen/Bind/DeleteTextures, TexImage2D, TexParameter*, PixelStorei/GetIntegerv | Loader deve converter luminância, LA, RGB e RGBA, respeitar pitch, alinhamento e alpha; escolher formato PVR por conteúdo. |
| Mipmaps | Image.cpp:174; MenuGL.cpp:111; StatusDisplay.cpp:84 | Há mipmaps reais para reflect e shields; não removê-los por omissão. GLU ou geração equivalente deve ser validada. |
| Transparência/profundidade | MainGL.cpp:89–118, MenuGL.cpp:393 e :704 | SRC_ALPHA/ONE_MINUS_SRC_ALPHA e SRC_ALPHA/ONE coexistem; alpha test GREATER 0.2, LEQUAL e depth mask. Conferir listas translúcidas/PVR e ordem, especialmente partículas e título. |
| Título 3D | MenuGL.cpp:109–155 e :704; textGeometry*.cpp | Sphere map (TexGeni, GEN_S/T), normais e display lists reais. Não assumir suporte só por nome de função; se necessário reproduzir UV e cache de geometria mantendo título/efeito. |
| Multitextura ARB | GroundMetalSegment.cpp:245–318 | Está sob EXPERIMENTAL. Não é requisito do caminho padrão; não confundir resultado lexical com chamada ativa. |
| Outros estados | MainGL.cpp:115–118; GroundMetal.cpp:86 | Normalize desabilitado, PointSize/LineWidth unitários; border color é condicional. Avaliar semântica e parâmetros, não só símbolos. |
| Sincronização | Global.cpp:271–302 glFinish | Revisar custo e necessidade nas transições; não remover sem validar apresentação. |
| Texto | TextFTGL.cpp:37 usa FTBufferFont; TextGLC.cpp chama glc* | FTGL pode emitir GL não visível no jogo; biblioteca não auditada/instalada localmente. Preferência por backend de atlas na interface Text. |

**Bloqueio de cobertura:** o SDK examinado contém receita libGL 1.1.1, mas não fontes GLdc, headers GL/gl.h instalados nem libGL.a/libGLU.a localizados. Portanto nenhuma chamada recebeu selo de compatibilidade GLdc. Fixar snapshot e confrontar implementações/stubs é porta de entrada da FASE 2, antes de interpretar sucesso de link como suporte gráfico. Não instalar no KOS existente nesta fase.

## Controles

MainSDL_Event.cpp:341–474 separa menu, combate e estados de morte. Combate inclui mover, manter tiro, próximo item, usar item, pausa e próxima música; Escape controla retorno/menu. Existem atalhos diretos 0/9 para itens. O joystick atual (:693–722, consultar CHAMADAS.csv para APIs) apenas transforma eixos 0/1 em movimento suavizado; qualquer botão incrementa/decrementa o contador de tiro. Não atende o controle completo do Dreamcast.

Proposta Maple: analógico com deadzone para movimento; direcional para menu e movimento; A tiro/confirmar; B usar item/voltar; X próximo item; Start pausa/iniciar; Y próxima música. Preservar ação de soltar tiro, diagonais, navegação dos recordes e reconexão. Encaminhar às ações originais em vez de sintetizar todo botão como tiro; teclado/mouse permanecem caminhos opcionais. Testar mapeamento em cada estado.

## Parecer e bloqueios

Recursos cabem plausivelmente no orçamento, mas viabilidade final depende de GLdc, texto, cadência e consumo dinâmico. Não há promessa de FPS. Bloqueios de implementação: GLdc/GLU sem snapshot instalado, ALdc/ALUT sem cobertura confirmada, fonte não empacotada, joystick incompleto, persistência desktop, NPOT/alpha e decisão da quarta fase. SDL2 local tem integração GLdc no fonte, mas isso não comprova que o archive instalado a contém ou que funciona.

Pesquisa histórica de ports Dreamcast continua apenas o registro provisório, não foi ampliada nesta sessão. Nenhum port prévio foi usado como base. Não afirmar inexistência. Ver DEPENDENCIAS.md, MEMORIA.md e PLANO_PORT.md. A compilação depende de autorização explícita do usuário.
