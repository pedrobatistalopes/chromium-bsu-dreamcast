# Áudio e visual — 16/11/2026

Referências recebidas: `IMG/MenuEsbranquiçado.png`, `IMG/ComoÉPara estar.png` e `IMG/comoEsta.png`. A comparação de gameplay inclui uma captura pausada; a sobreposição da pausa impede comparar diretamente brilho/cores com a referência em movimento.

## Alterações

O adaptador FreeType usava `glIsEnabled(GL_TEXTURE_2D)` para salvar o estado. No GLdc local, essa função não contempla esse enumerante e retorna falso; `glGetBooleanv` contempla. A restauração desligava texturas após cada texto. Agora a fonte preserva o estado verdadeiro, corrigindo uma causa concreta de polígonos sem textura no menu e HUD. A mesma consulta foi corrigida nos logs e no diagnóstico de prismas. Não há nova captura que confirme o resultado visual; a faixa branca e os prismas devem ser reavaliados com esta build.

O backend padrão agora usa AICA/KOS, sem OpenAL desktop. Carrega os nove WAVs originais por SDL_LoadWAV, converte PCM U8/S16 para mono S16 em RAM e mistura em estéreo. Preserva faixas completas, inclusive música e exploPop acima de 65534 amostras. Há 16 vozes de efeitos, posição horizontal estéreo, um pedido por tipo/quadro, atrasos em quadros, volumes independentes, música de menu/jogo em loop e pausa da música do jogo. A pausa mantém a posição da música. Trocar índice reinicia a faixa original do jogo; playlist externa/CDDA continuam pendentes.

O stream usa buffer de 8192 bytes por canal, thread com polling a cada 5 ms e mutex para proteger o mixer. O callback não aloca nem lê disco. No SDK instalado, `snd_stream.c` fornece/recebe **bytes**, apesar da documentação do typedef mencionar amostras; a conversão usa quatro bytes por frame estéreo S16. A saída é alinhada em 32 bytes. Falhas de inicialização são registradas como `[audio:error]` e desabilitam áudio sem impedir o jogo. Falhas de polling são registradas e encerram a thread.

## Verificação

- Compilação/link SH-4 do ELF e geração da GDI passaram.
- Teste CPU `checks/audio_mixer.cpp` passou com AddressSanitizer e UndefinedBehaviorSanitizer: estéreo, loops, cursor além de 65535 amostras, pausa, volumes, pan, 16 vozes e clipping. LeakSanitizer foi desabilitado porque não funciona sob o ptrace deste ambiente.
- As duas sessões da GDI foram validadas: 100 arquivos originais byte a byte na baixa densidade e `1ST_READ.BIN` na alta densidade.
- Não houve execução de Flycast, escuta do áudio ou medição de desempenho nesta atualização. Os testes CPU não validam transporte AICA, latência, ausência de estalos ou fidelidade visual.

Reproduzir o teste CPU na raiz:

```sh
g++ -std=c++11 -Wall -Wextra -fsanitize=address,undefined -g -Isrc -Idreamcast/platform dreamcast/checks/audio_mixer.cpp -o dreamcast/build/checks/audio_mixer
ASAN_OPTIONS=detect_leaks=0 ./dreamcast/build/checks/audio_mixer
```

## Teste manual

Extraia `build/chromium-bsu-gdi-audio-visual.zip` e abra o `.gdi`, mantendo as três faixas ao lado. Confira música no menu, faixa de seleção, título, início de partida, medidores laterais azul/vermelho, efeitos de explosão/power-up/perda de vida e os controles de volume. Pause e retome para verificar a música do jogo. Capture menu e gameplay **sem pausa**, e preserve o serial, sobretudo `[audio]`, `[audio:load]`, `[audio:error]` e `[render-state:*]`. Isso permitirá verificar o resultado e localizar qualquer artefato restante. A imagem é truncada para emulador/ODE, como as builds anteriores.
