# Etapa 2.4 — diagnóstico de boot

Data: 2026-11-11. Chromium B.S.U. 0.9.16.1, branch `dreamcast-port`.

## Resultado

**A tela preta não é falha ao carregar o ELF nem ausência de entrada KOS.** Marcadores visuais instrumentados confirmam execução do construtor de aplicação, entrada no `main` nativo do KOS e chegada ao teste do primeiro recurso. O marcador magenta do ramo de erro confirma que `fopen("/cd/data/png/hero.png", "rb")` retorna nulo. O wrapper imprime o erro e retorna antes de chamar `chromiumOriginalMain`; logo SDL, GLdc, PNG no caminho de jogo, menu e gameplay ainda não são alcançados.

O arquivo está presente na ISO, e `validate_gdi.py` confere os bytes do arquivo empacotado contra o manifesto. O motivo interno da falha de `fopen` (mount ISO9660 indisponível, resolução Rock Ridge/nome/caminho ou erro de leitura no KOS/Flycast) permanece aberto: o console serial não forneceu `errno` nem mensagens do convidado. **Falha localizada ao acesso do recurso no startup, causa interna do acesso ainda não isolada.**

## ELF e memória

Inspecionado com `sh-elf-readelf`, `sh-elf-objdump`, `sh-elf-size` e `sh-elf-nm` da toolchain SH-4:

| Campo | Valor observado |
|---|---:|
| ELF de diagnóstico | `dreamcast/build/chromium-bsu.elf`, 11.172.776 bytes (inclui debug) |
| Tipo / máquina | ELF32 EXEC, little-endian, Renesas SuperH, flags `0xc / sh4a` |
| Entry point | `0x8c010000`, símbolo `_start` do startup KOS |
| LOAD RX | `0x8c010000`, `FileSiz=MemSiz=0x176c79`, alinhamento `0x80` |
| LOAD RW | `0x8c186cfc`, `FileSiz=0x27e30`, `MemSiz=0x36fb8`, alinhamento `0x80` |
| Fim dos segmentos mapeados | `0x8c1bdcb4` |
| BSS (`size`) | 61.812 bytes; o segmento RW reserva mais 20 bytes de preenchimento/alinhamento |
| `text + data + bss` (`size`) | 1.760.257 bytes |
| Bytes FileSiz dos PT_LOAD somados | 1.698.473 bytes |
| MemSiz dos PT_LOAD somados | 1.760.305 bytes |
| Símbolos indefinidos | nenhum em `nm -u` |

O ELF está linkado com `/home/pedro/Dreamcast/sdk/kos/utils/ldscripts/shlelf.xc`, `KOS_LDFLAGS`, `-m4-single -ml` e `-Wl,--gc-sections`; o log do link mostra esses argumentos. Os dois PT_LOAD ficam abaixo de 2 MiB de `0x8c000000`, dentro da janela de 16 MiB. O KOS mantém `_arch_stack_16m` no topo `0x8d000000` (fim da RAM de 16 MiB); o segmento estático termina em `0x8c1bdcb4`, sem sobreposição estática com esse topo. Isso não mede uso dinâmico do heap ou máximo de stack. As seções `.debug_*` ocupam a maior parte da diferença entre arquivo ELF e memória carregada; tamanho do arquivo não é RAM consumida.

## GDI, bootstrap e controle KOS

GDI de diagnóstico correspondente ao ELF atual: `dreamcast/build/boot-diagnostic/chromium-marker-final/chromium-bsu.gdi`.

```text
3
1 0 4 2352 track01.bin 0
2 600 0 2352 track02.raw 0
3 45000 4 2352 track03.bin 0
```

`track01.bin` contém IP.BIN e seu campo de boot filename é `1ST_READ.BIN`. mkdcdisc v0.0.4, com `-e <ELF>`, gerou o executável de boot e passou “Checking boot prerequisites”; não foi fornecido binário pre-scrambled. O high-density track usa ISO9660/Rock Ridge. O validador independente verificou **100 arquivos** byte a byte, incluindo `data/png/hero.png`, além da presença de `1ST_READ.BIN`: [log do validador](logs/gdi-validation-marker-fail.log). Essa verificação não substitui uma leitura pelo driver KOS.

A imagem é reduzida por `--gdi-truncate` e não é GD-ROM de tamanho padrão. Para isolar o pipeline, um ELF de controle do exemplo KOS instalado foi empacotado separadamente com a mesma versão/ferramenta, setores raw 2352 e truncamento. Ele exibiu a tela azul com retângulo branco no Flycast: [captura do controle KOS](kos-hello.png). A GDI Chromium em raw 2352 continuou preta antes dos marcadores; portanto a diferença anterior de setores 2048/2352 não explica o problema. Isso confirma que a ferramenta e o REIOS iniciam ao menos esse controle, mas não prova isoladamente a carga do Chromium.

## Sequência observada no Flycast

Os marcadores temporários estão em `platform/BootMarker.*`, chamados por pontos de `Startup.cpp`, `src/main.cpp`, `MainSDL.cpp` e `Video.cpp`. `CHROMIUM_BOOT_DIAGNOSTICS` controla a compilação; cada marcador pinta a tela por 1,2 s e emite `dbglog`. O ramo de falha do `fopen` mostra magenta (marco 14).

1. Flycast reconhece a GDI; o log do host registra ID `IND-600642` e `REIOS: Booting up`.
2. O construtor prioritário 101 mostra ciano: KOS passou pela inicialização até a chamada dos construtores da aplicação.
3. O `main` nativo do KOS mostra vermelho: entry point e startup chegaram ao wrapper da aplicação.
4. O wrapper define ambiente/diretório e mostra amarelo imediatamente antes do `fopen` do PNG obrigatório.
5. O ramo `if (!check)` mostra magenta; portanto o `fopen` retornou nulo e o wrapper retorna 1. Verde pós-abertura, chamada a `chromiumOriginalMain` e marcos de SDL/GLdc nunca aparecem.

Evidência visual sequencial: [marcador anterior ao `fopen`](fopen-failure-10.png) e [ramo de falha do `fopen`](fopen-failure-14.png). [Log da captura Flycast](logs/flycast-fopen-failure-test.log). A instância testada foi a cópia isolada em `dreamcast/build/flycast-sandbox`; stdout/stderr convidados ficaram vazios. O log do host só registra o REIOS, sem log do convidado. `dbglog` não foi observável pelo console serial nessa configuração.

## Bloqueio técnico e próximo passo

O último ponto confirmado é o **ramo de erro do `fopen` pré-jogo**, e não a inicialização gráfica. A imagem contém o caminho requerido, mas não há `errno`, saída serial útil, nem servidor SH-4 GDB ativo na cópia de Flycast disponível (conexão em 3263 recusada; não há `sh-elf-gdb`/`gdb-multiarch` instalado). O Flycast de controle KOS prova que o pipeline básico REIOS/mkdcdisc funciona, mas ainda não isola o caminho de sistema de arquivos desta imagem.

Próxima correção recomendada: instrumentar resultado de mount e errno no `Startup` usando saída visual/log serial confirmável, e testar leitura de `/cd` e do mesmo arquivo por nome 8.3/ISO básico e Rock Ridge; comparar a inicialização ISO9660 com o exemplo KOS. Depois ajustar apenas montagem/caminho/empacotamento conforme o erro real. Não avançar para SDL, GLdc, áudio, gameplay ou cadência até o marcador verde pós-abertura ser alcançado.

## Arquivos de evidência

- Build SH-4: [log](logs/build-marker-fopen-fail.log).
- GDI marcada: [log mkdcdisc](logs/mkdcdisc-marker-fail.log), [manifesto](../build/artifacts.json).
- Teste Chromium no Flycast: [log](logs/flycast-fopen-failure-test.log), quadros `fopen-failure-*.png`.
- Controle KOS separado: [captura](kos-hello.png).

Não foram alterados o SDK global, outros projetos, a lógica de 50 FPS ou a quarta fase. Nenhum ELF/tela é apresentado como jogo funcional; a inicialização original do Chromium ainda não foi alcançada.
