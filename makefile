CC = gcc
CFLAGS = -Wall

all: main

main:
	$(CC) $(CFLAGS) main.c -o main

.PHONY: clean

clean:
	rm -f main
