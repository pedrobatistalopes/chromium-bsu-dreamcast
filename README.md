# Chromium B.S.U. para Sega Dreamcast

Port de *Chromium B.S.U.* 0.9.16.1 para Sega Dreamcast. O repositório contém o código-fonte e os dados do jogo necessários para montar a imagem. A versão Dreamcast usa controles nativos, efeitos mixados no AICA e gravação de pontuações em dois blocos no VMU.

[Baixar a CDI compacta](https://github.com/pedrobatistalopes/chromium-bsu-dreamcast/releases/latest)

## Gerar a CDI

O build funciona em Linux ou Windows com WSL2. Instale Git, Python 3, CMake, Make e um SDK [KallistiOS](https://github.com/KallistiOS/KallistiOS) com o compilador SH-4. O ambiente de referência usa GCC SH-4 13.2 e KallistiOS no commit `74faced4`. Consulte o [guia do KallistiOS](https://github.com/KallistiOS/KallistiOS/tree/master/utils/dc-chain) para instalar o toolchain.

Compile também o [mkdcdisc](https://gitlab.com/simulant/mkdcdisc). O projeto foi testado com a versão 0.0.4. Em Ubuntu ou Debian, a compilação do mkdcdisc usa Meson, Ninja, pkg-config, libisofs e libpng.

```sh
git clone https://github.com/pedrobatistalopes/chromium-bsu-dreamcast.git
cd chromium-bsu-dreamcast

# Ajuste estes caminhos para o seu ambiente.
export DC_KOS_ENV=/opt/toolchains/dc/kos/environ.sh
export DC_MKDCDISC="$HOME/mkdcdisc/builddir/mkdcdisc"

python3 dreamcast/tools/fetch_dependencies.py
./dreamcast/build.sh dependencies
./dreamcast/build.sh -j2 cdi
```

A primeira etapa baixa as revisões de SDL2, GLdc, FreeType e LodePNG registradas no projeto. O build prepara as bibliotecas localmente em `dreamcast/`.

A imagem sai em `dreamcast/build/cdi/chromium-bsu-aica-menu-compact.cdi`, com cerca de **5,8 MiB**. Abra o arquivo no Flycast, copie-o para um ODE compatível com CDI ou grave-o como imagem em um CD-R para um Dreamcast com suporte a MIL-CD.

## Créditos e licença

O jogo original é de Mark B. Allan e demais colaboradores. Veja [AUTHORS](AUTHORS) e a [Clarified Artistic License](COPYING). Os avisos dos componentes de terceiros ficam em [dreamcast/assets/licenses](dreamcast/assets/licenses) e nos respectivos projetos. O histórico técnico do porte está em [dreamcast/docs/CONTINUIDADE.md](dreamcast/docs/CONTINUIDADE.md).
