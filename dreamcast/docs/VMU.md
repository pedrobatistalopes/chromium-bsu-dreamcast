# VMU — imagem e pontuações, 17/11/2026

A build de desempenho anterior foi testada no Dreamcast físico: usuário reporta cerca de 40 FPS, sem melhora significativa. A investigação de desempenho permanece aberta. Esta rodada acrescenta VMU; não há novo resultado de FPS nem execução nossa no hardware/Flycast.

## Comportamento

- A imagem fornecida em `IMG/Chromium B.S.U. em Tela VMU Retro.png` foi convertida para o LCD monocromático de 48×32, centralizada mantendo proporção. Também fornece o ícone estático de 32×32 do save, visível no gerenciador do Dreamcast. Previews ampliadas: [LCD](vmu/lcd-preview.png) e [ícone](vmu/save-icon-preview.png). Texto pequeno da arte perde detalhe nessa resolução; a imagem original foi preservada.
- O LCD é enviado na conexão e em novas tentativas após falha; detecção limitada a uma vez por segundo. Não se redesenha o LCD nem se grava flash a cada quadro. Não ocupa blocos do cartão.
- Um único arquivo `CHROMIUM.SCO` guarda cinco posições para cada uma das nove dificuldades válidas, com pontuação e data, mais a pontuação/dificuldade da última partida. Nomes no console são `player` ou o marcador padrão `nobody`, codificados como bits para economizar espaço.
- Carrega automaticamente ao iniciar. Prioriza um save válido existente em A1/A2/B1/B2/C1/C2/D1/D2; sem save, seleciona o primeiro cartão vazio encontrado. A preferência mantém a mesma posição durante a sessão. Arquivos inválidos ou inesperados não são sobrescritos automaticamente.
- Salva uma vez após a animação de game over e antes de uma nova partida se necessário. A lógica original já impede pontuação adicional em `HeroDead`. O resultado não entra duas vezes no ranking ao reiniciar. Uma partida abaixo do ranking também é gravada como a última pontuação. Não é um save de progresso/continuação da fase.
- Sem VMU, com espaço insuficiente ou falha, pontuações continuam em RAM e o menu/game over informa a situação. Ao iniciar outra partida após game over, tenta salvar novamente sem inserir o placar duas vezes. Saves diferentes inseridos no mesmo slot requerem reiniciar para serem carregados, em vez de substituir seus dados silenciosamente.
- Após gravar, lê e confere o arquivo. Não formata cartões, não apaga outros arquivos e não acrescenta slots de backup. Como em saves normais de VMU, a gravação não é garantida contra remoção/perda de energia durante o acesso.

## Espaço exato

| Parte | Bytes |
| --- | ---: |
| Header VMS, descrições, CRC e paleta | 128 |
| Um ícone estático, 4 bits por pixel | 512 |
| Payload versionado | 384 |
| Total | **1.024 = 2 blocos** |

O payload contém 16 bytes de formato/flags, 45 registros com float IEEE754 + data uint32 (360 bytes), e oito bytes para a última partida/reservas. Não há eyecatch nem animação que acrescente blocos. Pontuações recebidas pelo núcleo já são float; a serialização não reduz sua precisão. Datas guardam segundos Unix uint32. Há CRC do pacote KOS, validação de tamanho/versão/valores/ordem do ranking e proteção contra sobrescrever um arquivo diferente do carregado.

## Implementação e reprodução

`platform/Vmu.cpp` usa as APIs nativas do KOS instalado (`vmufs`, `vmu_pkg` e LCD Maple). `ScoreCodec.cpp/.h` define um formato explícito little endian, sem dump de objetos C++. `HiScore` tem ramos Dreamcast para carregar/salvar. `Global::recordScoreOnce()` impede duplicação; `MainGL` salva ao acabar a animação de morte; `Input` cuida do LCD; o menu mostra status e última pontuação. As configurações continuam voláteis em `/ram`; só as pontuações vão ao VMU.

```sh
python3 dreamcast/tools/build_vmu_art.py
python3 dreamcast/tools/check_vmu.py
python3 dreamcast/tools/check_boss_motion.py
./dreamcast/build.sh -j2 elf disc
python3 dreamcast/tools/validate_gdi.py --gdi dreamcast/build/gdi/chromium-bsu.gdi --track low
python3 dreamcast/tools/validate_gdi.py --gdi dreamcast/build/gdi/chromium-bsu.gdi --track high --boot-only
```

Conversão da arte usa apenas Python stdlib e gera `VmuArt.h`; não há decodificação desse PNG grande durante o jogo. As previews representam os pixels preparados, não uma fotografia do LCD físico.

## Validação

Build/link SH-4 passaram. Testes host compilam o backend VMU, o codec e `HiScore.cpp` reais; extraem os corpos de CRC/empacotamento do KOS local e o método `Global::recordScoreOnce()` real. Maple e flash são simulados. AddressSanitizer e UBSan ativos; LeakSanitizer desligado por incompatibilidade com ptrace do ambiente. Casos: roundtrip, endian, truncamentos, campos inválidos, 10.000 mutações de payload, CRC, tamanho de dois blocos, inicialização sem escrita, última pontuação abaixo do ranking, reinicialização de HiScore, não duplicação, preservação de scores em RAM após falha, ausência/remoção/cartão cheio, overwrite em cartão cheio com os próprios dois blocos, corrupção, erros de leitura/escrita/verificação, troca por outro save, múltiplos cartões e envio do LCD só na conexão. Todos passaram; logs em `docs/vmu/`.

Os 640.000 passos de movimento dos chefes passaram novamente. Sessão low da GDI: 100 arquivos conferidos byte a byte; sessão high: `1ST_READ.BIN` conferido. ZIP conferido. Isso não valida gravação/ícone no VMU físico.

## Artefato e teste manual

Pacote: `build/chromiumV1.zip`, com `.gdi` e três faixas. Extrair tudo junto e usar o mesmo ODE/configuração das builds anteriores; mantém a GDI truncada existente.

1. Conectar um VMU com pelo menos dois blocos livres antes de iniciar. Conferir imagem no LCD e status no menu.
2. Terminar uma partida, aguardar a animação de game over e a indicação `scores saved (2 blocks)`. Mesmo pontuação pequena abaixo de 50.000 gera o save como última partida.
3. Reiniciar o console e conferir `scores loaded`, última pontuação no menu e o ranking, quando qualificado. No gerenciador, conferir nome/ícone e dois blocos.
4. Opcional: conferir que, sem VMU ou sem espaço, o aviso aparece e o jogo continua. Não remover durante gravação.

Ainda falta essa validação no VMU real e de posicionamento do novo texto na TV. Desempenho continua com o resultado anterior reportado de aproximadamente 40 FPS.
