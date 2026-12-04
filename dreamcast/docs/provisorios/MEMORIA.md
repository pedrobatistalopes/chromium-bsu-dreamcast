# Memória: limites, fórmulas e orçamento preliminar

Estado: **recursos originais não medidos**. Sem checkout não há contagem de PNG/WAV, dimensões, durações, total descompactado ou pico residente. Não converter tamanho de download em RAM/VRAM. Não há execução ou ELF do port.

## Limites do alvo

Dreamcast de varejo: 16 MiB de RAM principal, 8 MiB de VRAM, 2 MiB de RAM de áudio AICA. São domínios separados, não um heap combinado. O header local dc/pvr/pvr_regs.h confirma 8 MiB de PVR para Dreamcast (o ramo NAOMI é diferente). Reservas do sistema, driver, alinhamento e fragmentação reduzem a capacidade utilizável. Confirmar limites e reservas AICA no backend selecionado.

## Cálculos independentes dos recursos do jogo

- Textura W×H RGBA8888: W×H×4 bytes; 256×256 = 256 KiB.
- RGB565/ARGB1555/ARGB4444: W×H×2 bytes; 256×256 = 128 KiB. Alpha binário 1555 não substitui alpha suave sem alterar efeitos; avaliar 4444 com comparação visual.
- Dimensões que exigem padding: usar pot(W)×pot(H). Cadeia mip completa em textura quadrada grande aproxima 4/3 do nível base; calcular níveis exatos.
- Dois framebuffers 640×480 RGB565: 640×480×2×2 = 1.228.800 bytes = 1,172 MiB. Exemplo de configuração, não medição do GLdc. Z/TA/OPB/listas e alinhamentos exigem reservas adicionais segundo o driver.
- PCM: duração×frequência×canais×bytes por amostra. Um minuto 44,1 kHz estéreo 16 bits = 10.584.000 bytes = 10,094 MiB. Não carregar uma faixa inteira dessa forma.
- Streaming com dois blocos de 4096 frames estéreo 16 bits = 32 KiB de dados por lado que mantiver uma cópia; contar buffers SH-4 e AICA separadamente.

## Orçamento de projeto, não estimativa medida do jogo

Distribuição inicial para orientar implementação, ajustável após inventário. Nenhuma linha significa que o upstream já cabe nela.

| RAM principal | Reserva-alvo MiB |
| --- | ---: |
| KOS, código/dados linkados e bibliotecas | 3,0 |
| Estado do jogo, inimigos, tiros e efeitos | 2,0 |
| Buffers de vértices/comandos do renderizador | 2,0 |
| Imagens temporárias e conversão | 2,0 |
| Decodificação e streaming de áudio | 0,5 |
| Pilhas, I/O, configuração e texto | 1,0 |
| Margem para picos, fragmentação e revisão | 5,5 |
| Total | 16,0 |

| VRAM | Reserva-alvo MiB |
| --- | ---: |
| Dois framebuffers RGB565 640×480 | 1,172 |
| Estruturas PVR e alinhamento, provisório | 1,828 |
| Texturas residentes e atlas de fonte | 4,0 |
| Margem | 1,0 |
| Total | 8,0 |

Para AICA, planejar no máximo 1,5 MiB de efeitos e streaming inicialmente e reservar 0,5 MiB para driver, buffers e margem. Confirmar mapa real antes de qualquer alocação. Estes tetos são metas propostas, não previsão confiável de consumo final.

## Medições pendentes

1. Inventariar todos os arquivos da tag com tamanho e SHA-256, sem alterar originais; classificar conteúdo usado e documentação.
2. Ler cabeçalhos PNG/JPEG e calcular RGBA decodificado, formato PVR proposto, padding e mipmaps. Incluir texturas geradas em runtime e fonte.
3. Ler WAV/OGG: canais, bits, sample rate, duração e PCM expandido; conferir carregamento simultâneo e cópias por backend.
4. Seguir o loader para distinguir recursos residentes, carregados por fase e descarregados. Somar apenas conjuntos simultâneos; incluir pico de transição com conjunto antigo e novo.
5. Auditar limites e sizeof de entidades e partículas no ABI SH-4. Não substituir tamanhos por sizeof do host de 64 bits.
6. Após autorização para compilar: mapa do linker e seções ELF. Mais tarde: mínimo de heap livre, maior bloco livre, VRAM livre e RAM AICA, no menu, carga, bosses e fim de fase.

Priorizar liberar cópias temporárias depois do upload e manter dados grandes no disco. ROM disk embutido ocupa RAM junto com o executável e pode duplicar dados decodificados; comparar `/cd`/streaming antes de adotá-lo. VQ e redução de precisão são possibilidades posteriores, não premissas para afirmar viabilidade.
