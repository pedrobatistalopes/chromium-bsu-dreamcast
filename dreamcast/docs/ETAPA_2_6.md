# Chromium B.S.U. Dreamcast — Etapa 2.6: renderização e temporização

Data: 2026-11-12. Versão original 0.9.16.1, branch `dreamcast-port`.

## Resultado

O Chromium original continua sendo executado: os registros KOS fornecidos nesta etapa mostram `chromiumOriginalMain`, construção dos recursos e entrada no loop nativo. A captura manual mais recente está em [IMG/jogo.png](../IMG/jogo.png). Ela mostra o cenário metálico, nave, inimigos, tiros e HUD com as texturas originais. A imagem anterior desta conversa mostrava grandes áreas de cor chapada; na nova captura, o mapeamento de texturas está visível. Os retângulos translúcidos que cobrem parte da nave e da HUD ainda precisam de diagnóstico específico de alpha/ordem de desenho. Não atribuo a melhora visual a uma correção isolada sem uma captura controlada do mesmo estado antes e depois.

## 2.6A — relógio e custo dos quadros

O loop anterior usava prazos absolutos de 20.000 µs e nunca limitava a dívida. O `drawGL()` original faz a atualização da simulação e a renderização no mesmo chamado. Quando o custo combinado excede 20 ms, o prazo continua avançando apenas um passo por quadro apresentado; o atraso acumula. O valor anterior de 3.304.581 µs foi medido depois de a inicialização já ter terminado. A criação dos recursos ocorre antes de construir `FixedClock`, portanto os 6,5 s gastos nessa criação não entram diretamente na dívida inicial.

`FixedClock` agora limita a dívida a 100.000 µs, equivalente a cinco passos. Para cada prazo vencido descartado, uma contagem é somada à próxima linha `[timing]`. A chamada de atualização continua usando passo lógico de 20 ms e `speedAdj` continua em 1.0. Se o renderizador não sustentar 50 quadros por segundo, a política desacelera o avanço do jogo em relação ao relógio real; ela não executa vários passos lógicos de uma vez nem descarta atrasos sem registro.

Foi adicionada telemetria SH-4 em janelas de 50 quadros: taxa de atualizações, média e máximo do custo de atualização, renderização e quadro apresentado, espera média, dívida atual e prazos descartados. `createGame()` também registra o tempo de construção/carregamento. No menu, cujos contadores de animação originais são atualizados dentro de `drawGL()`, o passe inteiro entra como renderização; as medições separadas de update/render são mais representativas durante jogo ativo.

O log serial fornecido nesta etapa contém `createGame_us=6536298`, alocação de heap indicada como 1.061.584 bytes e entrada no loop, mas termina antes da primeira linha de janela `[timing]`. A captura manual mostra `49.0` no contador do jogo; isso é uma observação instantânea da tela e não substitui a janela de medição, nem informa a velocidade de emulação do Flycast. Assim, FPS médio, tempo médio de quadro e dívida pós-correção ainda não têm uma medida registrada.

O teste automatizado abre uma instância isolada do Flycast por 20 s. As capturas próprias ficaram nos marcadores de boot/verificação de arquivos — [esta captura](etapa-2.6/flycast-capture-02.png) ainda mostra o número de diagnóstico `78` — antes de alcançar a cena. O Flycast envia os logs do convidado à janela separada **Flycast Serial Output**; `guest-stdout.log` e `guest-stderr.log` ficam vazios e não são evidência de ausência de execução. O usuário confirmou manualmente a abertura do jogo e forneceu o log serial e a captura de gameplay. O trecho serial relevante está em [flycast-user-log-excerpt.log](etapa-2.6/flycast-user-log-excerpt.log).

## 2.6B — renderer, GLdc e texturas

- O renderer original usa projeção perspectiva em `reshapeGL()` e atualiza a modelview nos caminhos de jogo. O Dreamcast agora reestabelece no início de cada quadro o modo `GL_MODELVIEW`, `GL_TEXTURE_2D` habilitado e `GL_MODULATE`, para deixar explícito o estado exigido pelo renderer original entre seus helpers.
- O marcador de estado usa `glGetBooleanv(GL_TEXTURE_2D)`. A implementação GLdc de `glIsEnabled()` não consulta `GL_TEXTURE_2D` e retorna falso para essa enumeração; por isso o primeiro diagnóstico baseado em `glIsEnabled` foi descartado como inválido. O código não usará esse resultado para concluir que a textura está desligada.
- A auditoria do código GLdc confirma suporte a `GL_QUADS`, `GL_TRIANGLES` e `GL_TRIANGLE_STRIP`; não há evidência de que esses primitivos sejam a causa das formas da captura anterior. `GLdc` compila para SH-4 junto ao executável.
- Os caminhos atuais de upload decodificam PNG como RGBA, aplicam os cinco modos originais de alpha (`IMG_SOLID`, `IMG_ALPHA`, `IMG_BLEND1`, `IMG_BLEND2`, `IMG_BLEND3`) e fazem upload em RGB565/ARGB4444 por GLdc. Não alterei assets, fórmulas de alpha, UVs ou dimensões nesta etapa.
- O limite conhecido de `GL_CLAMP` legado permanece: GLdc oferece edge clamp e não reproduz exatamente a meia borda transparente do desktop. A conversão de textura e a captura atual mostram texturas sendo amostradas; não há evidência de falha geral do upload PNG.
- Matrizes de título/sphere mapping, mipmaps retangulares, filtragem, ordem de desenho e os retângulos translúcidos da captura precisam de comparação controlada por objeto. Não foram modificados sem diagnóstico mais preciso.

## Compilação e imagem

O build final desta etapa compilou e linkou para SH-4. O log completo é [etapa-2.6-build.log](etapa-2.6-build.log). A atualização da telemetria não alterou módulos de gameplay.

- ELF: `dreamcast/build/chromium-bsu.elf`, 11.207.164 bytes incluindo debug.
- Memória de seções do ELF: text 1.540.685, data 163.352, BSS 61.876; total 1.765.913 bytes. Isso não inclui heap de execução nem equivale ao tamanho do arquivo em RAM.
- GDI: `dreamcast/build/gdi/chromium-bsu.gdi` e faixas adjacentes.
- O empacotamento foi reconstruído. Validação byte a byte: 100 arquivos na sessão de baixa densidade e `1ST_READ.BIN` na sessão de boot de alta densidade. Logs: [build da GDI](etapa-2.6-disc.log), [validação baixa](etapa-2.6-validate-low.log), [validação alta](etapa-2.6-validate-high.log).
- Telemetria de recursos do serial: `allocated=1061584`, `free_in_arena=15160`, `vram_available=65480`. São valores do allocator GLibc/KOS e do heap PVR naquele instante, não consumo total de RAM/VRAM nem pico de execução.

## Bloqueios e próximo passo

1. Capturar uma janela serial `[timing]` depois de 50 quadros da versão final e comparar o backlog com os 3,3 s anteriores. O log serial é a fonte; a saída padrão redirecionada pelo script do Flycast não recebe o console do convidado.
2. Fazer captura antes/depois com o mesmo nível, posição e estado do jogo para identificar os retângulos translúcidos sobre nave/HUD. Verificar os modos de alpha, `glBlendFunc`, coordenadas UV e ordem de desenho do objeto afetado sem alterar os cinco modos originais.
3. Confirmar resposta dos controles e progressão em sessão mais longa. A imagem mostra cena ativa, mas não comprova controle completo nem todas as fases.

Não foram alteradas regras de gameplay, fase 4, áudio, assets ou o passo lógico de 20 ms. O backend de áudio continua silencioso. Não há alegação de compatibilidade visual completa ou desempenho de hardware real.
