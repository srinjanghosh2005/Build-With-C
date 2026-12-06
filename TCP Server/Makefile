flags := -O2 -Wall -I. -Wno-attributes
libs := $(if $(filter Windows_NT,$(OS)), -lws2_32,)

all: tcpserver

tcpserver: tcpserver.o
	gcc $(flags) tcpserver.o -o tcpserver $(libs)

tcpserver.o: tcpserver.c
	gcc $(flags) -c tcpserver.c

clean:
	rm -f *.o tcpserver