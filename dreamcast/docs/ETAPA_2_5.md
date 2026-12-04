# Etapa 2.5 — diagnóstico e correção do acesso ao CD-ROM

Data: 2026-11-11. Chromium B.S.U. 0.9.16.1, branch `dreamcast-port`.

## Causa comprovada

O erro não era falha de montagem nem leitura física do CD-ROM. `INIT_DEFAULT` contém `INIT_CDROM`; `fs_iso9660_init` está ligado e o log convidado registra `fs_iso9660: disc change detected`. `stat("/cd")` e `opendir("/cd")` têm sucesso.

A GDI original colocava a árvore de recursos apenas na ISO9660 da faixa de alta densidade. A montagem KOS observada em runtime expunha a ISO da faixa de baixa densidade: sua raiz continha apenas `ABSTRACT.TXT`, `BIBLIOGR.TXT` e `COPYRIGH.TXT`; não havia `data/`. Assim, `stat("/cd/data")` e `fopen("/cd/data/png/hero.png", "rb")` retornavam `ENOENT` (2). O verificador anterior lia a ISO de alta densidade e não detectava essa diferença entre as duas sessões.

Leitura estática das faixas confirma as duas raízes independentes:

- Baixa densidade original: PVD no LBA 16, raiz no LBA 18, 2048 bytes; apenas os três arquivos de metadados.
- Alta densidade original: PVD no LBA 45016, raiz no LBA 45018, 2048 bytes; inclui `1ST_READ.BIN`, `data/`, `fonts/` e `licenses/`.
- A leitura de `/cd` pelo KOS correspondeu à raiz de baixa densidade. O `readdir` convidado não listou `data/`, confirmando a sessão realmente montada.

## Correção

`dreamcast/tools/build_disc.py` agora passa a árvore `disc-root` a `--gdi-lda-directory-contents`, para incluir os recursos na sessão que KOS monta em `/cd`. O executável `1ST_READ.BIN` continua na faixa de alta densidade e não foi duplicado. A faixa de dados usa setores raw de 2352 bytes, iguais ao probe de CD-ROM que comprovou a leitura.

O conteúdo original foi mantido: os **100 arquivos empacotados**, incluindo os 65 PNG, foram validados byte a byte pelo manifesto na ISO de baixa densidade. Não houve renomeação/conversão de assets nem alteração do KallistiOS global. A GDI segue truncada para Flycast/ODE, não sendo imagem GD-ROM padrão.

## Teste isolado KOS

Criado `dreamcast/diagnostics/cdrom_probe.cpp`, um probe separado do jogo, construído para SH-4 e empacotado com o mesmo mkdcdisc v0.0.4 e a mesma árvore de recursos. O primeiro teste reproduziu o erro na ISO alta: `/cd` montava, mas listava só metadados; `/cd/data` falhava com `ENOENT`. Após mover a árvore para baixa densidade, o probe registrou:

- `stat` e `opendir` com sucesso em `/cd`, `/cd/data` e `/cd/data/png`.
- `readdir` retornou `data`, `png` e `hero.png` com os nomes Rock Ridge esperados.
- `fopen` de `/cd/data/png/hero.png`, leitura de 32 bytes e assinatura PNG correta.
- `fopen` e leitura de 32 bytes de `/cd/data/doc/info.html`, em outro diretório.
- Status final do probe igual a sucesso (1).

A comparação do alias `/cd/data/png/HERO.PNG` também abriu e leu a assinatura: a busca KOS é insensível a maiúsculas/minúsculas. `/cd/data/png/HERO.PNG;1` retornou `ENOENT`; essa forma não é usada pelo jogo e o `readdir` Rock Ridge retorna `hero.png` sem versão ISO, portanto não é requisito.

No probe com a disposição antiga, o errno foi capturado imediatamente após `fopen`: resultado `-2`, isto é `ENOENT`, tanto para `/cd/data/png/hero.png` como para o arquivo de controle. O registro do probe também mostra mount e leitura do diretório raiz bem-sucedidos, isolando a falha à ausência do caminho nessa sessão: [log do caso anterior](etapa-2.5/logs/flycast-probe-high-density-failure.log).

Evidência visual do probe corrigido: [status final positivo](etapa-2.5/probe-lda-31.png). A saída serial detalhada do probe foi compartilhada na conversa pelo usuário. O programa de comparação continua separado em `dreamcast/build/diagnostics/cdrom-probe.elf` e `dreamcast/build/cdrom-probe-gdi/`.

## Validação do Chromium

ELF reconstruído: `dreamcast/build/chromium-bsu.elf`. GDI: `dreamcast/build/gdi/chromium-bsu.gdi`.

```text
3
1 0 4 2352 track01.bin 0
2 1456 0 2352 track02.raw 0
3 45000 4 2352 track03.bin 0
```

`track01.bin` contém a ISO de baixa densidade e a árvore de recursos; `track03.bin` mantém o executável de boot e sua ISO. A faixa baixa mede cerca de 3,0 MiB, a alta 2,3 MiB. Os validadores registram todos os 100 recursos byte a byte na ISO baixa e `1ST_READ.BIN` presente na alta: [baixa densidade](etapa-2.5/logs/validate-game-low.log), [alta densidade](etapa-2.5/logs/validate-game-high.log).

No Flycast, os marcadores numéricos da auditoria mostraram sucesso para os três diretórios, o caminho exato do PNG, o caminho construído com os nomes retornados por `readdir`, a variante de maiúsculas, a leitura do segundo arquivo e a assinatura PNG. A captura do jogo mostra o marco verde pós-leitura: [recursos obrigatórios lidos](etapa-2.5/game-45.png).

O log serial convidado fornecido no teste do Chromium confirma a sequência completa:

```text
[cd-audit:20..28] stat/opendir/readdir de /cd, /cd/data e /cd/data/png: sucesso
[cd-audit:29] result=0 /cd/data/png/hero.png
[cd-audit:30] result=32 bytes read; PNG signature checked
[cd-audit:31] result=0 caminho montado com nomes retornados por readdir
[cd-audit:32] result=32 bytes read; PNG signature checked
[cd-audit:33] result=0 /cd/data/png/HERO.PNG
[cd-audit:34] result=32 bytes read; PNG signature checked
[cd-audit:35] result=-2 /cd/data/png/HERO.PNG;1 (alias opcional, não usado pelo jogo)
[cd-audit:37] result=0 /cd/data/doc/info.html
[cd-audit:38] result=32 bytes read
[boot-marker:13] required resources read from ISO9660
[boot-marker:3] original Chromium main entered
[boot-marker:4] original core systems initialized; before MainSDL/GLdc
[boot-marker:5] SDL timer and events initialized
[boot-marker:6] KOS video mode selected; entering GLdc initialization
[boot-marker:7] GLdc initialized
[boot-marker:8] MainGL GL initialization completed
[boot-marker:9] original game entities and resources constructed
[boot-marker:10] native main loop entered
```

O excerto serial recebido do Flycast está preservado em [flycast-chromium-serial-excerpt.log](etapa-2.5/logs/flycast-chromium-serial-excerpt.log); [as capturas locais da sequência](etapa-2.5/game-45.png) chegam ao marco 13 (recursos lidos). O serial é evidência mais recente e confirma que a execução prosseguiu pelos marcos 9 e 10. Isso comprova entrada no `chromiumOriginalMain`, construção das entidades/recursos originais e chegada ao loop nativo.

A imagem de tela compartilhada pelo usuário em [`IMG/jogo.png`](../IMG/jogo.png) mostra o campo do jogo, HUD e entidades durante a execução. Há formas/cores visivelmente distorcidas, então isso confirma uma cena ativa do Chromium, mas não valida a aparência correta das texturas, transparência ou menu.

Depois da carga, a telemetria serial informou `allocated=1059184`, `free_in_arena=16088` e `vram_available=65480` bytes; esses valores são a leitura de `mallinfo`/GLdc naquele marco, não uma medição de memória total. O log também registra backlog de simulação de 3.304.581 µs e mensagens de texto fino. **Eles são observações posteriores, não foram corrigidos nesta etapa.** A advertência de score em `/ram` e o backend silencioso de áudio já eram comportamentos provisórios documentados.

## Estado final e próximo bloqueio

O último marco confirmado pelo serial é `boot-marker:10`, entrada no loop nativo. Nenhum erro de arquivo ficou no caminho crítico após a correção. O próximo trabalho, com autorização própria, é verificar a apresentação visual do menu e investigar o backlog de simulação/renderização; esta etapa não modifica SDL, GLdc, gameplay ou a lógica de 50 FPS. A quarta fase, os 65 PNG e os demais recursos originais permaneceram intactos.

## Reprodução e logs

```sh
./dreamcast/build.sh elf
python3 dreamcast/tools/build_disc.py
python3 dreamcast/tools/validate_gdi.py --gdi dreamcast/build/gdi/chromium-bsu.gdi --track low
python3 dreamcast/tools/validate_gdi.py --gdi dreamcast/build/gdi/chromium-bsu.gdi --track high --boot-only
./dreamcast/build.sh cdrom-probe
python3 dreamcast/tools/build_probe_disc.py
```

Logs da Etapa 2.5 em `dreamcast/docs/etapa-2.5/` e `dreamcast/docs/etapa-2.5-*.log`: build SH-4, empacotamento, validação de ambas as sessões e capturas do Flycast. A imagem probe demonstra o erro original e a correção sem substituir o Chromium.
