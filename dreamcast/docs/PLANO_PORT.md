# Plano para iniciar a FASE 2

## Escopo vigente após autorização — Etapa 2.1

Usuário autorizou preparação e compilação, limitadas à Etapa 2.1 e adaptações mínimas. Etapa executada: build isolado criado, GLdc/GLU construídos e 32/40 módulos originais compilados. Oito módulos ainda falham; nenhum ELF de jogo, link ou execução. Relatório em [ETAPA_2_1.md](ETAPA_2_1.md). Parada antes de iniciar a Etapa 2.2 completa. Não repetir pedido de autorização de compilação da Etapa 2.1: ele foi atendido; aguardar instrução para avançar o escopo.

**A instrução atual proíbe modificar a quarta fase nesta etapa.** A proposta histórica de corrigir `%3` para `%4` abaixo permanece apenas registrada para discussão futura; não foi aplicada. Temporização e gameplay também não foram alterados. Próximos gates: SDL2/GL ou KOS direto isolado, funções gráficas ausentes, PNG/texto/áudio reais, entrada KOS/Maple, link completo e só então Flycast.

2026-11-11. A base está fixada em 0.9.16.1, eb0469117ac4d1a4e0d58c6a06118924f69bc7e0, branch dreamcast-port. Auditoria estática e inventários disponíveis. Não há implementação Dreamcast, Makefile cruzado, ELF ou execução.

## Entrada da fase

Apresentar os resultados ao usuário e aguardar autorização explícita antes de qualquer compilação. Não alterar KallistiOS, SDL2-Dreamcast, kos-ports ou outros projetos. Preparações que precisarem de dependências devem usar prefixo/build isolado no repositório, sem instalar sobre o SDK. Não considerar autorização de compilação como autorização de distribuição.

1. Fixar commit de GLdc/GLU e, se escolhido, ALdc; obter fontes em área isolada. Confrontar CHAMADAS.csv com headers, implementação e stubs, incluindo parâmetros. Resolver display lists, sphere map, mipmaps e alpha/depth antes de afirmar paridade. Registrar versões, licenças e opções. Confirmar ABI/proveniência da SDL2.a existente e se contém o backend GLdc observado nos fontes.
2. Escolher SDL2 + GLdc como primeiro candidato de plataforma, pois há integração local glKosInit/glKosSwapBuffers. SDL1 fica alternativa se surgir incompatibilidade comprovada. Um único proprietário inicializa vídeo/PVR; proibir dupla inicialização no novo backend.
3. Implementar Image::load preservando canais, alpha derivado, pitch, NPOT e filtros; usar decoder disponível isoladamente. Adicionar backend Text com métricas/atlas e fonte explícita licenciada caso FTGL/GLC exijam APIs indisponíveis. Preservar traduções e geometria do título.
4. Selecionar áudio após matriz AL/ALC/ALUT. Os loops originais cabem em amostras pequenas; não adicionar streaming obrigatório sem necessidade. Preservar atraso, pan, volumes, pausa, loops e concorrência; corrigir o problema Mix_PauseMusic versus canal se esse backend for escolhido. Definir equivalência para playlist externa/CD sem remover opções silenciosamente.
5. Adaptar input por ações completas de MainToolkit/HeroAircraft/MenuGL: movimento analógico/direcional, tiro contínuo, próximo/usar item, confirmar/voltar, pausa e próxima música. Configuração/recordes via VMU; recursos via /cd. Tratar VMU/controle ausentes e erros de gravação.
6. Preservar referência temporal de 50 updates/s. Separar atualização e desenho com cuidado: gameFrame, schedules, sons atrasados, pause e speedAdj dependem da cadência. Não converter automaticamente para 60 updates/s por causa do vídeo. Capturar referência desktop antes de mudar a lógica.
7. Tratar a quarta fase como decisão explícita: código existe, `%3` a impede no seletor normal. Proposta para o objetivo de jogo completo: habilitar ciclo de quatro fases em mudança separada e documentada, validando dificuldade, cenário e chefe. Preservar referência da tag antes da correção; não apresentar correção como paridade estrita com comportamento upstream.
8. Criar Makefile KOS separado com lista explícita das fontes do núcleo completo, configuração alvo isolada, artefatos em dreamcast/build e dependências em prefixo próprio. Incluir todos os comportamentos EnemyAircraft e ambos os chefes; não substituir por demo ou stubs. A primeira compilação só ocorre após a autorização solicitada.

## Sequência de validação após autorização

Primeiro compilar/linkar núcleo completo e interfaces adaptadas; revisar mapa/ELF e erros. Depois primeiro boot no Flycast, corrigir fidelidade gráfica/controles/texto/áudio, e então medir desempenho no hardware real. Não prometer 60 FPS. Repetir testes quando alterações/falhas justificarem.

Critérios de aceitação: menu/HUD/recordes legíveis, título e transparências preservados; todas as fases e bosses, ondas, armas, itens, colisões, pontuação, vidas e dificuldade; música e efeitos com pausa e volumes; transições/game over; persistência com e sem VMU; temporização equivalente; memória dentro dos três domínios com margem e sem crescimento após partidas repetidas. Comparar capturas e cadência com desktop da mesma tag, identificando a alteração da quarta fase.

## Prioridades de risco

| Prioridade | Risco / critério de desbloqueio |
| --- | --- |
| P0 | GLdc sem fonte/snapshot: matriz com implementação e semântica verificada; texto/título com alternativa fiel. |
| P0 | SDL2 archive e contexto: comprovar configuração e um único ciclo de inicialização/apresentação. |
| P1 | Simulação acoplada ao desenho: comparação de gameFrame/ondas/pausa na cadência de 50 Hz. |
| P1 | ALdc/ALUT e controles: validar contrato completo, não apenas link/tiro. |
| P1 | Quarta fase inacessível: registrar decisão e teste da alteração. |
| P2 | Memória dinâmica, NPOT e transições: instrumentação e picos reais; totais de assets não bastam. |

A auditoria não certifica suporte GLdc ou execução do port. As lacunas estão explícitas e passam a gates da implementação; nenhum bloqueio antigo de clone/escrita permanece.
