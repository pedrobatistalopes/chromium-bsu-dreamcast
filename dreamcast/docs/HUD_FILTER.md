# Molduras e medidores laterais — 16/11/2026

O usuário confirmou música e efeitos funcionando na build anterior. As novas capturas `IMG/EstaSemAssimSemimagens.png` e `IMG/ImagensdoLado de powerUps.png` destacam a ausência das molduras laterais e dos prismas azul/vermelho. Os ícones das vidas e as barras finas de munição aparecem. A captura atual está pausada, mas o HUD é desenhado também na pausa.

Os elementos ausentes compartilham `shldTex`, carregada de `shields.png`. A correção anterior de restauração de textura não resolveu esses elementos na imagem enviada. A investigação identificou um problema adicional no filtro: o carregamento usava `GL_LINEAR_MIPMAP_LINEAR`, que o GLdc local traduz em `GPU_FILTER_TRILINEAR2` (`vendor/GLdc/GL/state.c`). Essa seleção é a segunda passagem ponderada do filtro do PVR; não há uma segunda submissão complementar dos desenhos do HUD no jogo. A contribuição pode ficar atenuada ou nula, sendo compatível com os elementos ausentes.

No ramo Dreamcast de `StatusDisplay::loadTextures()`, o filtro agora é `GL_LINEAR_MIPMAP_NEAREST`. No GLdc local ele seleciona `GPU_FILTER_BILINEAR` mantendo mipmaps, sem ponderar entre duas passagens. A alteração fica somente na textura compartilhada pelas molduras e medidores. Assets, cores, alpha, geometria, posições, escala UV e áudio foram preservados. O desktop continua com o filtro original.

A relação visual ainda precisa de confirmação no Flycast; não foi executado emulador nesta rodada. Não há nova medição de FPS ou validação visual automática. O diagnóstico é fundamentado na captura e no mapeamento do filtro no código local.

## Verificação e artefato

- Compilação/link SH-4 e geração da GDI passaram (`build/hud-filter-build.log`).
- Validação byte a byte dos 100 recursos na sessão baixa e do executável na sessão alta passou (`build/hud-filter-validate-{low,high}.log`).
- ZIP verificado: `build/chromium-bsu-gdi-hud-filter.zip`, com `.gdi` e as três faixas referenciadas.
- `git diff --check` passou.

Extrair todas as faixas e abrir o `.gdi`. Conferir a moldura que acompanha as vidas na direita, a moldura da munição à esquerda e os medidores azul/vermelho na parte inferior. O serial identifica a build por `[render:hud-shields] single-pass bilinear mip filter (GL_LINEAR_MIPMAP_NEAREST)`. Solicitar uma captura sem pausa para comparar com a referência. Caso ainda faltem elementos, o próximo teste deve isolar o upload/mip sampling de `shields.png`, sem alterar simultaneamente a geometria ou o blend.
