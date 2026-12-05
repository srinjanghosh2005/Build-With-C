CC := gcc
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

.PHONY: all clean

all: alloc

alloc: alloc.c alloc.h
	$(CC) $(CFLAGS) alloc.c -o alloc

clean:
	rm -f alloc alloc.exe alloc.o