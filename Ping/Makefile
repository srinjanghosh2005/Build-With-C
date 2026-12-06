flags=-O2 -Wall -Wextra -Wpedantic -std=c23
ldflags=-lws2_32

.PHONY: all clean

all: clean ping

ping: ping.o
	cc $(flags) $^ -o $@ $(ldflags)

ping.o: ping.c ping.h
	cc $(flags) -c $<

clean:
	rm -f *.o ping ping.exe