flags	:=	-Wall -std=c23 -O0 -I./include
ldflags	:=
CC = gcc

.PHONY: clean

all: jonascoin.exe

jonascoin.exe: jonascoin.o network.o crypto.o
	$(CC) $(flags) $^ -o $@ $(ldflags)

jonascoin.o: jonascoin.c include/jonascoin.h include/project.h
	$(CC) $(flags) -c $<

network.o: network.c include/network.h include/project.h
	$(CC) $(flags) -c $<

crypto.o: crypto.c include/crypto.h include/project.h
	$(CC) $(flags) -c $<

clean:
	rm -f *.o jonascoin.exe