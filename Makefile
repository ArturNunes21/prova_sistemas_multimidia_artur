CFLAGS = $(shell pkg-config --cflags gstreamer-1.0)
LIBS = $(shell pkg-config --libs gstreamer-1.0)

all: transmissor receptor

transmissor: transmissor.c
	gcc transmissor.c -o transmissor $(CFLAGS) $(LIBS)

receptor: receptor.c
	gcc receptor.c -o receptor $(CFLAGS) $(LIBS)

clean:
	rm -f transmissor receptor
