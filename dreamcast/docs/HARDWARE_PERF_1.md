# Desempenho no hardware — rodada 1, 17/11/2026

Usuário confirmou os três encontros de chefes funcionando no Dreamcast físico. Gameplay em torno de 40 FPS ou menos; menu muito lento. Captura `IMG/DesempenhoHardwareReal.jpeg` mostra 40,0 FPS em gameplay. Não há baseline numérica do menu nem serial desta execução.

## Alterações

- `platform/SphereMap.cpp/.h` e `Title.cpp`: prepara a matriz inversa transposta uma vez por mesh do título, em vez de recalcular cofatores/determinante para cada vértice. Mantém reflexão dependente da posição, normalização e geometria original. O caminho preparado é comparado a uma referência independente de inversão de matriz nos testes CPU.
- `platform/Textures.cpp`: remove aplicação duplicada da matriz UV em `dcBindTexture`. O wrapper de link `__wrap_glBindTexture` continua aplicando a escala para todos os binds, incluindo atlas de fonte; não se omite o reset por bind, pois o menu modifica a matriz de textura.
- GLdc local em `RelWithDebInfo`, com `NDEBUG` e LTO habilitados. `GLDC_FAST_MATH=OFF` preserva regras de ponto flutuante. `-fno-strict-aliasing` protege os acessos por reinterpretacão usados pela biblioteca. A configuração anterior era Debug, mas o wrapper KOS já adicionava `-O2`; portanto não se atribui ganho a uma suposta passagem de O0 para O2. A aplicação também já recebia O2; agora explicita o nível e desativa strict aliasing.

Sem redução de resolução, efeitos ou quantidade de entidades. Sem mudanças na simulação de 20 ms, agendamento, chefes, áudio ou seleção de fases. Não há ganho em FPS medido desta build ainda, nem execução do Flycast por nós.

## Verificação e pacote

Build completa SH-4 e link concluídos. ELF: text 1.562.465, data 163.480, BSS 63.508 bytes; soma 1.789.453 bytes, não pico de RAM. Testes CPU: 325 combinações PNG/alpha, 128 casos de reflexão comparados a referência independente e 640.000 passos de movimento dos chefes passaram. GDI: 100 arquivos conferidos byte a byte na sessão low e `1ST_READ.BIN` conferido na high.

Pacote: `build/chromium-bsu-gdi-hardware-perf-1.zip`. Contém GDI e três faixas. Mantém formato truncado das builds anteriores para ODE/emulador. Pacote anterior `chromium-bsu-gdi-boss-float.zip` preservado para comparação.

## Próximo teste

No mesmo hardware/configuração, aguardar estabilizar o menu e anotar FPS/resposta dos controles. Comparar gameplay na mesma fase e cena, incluindo disparos/explosões e chefes; conferir visual do reflexo do título e HUD. Enviar FPS do menu e gameplay e, se disponível, linhas `[timing]` e `[render-profile]` de uma janela estável. Os relatórios extensos continuam espaçados em 3.000 apresentações para limitar pausas de serial. A captura sozinha não permite separar custo CPU, submissão PVR e áudio.
