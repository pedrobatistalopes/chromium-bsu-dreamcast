# Chromium B.S.U. Dreamcast — Etapa 3.0 (diagnóstico em andamento)

## Comparação nova: prismas laterais 3D ausentes (12/11/2026)

As capturas `IMG/jogoOriginal.png` e `IMG/ComoEsta.png` mostram que os elementos 3D ausentes são os indicadores de escudo e vida: dois prismas verticais texturizados, azul à esquerda e vermelho à direita, na parte inferior da tela. As faixas finas do HUD e a nave aparecem na captura Dreamcast; não são o objeto em falta.

O draw correspondente está em `StatusDisplay::drawGL()` (`src/StatusDisplay.cpp`): depois de bindar `shldTex`, o bloco `if(config->gfxLevel() > 0)` constrói os prismas com quads 3D em torno de `statPosShld` e seu espelhamento. A mesma função também desenha quads planos grandes em `darkenGL()`; eles são elementos distintos. A imagem atual e o log não identificam ainda se os prismas desaparecem por textura/alpha/estado do GLdc, coordenadas ou projeção/culling. Portanto não apliquei mudança permanente ao draw original.

Foi acrescentada a variante `DC_STATUS_PRISM_DIAG=1`. Ela sobrepõe prismas sólidos ciano e magenta nas mesmas posições, ignorando temporariamente textura, blend, alpha-test e culling somente durante o diagnóstico, e restaura os estados ao final. Se aparecerem, posição/projeção e execução do draw estão confirmadas e a investigação volta ao caminho de textura/estado. Se não aparecerem, investigar projeção/visibilidade/fluxo de `gfxLevel` antes de mexer nos assets. Log único: `[render-state:status-prisms]`.

Build SH-4 padrão restaurado após gerar o pacote de diagnóstico. ELF padrão em `dreamcast/build/chromium-bsu.elf`; a GDI de teste é [chromium-bsu-gdi-etapa-3.0-status-prism-diag.zip](../build/chromium-bsu-gdi-etapa-3.0-status-prism-diag.zip). A estrutura ISO passou `validate_gdi.py` nas sessões low e high. Não executei Flycast nem há captura posterior; nenhuma correção visual dos prismas pode ser declarada ainda. Medição anterior informada pelo usuário: aproximadamente 49,9 FPS na build de desempenho; sem medição comparável desta rodada.

Próximo teste: iniciar gameplay sem pausa com a GDI diagnóstica e enviar uma captura da região inferior esquerda/direita, além da linha `[render-state:status-prisms]`. Não usar essa build como versão final, pois ela desenha blocos coloridos de propósito.

## Capturas recebidas

Capturas atuais fornecidas pelo usuário:

- [menu.png](../IMG/menu.png): tela de menu com a opção “level” selecionada.
- [Novo.png](../IMG/Novo.png): gameplay pausado.
- [IMGMAgenta.png](../IMG/IMGMAgenta.png): teste com as duas faixas laterais magenta sólidas.

O usuário confirma que o menu está correto. Na captura `menu.png`, o logo está detalhado e a segunda opção tem o realce roxo, sem a faixa branca estourada observada antes. O resultado visual confirma a correção do destaque, embora não seja possível identificar pela captura se foi usada a GDI normal ou a diagnóstica sem `drawElectric()`. `Novo.png` mostra nave e HUD no gameplay pausado, mas o brilho central continua difícil de avaliar com a pausa sobreposta. O serial confirma `texture2d=0` antes do título (`binding=143`) e do HUD (`binding=127`); as correções locais de habilitação são necessárias. As capturas são evidência manual do usuário.

## Diagnósticos e correções

### Logo e sprites/HUD

A instrumentação da execução anterior registrou `texture2d=0` imediatamente antes do draw do título. A texturização local foi habilitada antes do logo; o título cromado em `titleNovo.png` confirma visualmente que `reflect.png` agora contribui para o mesh de `drawTitle()` (`textGeometryChromium()` / `textGeometryBSU()`). O mesmo tipo de restauração local foi colocado antes dos sprites do HUD. A imagem nova mostra a nave texturizada. Nenhum modo alpha, asset ou blend global foi alterado.

### Estado GL das imagens laterais

`UVLateral.png` mostra que as faixas laterais não estavam aparentes. `StatusDisplay::darkenGL()` desenha seus quads com `shldTex` (`shields.png`, 32×128), mas não habilitava `GL_TEXTURE_2D`. O serial mostra a flag desligada antes de outros draws texturizados (HUD e título); por isso, estado herdado desativado é a causa provável de `darkenGL()` desenhar os quads sem amostrar a textura. Corrigi localmente habilitando texturização dentro de `darkenGL()` antes do bind e adicionei um log único do estado de entrada `[render-state:sidebars]`. A escala UV calculada no loader continua sendo aplicada em todo bind via camada Dreamcast. A nova GDI precisa ser executada para confirmar as faixas visíveis e conferir o estado registrado.

### Faixa branca da opção selecionada

O draw inicialmente suspeito é `MenuGL::drawElectric()`, executado imediatamente após `drawIndicator()` com `glBlendFunc(GL_SRC_ALPHA, GL_ONE)`. Ele usa `electric.png` e UVs S que percorrem dez unidades apesar do wrap clamp. A captura atual e a confirmação do usuário mostram que o menu está correto: o logo está detalhado e o realce “level” aparece roxo sem a faixa branca estourada. Isso confirma o resultado visual, mas não atribui a causa a `drawElectric()`, pois não se sabe se foi usada a GDI normal ou a variante diagnóstica. A opção diagnóstica segue disponível caso seja necessário identificar a chamada com um A/B controlado.

## Arquivos alterados nesta rodada

- `dreamcast/platform/TextureLoader.h`, `Textures.cpp`, `Telemetry.cpp`: aplicação da escala de textura em todos os binds GL_TEXTURE_2D via adaptador Dreamcast.
- `src/MenuGL.cpp`: guarda de compilação para omitir apenas `drawElectric()` em build diagnóstica.
- `dreamcast/Makefile`: opção `DC_MENU_ELECTRIC_DIAG=1`.
- `src/MenuGL.cpp` e `src/StatusDisplay.cpp`: correção anterior, mantida, de reabilitação local de GL_TEXTURE_2D antes do título e sprites do HUD.
- `src/StatusDisplay.cpp`: habilitação local e log do estado antes de desenhar os painéis em `darkenGL()`.
- `src/StatusDisplay.cpp` e `dreamcast/Makefile`: build `DC_SIDEBAR_SOLID_DIAG=1` que desenha os mesmos quads em magenta sólido, sem amostrar `shields.png`, para separar geometria/visibilidade do caminho de textura.

Assets originais, modos `IMG_ALPHA`, `IMG_SOLID`, `IMG_BLEND1`, `IMG_BLEND2`, `IMG_BLEND3`, gameplay, fase 4, cadência lógica de 20 ms, áudio provisório e `StatusDisplay::darkenGL()` foram preservados.

## Build e validação

Build SH-4 padrão concluída com `./dreamcast/build.sh -B elf disc`:

- ELF atual: [chromium-bsu.elf](../build/chromium-bsu.elf), 11.238.844 bytes (`text=1.544.609`, `data=163.384`, `bss=63.476`).
- GDI atual para validar as laterais: [chromium-bsu-gdi-etapa-3.0-sidebars.zip](../build/chromium-bsu-gdi-etapa-3.0-sidebars.zip).
- GDI diagnóstica geométrica: [chromium-bsu-gdi-etapa-3.0-sidebar-solid-diag.zip](../build/chromium-bsu-gdi-etapa-3.0-sidebar-solid-diag.zip). Esta variante destaca em magenta as mesmas duas áreas laterais.
- GDI anterior que validava somente a matriz UV: [chromium-bsu-gdi-etapa-3.0-uvfix.zip](../build/chromium-bsu-gdi-etapa-3.0-uvfix.zip).
- GDI isolando o efeito elétrico: [chromium-bsu-gdi-etapa-3.0-menu-electric-diag.zip](../build/chromium-bsu-gdi-etapa-3.0-menu-electric-diag.zip).

A captura [IMGMAgenta.png](../IMG/IMGMAgenta.png) mostra as duas faixas magenta no lugar esperado. Isso confirma que `darkenGL()` executa e que geometria, projeção e visibilidade dos quads funcionam; o defeito está no sampling/textura/UV/tint do caminho normal. O serial reporta entrada `texture2d-before=0`, `blend=1`, `alpha-test=0`, `gfx=2`; a matriz registrada é anterior ao bind (1,1), portanto não confirma a escala aplicada à textura lateral. A nova build registra binding e matriz depois do bind. A variante seguinte desenha a mesma textura em branco para verificar o sampling. As GDI padrão e diagnóstica passaram validação estrutural. Não há FPS pós-correção; referência anterior 49,97 FPS.

## Próximo teste manual

1. Executar `chromium-bsu-gdi-etapa-3.0-sidebar-texture-diag.zip`, que desenha `shields.png` com modulação branca e blending padrão.
2. Enviar captura sem pausa e as linhas `[render-state:sidebars]` e `[render-state:sidebars-bound]`. A matriz esperada após bind de `shields.png` é `0.250,1.000`.

Logo e seleção do menu têm evidência visual positiva. A correção UV das laterais está compilada, mas aguarda confirmação em gameplay sem pausa. A causa específica da faixa anterior continua sem isolamento controlado.
