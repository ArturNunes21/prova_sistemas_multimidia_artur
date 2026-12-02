# Prova de Sistemas Multimidia

Transmissao e recepcao de video com GStreamer.

- `transmissor.c`: gera video de teste, envia por UDP (MPEG-TS/H.264) e grava uma copia em arquivo MKV.
- `receptor.c`: recebe o fluxo, exibe o video e imprime a taxa de quadros a cada segundo.
- `pipelines.png`: diagrama das pipelines.

## Compilar

    sudo apt install libgstreamer1.0-dev gstreamer1.0-plugins-base gstreamer1.0-plugins-good gstreamer1.0-plugins-bad gstreamer1.0-plugins-ugly gstreamer1.0-libav
    make

## Executar

Em um terminal:

    ./receptor 5000

Em outro:

    ./transmissor 127.0.0.1 5000 gravacao.mkv

Para encerrar, Ctrl+C em cada programa. O transmissor envia EOS antes de fechar, assim o arquivo
fica completo e pode ser aberto depois:

    gst-play-1.0 gravacao.mkv
