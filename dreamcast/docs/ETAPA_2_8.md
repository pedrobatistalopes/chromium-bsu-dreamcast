# Chromium B.S.U. Dreamcast — Etapa 2.8

Data: 2026-11-12. Branch `dreamcast-port`. Escopo desta entrega: instrumentação de profiling SH-4 e GDI pronta para execução pelo usuário. Conforme orientação, parei as tentativas de automatizar o Flycast e não apliquei otimizações sem medições.

## Estado e telemetria

A leitura automática da janela serial do Flycast Windows não forneceu o texto do convidado; o controle acessível expõe apenas o nome `Text Area`. A porta GDB 3263 também recusou conexão a partir do WSL. Em vez de tirar conclusões desses canais, a nova GDI imprime a telemetria em linhas `[timing]` a cada 50 quadros para você copiar da janela **Flycast Serial Output**.

Cada linha separa:

- `presented_fps`: quadros apresentados por segundo, pelo relógio KOS.
- `simulation_hz`, `logic_steps` e `dropped_ticks`: atualizações de lógica realizadas e prazos descartados; o passo continua em 20 ms.
- `update_avg/max`: atualização original do Chromium, incluindo inimigos, colisões, munição, efeitos e áudio lógico.
- `render_cpu_avg/max`: tempo dentro das chamadas originais de renderização/GLdc, incluindo geração de geometria e eventuais bloqueios ocorridos nesse trecho.
- `swap_submit_sync_avg/max`: duração de `videoSwap()`/`glKosSwapBuffers()`, que inclui flush/submissão GLdc e sincronização que ocorra nesse caminho. Não mede isoladamente o tempo de execução GPU do PVR.
- `input_avg/max`: SDL, polling Maple e mapeamento de entrada.
- `frame_period_avg`: intervalo de apresentação por quadro, incluindo pacing/espera; `frame_work_avg/max`: trecho de trabalho de `drawGL` até terminar o polling/mapeamento de input, sem a espera até o próximo prazo. `idle_wait_avg` e `debt` separam a espera e a dívida restante.

`presented_fps` e `simulation_hz` são contados separadamente. Ambos são registrados ao redor da iteração do loop; a lógica original continua sendo avançada uma vez por prazo consumido em `MainGL::drawGL()`. Prazos vencidos descartados pelo limite de dívida de 100 ms aparecem em `dropped_ticks`, nunca são omitidos silenciosamente.

## Medições fornecidas pelo usuário

O usuário executou a GDI no Flycast e enviou quatro janelas consecutivas de 50 apresentações. Os FPS foram 13,04, 20,49, 29,38 e 32,27. Considerando as 200 apresentações e os períodos médios de cada janela, a média ponderada é **21,0 FPS** ao longo de aproximadamente 9,53 s. Isso confirma que a média de quadros é ruim frente à meta original de 50 FPS. É uma medição desta sessão emulada, não do Dreamcast físico.

Os períodos médios de quadro foram 76,659, 48,810, 34,037 e 30,993 ms. O passo lógico continua em 20 ms, mas `simulation_hz` acompanha o FPS apresentado: 13,04–32,27 atualizações/s. Foram contados 312 prazos descartados nas quatro janelas (136 + 71 + 77 + 28), ou 1,56 por quadro. A lógica não está acelerada; sob carga, progride mais lentamente em tempo real porque o limite de dívida descarta prazos vencidos. A dívida ao fim das janelas foi 112,9–146,2 ms. O limite de 100 ms é aplicado no início da iteração, enquanto o log registra dívida após trabalho de quadro, portanto a dívida de saída pode exceder 100 ms.

O custo dominante varia entre janelas. A primeira tem outlier de entrada de 798 ms (média 16,0 ms) e trabalho máximo de 878 ms, cuja causa não foi determinada. Na segunda, update médio é 25,1 ms, acima do orçamento de 20 ms. Nas duas últimas, render CPU médio é 13,2–13,7 ms e submissão/sincronização agregada é 9,2–9,8 ms; update cai para 6,7–10,7 ms. A evidência aponta custo misto de lógica e renderização/submissão, mais um stall isolado, sem demonstrar um único gargalo constante. Não houve otimização nem comparação antes/depois. `idle_wait_avg=0` nas quatro janelas: não há folga média para pacing. O agregado swap não separa execução GPU de flush, fila e sincronização GLdc/PVR.

## Transparências e inspeção do código

O usuário relata que as transparências continuam ruins. A captura já disponível em `dreamcast/IMG/jogo.png` mostra faixas coloridas nas laterais, um retângulo rosa/branco sob a nave e um quadrado branco no canto inferior direito. Os logs não identificam os draw calls desses retângulos, então não justificam mudança global de alpha/blending. `StatusDisplay::darkenGL()` desenha deliberadamente duas faixas laterais com `shields.png`, alpha de vértice 0,6 e blend convencional; elas correspondem aos painéis laterais do jogo. O quadrado branco e o retângulo sob a nave são artefatos separados e ainda sem atribuição.

A inspeção Dreamcast mostra que `dcLoadImage()` mantém os cinco modos de alpha, converte dados para RGBA e usa `GL_RGBA4` para texturas com transparência; os PNGs originais permanecem intactos. O pipeline troca de `GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA` para `GL_SRC_ALPHA, GL_ONE` antes de power-ups, munição e explosões. Isso é compatível com efeitos aditivos originais, mas um draw call inesperado ou estado não restaurado pode produzir retângulos. A amostra `[render-state]` confirma o estado apenas no início do quadro; não diagnostica cada draw call. A causa dos artefatos, incluindo qualquer problema de quantização/filtragem ARGB4444 ou UV/clamp, permanece sem prova. Nenhuma correção visual foi aplicada.

## RAM/VRAM conforme serial

- Startup: arena 105.224 B, alocados 102.464 B, livres 2.760 B; pico amostrado 102.464 B e mínimo livre 2.760 B.
- Recursos: arena 1.080.072 B, alocados 1.066.624 B, livres 13.448 B. Pool GLdc 5.077.760 B, dos quais 660.736 B usados e 4.417.024 B livres. PVR fora do pool GLdc: 65.480 B livres.
- Menu/gameplay: arena 2.329.352 B; alocados 1.376.128/1.376.856 B; livres 953.224/952.496 B. Pool GLdc usado 681.728 B e livre 4.396.032 B; VRAM livre fora do pool 65.320 B.
- Running: alocados 1.381.064 B, livres 948.288 B; pool GLdc usado 687.104 B e livre 4.390.656 B; livre fora do pool 65.320 B.

Entre as amostras gameplay e running, a alocação de arena cresceu 4.208 B e o uso do pool GLdc 5.376 B. São amostras pontuais, insuficientes para chamar isso de vazamento. `pvr_allocator_free_outside_gldc` não é VRAM total; o pool GLdc observado tem cerca de 4,84 MiB.

## Resultado e próximo diagnóstico

A média de 21 FPS confirma desempenho abaixo da meta; a política de dívida faz a simulação progredir mais devagar em tempo real. Nenhuma mudança foi feita em gameplay, passo de 20 ms, transparência ou assets. A captura identifica as regiões afetadas, mas não permite determinar a textura/comando que as desenha. Próximo teste: instrumentar draw calls dos efeitos/HUD e registrar textura, modo alpha, blend, depth e UV, tratando `darkenGL()` separadamente. O usuário executará o Flycast e fornecerá imagem/log manualmente; não farei captura automatizada.

## Build e validação

- Build SH-4 concluído sem erro. ELF: `dreamcast/build/chromium-bsu.elf`; size: text 1.541.153, data 163.384, BSS 61.940, total 1.766.477 bytes. Arquivo com debug: 11.221.272 bytes. A única advertência C++ relevante continua sendo o possível sequence point indefinido em `HeroAircraft.h:46`, já existente e fora do escopo desta etapa.
- GDI nova: `dreamcast/build/gdi/chromium-bsu.gdi`. O ZIP para transferência contém o descritor e as três faixas: `dreamcast/build/chromium-bsu-gdi-etapa-2.8.zip`.
- Validação aprovada: 100 arquivos da faixa low-density byte a byte e `1ST_READ.BIN` na high-density. O empacotador ainda avisa que a high-density foi truncada no LBA 46.006 para a imagem reduzida de Flycast/ODE; não é GD-ROM padrão.
- Logs: [build](etapa-2.8-build.log), [validação low-density](etapa-2.8-validate-low.log), [validação high-density](etapa-2.8-validate-high.log).
- O usuário executou a GDI e forneceu serial confirmando inicialização, menu, gameplay e quatro janelas de telemetria.

## Artefatos

- ELF: `dreamcast/build/chromium-bsu.elf`.
- GDI: `dreamcast/build/gdi/chromium-bsu.gdi`.
- Pacote para transferência: `dreamcast/build/chromium-bsu-gdi-etapa-2.8.zip`.
