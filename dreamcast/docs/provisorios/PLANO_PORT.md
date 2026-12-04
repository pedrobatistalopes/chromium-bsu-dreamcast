# Plano para o port completo

Documento de planejamento; nenhuma etapa de compilação ou implementação foi iniciada. Mudanças futuras devem continuar dependentes da autorização solicitada pelo usuário.

## Antes da primeira compilação

1. Disponibilizar escrita no destino original e acesso Git ao upstream; preservar a documentação provisória.
2. Clonar o upstream fora da pasta documental ocupada, verificar tag 0.9.16.1, registrar SHA e criar dreamcast-port a partir dela. Não usar master implicitamente.
3. Concluir auditoria dos corpos de funções e dependências: mapa de chamadas OpenGL/GLU, áudio, tempo, input e loaders; registrar arquivo:linha e implementação GLdc correspondente. Investigar ports prévios com fontes primárias.
4. Produzir inventário real de assets e conjuntos residentes; revisar MEMORIA.md com totais medidos e manter separados os valores calculados e os medidos.
5. Definir combinação mínima de bibliotecas, confirmar arquivos instalados e ABI, sem alterar outros projetos. Capturar versão/commit do SDK modificado sem limpar suas alterações.
6. Apresentar a auditoria completa e parar. A autorização para compilar ainda não foi dada.

## Arquitetura proposta para a fase posterior

Preservar o núcleo C++ e os dados originais. Adicionar um backend Dreamcast em dreamcast/, com mudanças pequenas e condicionais nos pontos de seleção existentes. Não redesenhar regras, remover fases ou substituir inimigos para fazer o build passar.

- Vídeo: GLdc sobre KOS/PVR, apresentação inicial 640×480 se compatível com a projeção original. Validar proporção e coordenadas. SDL 1.2 pode reduzir o trabalho de plataforma, mas a decisão depende da implementação Dreamcast e do contexto GL.
- Controles: Maple para analógico, direcional e botões. Aplicar deadzone e escala à ação original, não diretamente à física sem examinar o jogo. Mapear pausa, navegação, confirmação, cancelamento e todas as ações de combate existentes, inclusive ações especiais. Preservar teclado/mouse se forem suportados pelo backend.
- Tempo: usar timer_us_gettime64/relógio monotônico KOS atrás da interface original. Entender a integração atual antes de introduzir timestep. Evitar velocidade vinculada à taxa de renderização e revisar pausa/retomada e atraso de I/O.
- Áudio: priorizar adaptação mínima OpenAL via ALdc se a cobertura for suficiente; caso contrário, backend AICA com efeitos e música completos. Streaming e política explícita de canais, sem descarte silencioso de categorias.
- Imagens: carregar originais com decoder disponível, preservar alpha, liberar temporários após upload. Conversões offline, se necessárias, devem ser derivadas reproduzíveis, sem sobrescrever originais.
- Texto: avaliar FTGL/GLC; se inviáveis, adicionar backend de atlas na interface Text, preservando menus, HUD e caracteres das traduções escolhidas para distribuição.
- Arquivos e scores: recursos via filesystem do disco e persistência VMU; tratar ausência de VMU e erros de gravação sem travar o jogo. Não usar diretório HOME do desktop.
- Build: Makefile próprio baseado em KOS, fontes originais explicitamente relacionadas e artefatos isolados em dreamcast/build. Não executar configure do host e aproveitar resultados acidentalmente para SH-4.

## Ordem futura, depois da autorização

Preparar configuração cruzada e dependências fixadas; compilar o núcleo completo com os backends de plataforma; corrigir problemas de compilação e link sem introduzir stubs de gameplay. Primeiro boot deve integrar o jogo original, mesmo que ainda tenha bugs, sem criar demonstração substituta. Depois corrigir renderização, controles, texto, áudio e armazenamento, mantendo escopo completo.

## Validação futura de aceitação

Não executada. Comparar com o original na mesma release e registrar evidências de todas as fases, padrões de inimigos e bosses, pontuação, vidas, armas, power-ups, menus, pausa, transições, game over, recordes, música e efeitos. Medir cenas carregadas e transições, inclusive vazamentos após repetição. Conferir transparências e fidelidade de áudio, não apenas ausência de crash.

Flycast será a primeira plataforma de execução; Dreamcast real será necessário para validar desempenho, I/O e comportamento de hardware. Não prometer 60 FPS antes de medir. Aprovação da compilação não equivale a aprovação de distribuição ou conclusão do port.

## Riscos prioritários

| Risco | Adaptação mínima proposta |
| --- | --- |
| GLdc parcial e diferenças de transparência | Ajustes de estados/ordem e substituição apenas das funções comprovadamente ausentes |
| Texto depende de APIs indisponíveis | Backend de texto na abstração existente |
| Recursos ultrapassam orçamento | Medição de residência, liberar temporários, streaming e formatos PVR apropriados |
| OpenAL/ALUT incompatível | Comparar ALdc antes de backend AICA próprio |
| Desempenho SH-4 e excesso de partículas | Perfil antes de otimizar; preservar efeitos e regras, reduzir overhead de submissão |
| Semântica de tempo e input diferente | Adaptar interfaces e validar sensação/velocidade com o original |
| Ambiente diferente do informado | Resolver bibliotecas ausentes e registrar snapshots antes do build |

Viabilidade: plausível sob essas condições, não validada. O próximo passo imediato é concluir a fase 1; compilar antes disso não resolve a falta de inventário e de cobertura de APIs.
