# Chromium B.S.U. Dreamcast — Etapa 2.9

Data: 2026-11-12. Branch `dreamcast-port`. Esta versão prepara telemetria de renderização detalhada. Não apliquei otimizações ou mudanças de alpha. A execução no Flycast continua manual conforme orientação do usuário.

## Instrumentação incluída

- Mantém os contadores gerais da Etapa 2.8: FPS apresentado, frequência lógica, update, render CPU agregado, submissão/swap, input, dívida e prazos descartados.
- Mede min/média/máx em janelas de 50 apresentações para cenário, frota de inimigos, nave, texto, HUD, power-ups, projéteis e explosões/efeitos. O tempo de texto é uma parcela do HUD; não some os dois valores.
- Wrappers de link contam blocos `glBegin`, chamadas de bind/blend/enable/disable/texparameter selecionadas e chamadas `glTexImage2D`. São contagens de chamadas, não de mudanças efetivas de estado. Cada grupo informa média de blocos de desenho, IDs e nomes das texturas ligadas e o número de blocos por textura.
- `swap_submit_sync` ainda mede a duração combinada de `glKosSwapBuffers()` via `videoSwap()`. A API disponível não separa submissão CPU, espera de sincronização e execução GPU; não será atribuído tempo GPU com base nessa duração.
- Ao iniciar o loop, o programa calibra o custo médio do temporizador e o custo dos contadores de bookkeeping. `[profile-overhead]` mostra esses valores e uma ressalva explícita: esse microbenchmark não mede forwarding do wrapper nem trabalho interno do GLdc. `[render-profile] timer_hook_estimate_us_per_frame` estima apenas o custo das duas leituras do timer por amostra instrumentada.
- A instrumentação não coleta histórico suficiente para percentis nesta versão. Min/média/máx são impressos; janelas têm 50 apresentações e mais amostras se o método for chamado múltiplas vezes por apresentação.

## Diagnóstico visual

A captura `../IMG/jogo.png` mostra os painéis laterais originais de `StatusDisplay::darkenGL()`, um retângulo rosa/branco sob a nave e um quadrado branco no canto inferior direito. O serial recebido da GDI 2.9 relaciona a região HUD às texturas `heroAmmoFlash00.png`, `heroAmmoFlash02.png`, `useFocus.png` e `useItem00.png`. A posição e a inspeção do código apontam a chama sob a nave e o overlay do slot como candidatos; nenhum foi isolado ainda.

Os cinco modos de alpha, blending original e PNGs foram preservados. A telemetria confirma que HUD é um grupo de custo variável e mostra os IDs/texturas ligadas; não registra coordenadas por vértice. `GL_CLAMP` legado, quantização `GL_RGBA4`, filtragem e profundidade continuam como hipóteses. O próximo teste compara a chama e o foco do item em isolamento.

## Medições manuais recebidas

O usuário enviou cinco janelas `[timing]` da primeira GDI 2.9: 12,87, 20,47, 17,79, 18,64 e 27,45 FPS, cada uma com 50 apresentações. Usando os períodos médios reportados, a média ponderada é **18,32 FPS** em 13,64 s; houve 427 prazos vencidos descartados (1,71 por quadro). A simulação ainda usa passo de 20 ms. É medição do Flycast, não do Dreamcast físico.

A primeira janela não é comparável ao gameplay estável: mistura a transição menu/jogo, input com pico de 798 ms, 30 uploads de textura e máximos de 878 ms no trabalho de quadro, 335 ms em render CPU e 90 ms dentro de renderização de texto. Nas quatro janelas seguintes, FPS foi 17,79–27,45, período médio ponderado 48,79 ms (20,50 FPS). O custo muda com o estado de jogo: update médio por janela foi 19,8, 25,9, 26,7 e 11,3 ms; render CPU foi 9,7, 14,4, 9,4 e 4,3 ms; swap/submissão/sincronização foi 12,8, 9,8, 11,4 e 14,6 ms. Portanto não há um subsistema único que domine todas as janelas. O swap não prova tempo de GPU; update supera o prazo lógico de 20 ms em duas janelas.

As medições por grupo apontam HUD como custo variável principal da renderização CPU: 6,7, 10,8, 5,8 e 1,2 ms nas quatro janelas posteriores à inicial. Cenário ficou perto de 0,33 ms; inimigos, em geral, perto de 2,3–2,5 ms, com picos de 11,5 ms. Texto ficou em média entre 0,21–0,32 ms depois da primeira janela. Foram 43–50 blocos `glBegin` e 47–58 chamadas selecionadas de API por quadro. Uploads de textura por janela: 30, 1, 0, 2, 1; o primeiro grupo de 30 e picos de texto ocorreram durante a transição inicial/cache de glifos. A calibração estimou cerca de 5,9–8,4 µs/quadro em leituras dos timers, mais bookkeeping pequeno; wrapper forwarding/driver não foi isolado.

## Causa comprovada de custo e alteração de comparação

`dreamcast/platform/Startup.cpp` chamava o `main` original com argumento fixo `--debug`. Isso habilitava `fprintf` a cada movimento de inimigo em `EnemyAircraft_Straight::move()`, contagens de inimigos em `EnemyFleet::drawGL()` e mensagens de munição. As mensagens aparecem repetidamente no serial desta execução e criam trabalho de I/O no loop. Removi somente o argumento de debug forçado; o jogo volta ao default `debug=false`, enquanto `[timing]` e `[render-profile]` permanecem ativos. Essa é a primeira correção controlada para testar FPS; ainda não há resultado da nova compilação.

## Transparências: draw calls candidatos

O perfil associa os artefatos à região de HUD, mas não identifica sozinho qual quad causa cada pixel. O retângulo sob a nave coincide com as chamadas de `StatusDisplay::drawGL()` que usam `heroAmmoFlash[0]` para desenhar a chama do motor em `hero->pos - (0, 0.625, 0)`; o grupo HUD também lista `heroAmmoFlash02` para os flashes de arma. O quadrado inferior direito coincide com o slot de item, que desenha `useFocus.png` sobre `useItem00.png` em `StatusDisplay::drawGL()`. São candidatos fortes por posição/textura, ainda aguardam isolamento visual individual.

O estado de blend chega a `StatusDisplay::drawGL()` como `GL_SRC_ALPHA, GL_ONE` após power-ups/munição/efeitos, assim como no código original desktop. Isso é um estado persistente confirmado, mas não foi provado como causa: os PNGs e os cinco modos de alpha permanecem inalterados. Não alterei blend global nem assets. Próximo teste visual deve comparar apenas a chama `heroAmmoFlash[0]`, depois apenas `useFocus`, mantendo o resto igual.

O timer mantém passo de 20 ms. Não atribuir esses resultados ao hardware real. A nova compilação desligou o debug verboso, e precisa ser medida manualmente para comparar FPS nas mesmas condições. O novo resultado também ajudará a confirmar quanto dos 18–21 FPS era custo de log serial.

## Build e imagem

- ELF: `../build/chromium-bsu.elf`, SH-4. Size da compilação com debug serial desligado: text 1.544.789, data 163.384, BSS 63.444, total 1.771.617 bytes; ELF com debug DWARF: 11.236.528 bytes.
- GDI: `../build/gdi/chromium-bsu.gdi`.
- Pacote transferível atualizado: `../build/chromium-bsu-gdi-etapa-2.9b.zip` (descritor e três faixas).
- Build real e geração da imagem registrados em [build 2.9b](etapa-2.9b-build.log) e [disc 2.9b](etapa-2.9b-disc.log). Validações estruturais: [low-density](etapa-2.9b-validate-low.log), [high-density](etapa-2.9b-validate-high.log). Os 100 arquivos low-density e `1ST_READ.BIN` high-density foram verificados byte a byte. A imagem high-density continua truncada para Flycast/ODE e não é GD-ROM padrão.
- O único warning C++ conhecido continua sendo a sequência potencialmente indefinida em `HeroAircraft.h:46` quando esse módulo é recompilado; não foi introduzido pela etapa.

## Próxima coleta

Execute a GDI 2.9c até uma cena de gameplay estável e envie quatro janelas `[timing]`/`[render-profile]`, mais uma captura da nave e do HUD. Compare a velocidade com o mesmo estado/atividade da execução anterior. Para os artefatos, a imagem deve manter a chama e o slot de item visíveis. Sem Flycast automatizado, o usuário fornece logs/imagens. Não reescrever GLdc, alterar gameplay, alpha global ou áudio nesta etapa.

## Revisão recebida da GDI 2.9b e ação 2.9c

O usuário observou que ainda há engasgos e a cadência segue abaixo dos 50 FPS. No serial da 2.9b, desconsiderando a primeira janela de transição, as janelas de gameplay ficaram aproximadamente entre **35 e 42 FPS**. Em janelas estáveis, `update_avg` está na faixa de dezenas de microssegundos, `render_cpu_avg` normalmente ~1,7–4,4 ms e `swap_submit_sync_avg` ~13–18 ms; logo o update original não explica sozinho o limite atual. `glKosSwapBuffers()` no GLdc fecha a cena e percorre/submete listas opacas, punch-through e transparentes (`_glSubmitQueuedScene`/`SceneListSubmit`), sem chamada de espera explícita por VBlank nesse caminho. A medida do app, porém, continua sendo uma cesta combinada de fechamento/submissão; não é medição GPU.

As amostras também capturaram uploads de textura durante o jogo e picos de até ~60 ms no grupo de texto/HUD em uma janela. O backend de fonte rasteriza glifos sob demanda e emite um `glTexImage2D` por glifo. Como teste direcionado, `dreamcast/platform/Font.cpp` agora pré-carrega os 95 codepoints ASCII imprimíveis na criação da fonte, antes do loop; o cache continua compartilhado e a renderização mantém os quads/texturas originais do port. Isso desloca custo e memória para o startup; **a redução de travadas ainda não está validada pelo usuário**. Não altera a cadência ou gameplay. As quedas restantes podem envolver custo de submissão GLdc e atividade do emulador; aguardam nova telemetria comparável.

Build de teste: [ELF](../build/chromium-bsu.elf), size SH-4: text 1.544.921, data 163.384, BSS 63.444, total carregável 1.771.749 bytes (ELF ~11 MB com DWARF). Pacote: [GDI 2.9c](../build/chromium-bsu-gdi-etapa-2.9c.zip), contendo descritor e três faixas. Build/disc/validações estão nos logs [build](etapa-2.9c-build.log), [disc](etapa-2.9c-disc.log), [sessão low](etapa-2.9c-validate-low.log) e [boot high](etapa-2.9c-validate-high.log). As duas sessões ISO passaram validação estrutural byte a byte; isso não comprova execução nem desempenho. Não executei Flycast nesta revisão.

Os artefatos gráficos de transparência continuam sem causa isolada: logs associam candidatos à chama `heroAmmoFlash[0]` e ao overlay `useFocus`, mas ainda não há captura comparável/experimento isolado que justifique mudar blend ou alpha. Não foram feitas alterações visuais nesta revisão.

## Revisão 2.9c enviada pelo usuário e build 2.9d

Na execução manual da GDI 2.9c, as janelas estáveis ficaram em geral entre **36 e 41 FPS**, com `teximage_uploads=0`. O pré-carregamento deslocou os uploads iniciais (e elevou uso de VRAM GLdc de ~690 KB para ~752 KB), mas não levou a taxa aos 50 FPS. O primeiro bloco ainda é de transição/input: 13,25 FPS, input máx. 794 ms, trabalho máximo ~874 ms; não representa gameplay estável. Em blocos seguintes, update ~12–87 µs, render CPU em geral ~1,7–3,1 ms e `swap_submit_sync` ~14–18 ms; picos de render/projéteis chegam a ~12 ms.

Há uma correlação plausível para as pausas “a cada ~2 s”: a 2.9c imprimia um perfil de várias linhas/nomes de texturas a cada 50 quadros (aprox. 1,2–1,4 s na taxa observada), além de amostrar/emitir memória a cada 250 quadros. `printf` KOS para serial é síncrono, mas a duração ainda não tinha sido medida, portanto isso permanece hipótese, não causa comprovada.

Na build 2.9d reduzi a amostragem impressa para 250 apresentações (~5 s a 50 Hz), removi as listas de nomes/IDs de textura do log padrão e mantive agregados por grupo, draw calls, estado e uploads. A linha `[timing]` agora inclui `serial_output_prev` medido, que indica o tempo decorrido durante a saída anterior (perfil + memória). O relógio continua a acumular 20 ms lógicos por passo; não alterei gameplay. O objetivo é testar se as pausas acompanham o custo serial reduzido. ELF gerado: text 1.544.133, data 163.384, BSS 63.444, total 1.770.961 bytes. GDI: [pacote 2.9d](../build/chromium-bsu-gdi-etapa-2.9d.zip). Build, disc e verificações estruturais: [build](etapa-2.9d-build.log), [disc](etapa-2.9d-disc.log), [low](etapa-2.9d-validate-low.log), [high](etapa-2.9d-validate-high.log). Não executei o Flycast.

**Validação pendente:** rodar a GDI 2.9d manualmente e comparar duração percebida das pausas, `serial_output_prev`, FPS, `frame_period_avg` e `dropped_ticks`. Se o congelamento ocorrer junto a valor alto de `serial_output_prev`, a origem serial fica confirmada; se continuar com saída curta, o próximo alvo é dividir temporalmente `_glSubmitQueuedScene`/`SceneListSubmit` e estudar pacing/espera KOS, sem assumir custo GPU.

## Medições recebidas da GDI 2.9d e mitigação 2.9e

O usuário relata melhora, mas ainda percebe travadas menos frequentes. A primeira janela de 250 quadros foi de transição: 35,99 FPS, 97 prazos descartados, pico de input 804 ms e pico de frame ~884 ms. Não é comparável ao jogo estável. As quatro janelas seguintes registraram 49,47, 49,57, 48,42 e 48,49 FPS (média aritmética **48,99 FPS**), com 2–8 prazos descartados por 250 apresentações. O passo lógico continua 20 ms.

Nas janelas estáveis, update ficou em 25–44 µs, render CPU em 2,2–2,6 ms (um máximo de 5,0 ms), e `swap_submit_sync` em 14,7–17,6 ms. Uploads de textura: zero. `serial_output_prev` foi 160–163 ms para os relatórios compactos mais a linha periódica de memória, antes impressos a cada 250 apresentações (~5 s). Isso confirma uma pausa serial longa e periódica no próprio processo, suficiente para explicar travadas observadas nesse ritmo; não prova que seja a única fonte de qualquer travada ocasional.

Mitigação 2.9e: a saída de perfil fica a cada 3.000 apresentações (~60 s a 50 FPS) e removi o log periódico `memory:running`; logs de mudanças de modo e boot continuam. Isso reduz a frequência do custo serial em 12 vezes e elimina sua linha periódica de memória. O tempo continua medido em `serial_output_prev`. Não alterei lógica, gameplay ou apresentação. Build atual: ELF SH-4 text 1.544.101, data 163.384, BSS 63.444, total 1.770.929 bytes. [GDI 2.9e](../build/chromium-bsu-gdi-etapa-2.9e.zip). Build e verificações: [build](etapa-2.9e-build.log), [disc](etapa-2.9e-disc.log), [low](etapa-2.9e-validate-low.log), [high](etapa-2.9e-validate-high.log). A GDI passou validações estruturais; não foi executada por nós.

Próximo teste manual: jogar por pelo menos 60–90 s e observar se ainda há pausa sincronizada com a linha de telemetria (uma vez por minuto), além de enviar FPS/dropped_ticks e `serial_output_prev`. Se a pausa continuar fora do relatório, investigar picos de submissão GLdc e pacing; `swap_submit_sync` ainda é 14–18 ms em média, mas não é uma medida de GPU.

## Validação manual da GDI 2.9e recebida

O usuário avaliou o desempenho como agora aceitável. A primeira janela de 3.000 apresentações mediu 47,32 FPS e 169 prazos descartados, mas inclui a entrada/transição: pico de input 782 ms, texto 10,5 ms e frame 862 ms. A janela seguinte, já estável, registrou **49,97 FPS**, 3.000 passos lógicos, **2 ticks descartados**, período médio de 20.013 µs, `render_cpu_avg=3.216 µs`, `swap_submit_sync_avg=16.086 µs` e **zero uploads de textura**. É a melhor medição sustentada fornecida até aqui, obtida no Flycast e não no Dreamcast físico.

O perfil nessa janela inclui efeitos ativos (`effects_us=939/11274`, média/máximo; 41,3 draw blocks), sem redução dos recursos originais. `serial_output_prev=107.346 µs` registra que a telemetria ainda gera uma pausa isolada ao fim da janela de 3.000 quadros; a frequência caiu para cerca de uma vez por minuto. O usuário considera o comportamento geral aceitável. Manter a 2.9e como referência e não fazer novas alterações de desempenho sem outro problema observado.
