# Chromium B.S.U. Dreamcast — Etapa 2.7

Data: 2026-11-12. Branch `dreamcast-port`. Escopo: medir desempenho no Flycast, investigar as formas translúcidas e documentar RAM/VRAM. Nenhuma mudança de gameplay, áudio ou PNG original.

## Resultado

- A GDI foi executada no Flycast durante três intervalos consecutivos de 30 s. As capturas mostram o jogo original em atividade, com cenário, nave, inimigos, projéteis e HUD. O usuário já havia confirmado manualmente que o jogo inicia.
- O HUD mostrou 27,2, 19,4 e 20,6. Pelo código, `game->fps` é recalculado a cada 50 quadros; essas capturas são amostras de taxas em janelas de 50 quadros, não uma média agregada desta execução nem desempenho comprovado no hardware. A janela serial do Flycast capturada automaticamente ficou preta, e `guest-stdout.log`, `guest-stderr.log` e o log do host não contêm a saída serial do convidado. Portanto não foi possível obter as linhas `[timing]` de três janelas, os tempos médios de quadro/update/render, dívida ou contagem de prazos vencidos.
- O loop permanece com passos lógicos de 20.000 µs, limite de dívida de 100.000 µs e contador explícito de prazos vencidos descartados. Essa política evita recuperação ilimitada; quando não sustenta 50 updates/s, descarta prazos vencidos e desacelera a progressão em tempo de parede. Sem o log do convidado, não há medida desta execução para confirmar a dívida real ou se houve descarte.
- A causa dos retângulos sobre nave/HUD não foi isolada com evidência controlada. A origem provável de algumas barras laterais foi localizada: `StatusDisplay::darkenGL()` desenha intencionalmente painéis texturizados; há ainda efeitos com `heroAmmoFlash`, `heroSuperTex` e `useFocus`. O backend também documenta que GLdc trata o `GL_CLAMP` legado como edge clamp, diferente do sampling com borda transparente do OpenGL desktop. Isso é um candidato técnico, não uma causa comprovada para todos os retângulos.
- Nenhuma alteração global de alpha/blending foi feita. Os cinco modos de alpha permanecem como validados em CPU. As imagens não permitem comparação visual antes/depois no mesmo estado de jogo; logo, transparência correta não está validada e nenhuma correção gráfica é declarada.

## Análise gráfica

O Chromium continua usando as chamadas OpenGL originais por GLdc, que traduz os comandos ao PVR2. O backend consulta o alocador de memória de textura do GLdc/KOS; o jogo não desenha diretamente pela API PVR nativa.

No fluxo original, `MainGL` alterna blending padrão e aditivo antes de desenhar entidades, powerups, munição, explosões e HUD. `StatusDisplay::darkenGL()` desenha os painéis laterais com `shields.png`; o HUD pode desenhar `heroSuper.png`, flashes de motor e ícones/realce de item. As bordas dos PNGs e estados de blending precisam ser examinados por draw call em uma captura repetível antes de alterar wrap, UV ou blend. Desabilitar alpha globalmente esconderia efeitos do jogo e não é uma correção aceitável.

O próximo experimento gráfico recomendado é adicionar um traço temporário restrito aos draw calls suspeitos (textura, modo alpha, wrap, fatores de blend, estado de depth e matriz de textura), ativado por um cenário de jogo repetível; depois comparar o mesmo momento com e sem a adaptação localizada de `GL_CLAMP`. O usuário observou que a saída serial é acessível ao abrir manualmente a janela Flycast Serial Output; a captura automatizada dessa janela ainda não está funcionando.

## RAM e VRAM

O log serial anteriormente fornecido pelo usuário reporta `mallinfo`: 102.464 bytes alocados no startup (3.528 bytes livres na arena); após carregar os recursos, 1.061.584 bytes alocados, 15.160 bytes livres e 15.160 bytes no topo recuperável. São contadores da arena do alocador, não o mapa completo dos 16 MiB de RAM nem um pico global.

O valor anterior `vram_available=65.480` corresponde a `pvr_mem_available()` depois de GLdc reservar seu pool de texturas. No GLdc local, a inicialização reserva para texturas toda a memória PVR disponível menos 64 KiB de margem. Portanto 65.480 bytes livres fora do pool gerenciado não são VRAM total nem memória de textura livre. A telemetria nova consulta `GL_FREE_TEXTURE_MEMORY_KOS`, `GL_USED_TEXTURE_MEMORY_KOS` e `GL_FREE_CONTIGUOUS_TEXTURE_MEMORY_KOS`, além de amostrar picos/menores livres em arena, pool e modos. Como o serial da execução desta etapa não foi coletado, não há números atuais para menu, gameplay, pico de VRAM ou possíveis vazamentos. Nenhum vazamento pode ser inferido apenas das capturas.

## Alterações e validação

- O marcador visual de boot (telas de cores, números e pausas de diagnóstico) foi desativado. Os logs `[boot-marker]` e `[cd-audit]` permanecem no serial; não alteram a inicialização normal nem inserem as pausas dos marcadores. Esta alteração responde à confirmação do usuário de que o jogo já inicia.
- A captura de três intervalos confirmou que a nova GDI continua entrando no jogo e mostra a cena ativa. Isso não valida fidelidade de alpha nem execução em hardware físico.
- Build SH-4 e GDI: `dreamcast/build/chromium-bsu.elf` e `dreamcast/build/gdi/chromium-bsu.gdi`. Size do ELF: text 1.540.165, data 163.384, BSS 61.876, soma 1.765.425 bytes; arquivo ELF com símbolos/debug: 11.218.556 bytes. O tamanho de arquivo não representa RAM residente.
- A validação estrutural/byte a byte aprovou os 100 arquivos na sessão low-density e `1ST_READ.BIN` na high-density. O empacotador emite aviso de que a área high-density foi truncada no LBA 46.005, não no fim GD-ROM padrão; este formato reduzido já inicializou no Flycast, mas não é imagem GD-ROM padrão.
- Capturas do jogo: [intervalo 1](etapa-2.7/flycast-after-01.png), [intervalo 2](etapa-2.7/flycast-after-02.png), [intervalo 3](etapa-2.7/flycast-after-03.png). Capturas da janela serial (preta): [1](etapa-2.7/flycast-after-serial-01.png), [2](etapa-2.7/flycast-after-serial-02.png), [3](etapa-2.7/flycast-after-serial-03.png). Referência visual anterior: [captura manual](etapa-2.7/before-manual.png).
- Logs: [build](etapa-2.7-build.log), [validação low-density](etapa-2.7-validate-low.log), [validação high-density](etapa-2.7-validate-high.log), [teste CPU de alpha/PNG](etapa-2.7-alpha-cpu.log). O teste CPU cobre 65 PNG × cinco modos (325 casos); ele não exercita upload PVR, blending GLdc ou imagem no Flycast.

## Bloqueios e próximo passo

1. Capturar manualmente a saída serial após abrir Flycast e obter pelo menos três linhas `[timing]` consecutivas, além de amostras `[memory:menu]` e `[memory:gameplay]`.
2. Instrumentar draw calls e reproduzir o mesmo estado para localizar a textura/comando que gera cada retângulo; não aplicar correção ampla antes dessa identificação.
3. Com uma linha de base de desempenho disponível, avaliar separadamente o custo de GLdc. Um renderizador PVR nativo pode reduzir overhead de immediate mode, mas é uma substituição grande do backend e não foi iniciada nesta etapa.
4. Áudio continua silencioso provisório; controles/progressão e desempenho no Dreamcast físico continuam sem validação nesta etapa.
