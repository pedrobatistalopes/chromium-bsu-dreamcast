# Chromium B.S.U. para Dreamcast

A edição atual usa mixagem dos efeitos no AICA, menu otimizado e save de pontuações de dois blocos no VMU. O pacote é um único arquivo CDI MIL-CD, com cerca de 5,8 MiB.

## Gerar a CDI

Com KallistiOS, o compilador SH-4, CMake, Python 3 e `mkdcdisc` disponíveis, execute na raiz do projeto:

```sh
./dreamcast/build.sh dependencies
./dreamcast/build.sh -j2 cdi
```

O arquivo fica em [build/cdi/chromium-bsu-aica-menu-compact.cdi](build/cdi/chromium-bsu-aica-menu-compact.cdi). O alvo `cdi` inclui o executável, os dados do jogo e a fonte licenciada. Os arquivos intermediários da imagem são descartados automaticamente.

Se o SDK ou o `mkdcdisc` estiverem em outros caminhos, use `DC_KOS_ENV` para indicar o `environ.sh` do KallistiOS e `DC_MKDCDISC` para indicar o executável do `mkdcdisc`.

Em um clone novo, execute `python3 dreamcast/tools/fetch_dependencies.py` antes de `dependencies`. O alvo compila o SDL2 local quando a biblioteca ainda não está em `dreamcast/prefix`.

O [histórico do porte](docs/CONTINUIDADE.md) registra os testes anteriores. As imagens de disco antigas mencionadas ali foram removidas da pasta de build.
