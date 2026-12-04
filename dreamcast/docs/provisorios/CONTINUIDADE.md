# Continuidade da sessão

Atualizado em 2026-11-11. **Parada na fase 1 parcial. Compilação SH-4 não autorizada.**

## O que foi feito

- Inspeção somente leitura do SDK KOS, toolchain e receitas kos-ports.
- Consulta da árvore oficial no SourceForge e referências auxiliares pela web.
- Escolha documental da tag 0.9.16.1; SHA não fixado.
- Criação dos cinco documentos em `/mnt/c/Users/Pedro/Dreamcast/projetos/chromium-bsu/dreamcast/docs`.
- Cálculos de exemplos e orçamento de memória, explicitamente separados de medições reais.

## Bloqueios exatos

1. `mkdir -p /home/pedro/Dreamcast/projetos/chromium-bsu` retornou `Read-only file system`. A sessão permite escrita somente em `/mnt/c/Users/Pedro` e `/tmp`; a política não oferece escalonamento de sandbox.
2. `git clone https://git.code.sf.net/p/chromium-bsu/code /mnt/c/Users/Pedro/Dreamcast/projetos/chromium-bsu` retornou `Could not resolve host: git.code.sf.net`. A falha ocorreu antes da criação de uma árvore Git utilizável.
3. A navegação web foi alternativa de leitura, não mecanismo de download do clone. Alguns arquivos retornaram cache miss. O fork web não foi verificado contra a release oficial.

Não houve pedido/rejeição de revisão automática de aprovação. Os bloqueios foram erro de filesystem e DNS; não confundir com reprovação da auditoria.

## O que NÃO foi feito

Clone, checkout/tag verificada, branch dreamcast-port, inventário dos assets, medição de RAM/VRAM do jogo, enumeração completa de chamadas GL, prova de compatibilidade GLdc, compilação, configuração de build, execução no Flycast, testes de gameplay ou alterações no SDK/outros projetos. Não há commits do port nem binários produzidos.

## Como retomar sem perder trabalho

Reabrir sessão com escrita em `/home/pedro/Dreamcast/projetos` e rede Git funcional, ou escolher explicitamente o destino alternativo. Verificar AGENTS.md nos ancestrais e a presença de qualquer trabalho novo antes de agir.

Em ambiente corrigido, clonar para um diretório novo e vazio, verificar `git remote -v` e a existência de `refs/tags/0.9.16.1`. Inspecionar o commit da tag e criar `dreamcast-port` a partir dela; registrar o SHA completo. Só então copiar estes documentos para dreamcast/docs do checkout, revisando eventuais arquivos já existentes. Não executar clone por cima desta pasta documental nem apagar seu conteúdo para torná-la vazia.

Reconfirmar KOS 2.2.3 via header e registrar `v2.2.2-92-g74faced4-dirty`; não descartar alterações prévias. A consulta GCC --version confirmou 13.2.0, sem gerar código. SDL2 está instalado no prefixo examinado; SDL 1.2 e GLdc ainda precisam ter a instalação confirmada.

Concluir todos os pendentes de AUDITORIA.md e MEMORIA.md e apresentar os resultados. **Parar novamente antes de compilar; exigir autorização explícita do usuário para essa próxima fase.** Não criar demo, stubs de gameplay ou reescrita em substituição ao original.

## Referências consultadas

- Upstream/tag/licenças: https://sourceforge.net/p/chromium-bsu/code/ci/master/tree/
- Releases: https://sourceforge.net/projects/chromium-bsu/files/
- Auxiliar, fork web (não upstream escolhido): https://github.com/midzer/chromium-bsu
- GLdc, referência histórica e aviso de migração: https://github.com/Kazade/GLdc
- Repositórios informados pelas receitas locais: https://gitlab.com/simulant/GLdc.git e https://gitlab.com/simulant/aldc.git

Os resultados negativos da pesquisa de port Dreamcast não provam inexistência. Os números de orçamento não são medições. A próxima sessão deve preservar essas distinções ao atualizar os documentos.
