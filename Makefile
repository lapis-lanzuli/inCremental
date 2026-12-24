CC = gcc
CFLAGS = -Wall -Wextra -Iinclude -D_POSIX_C_SOURCE=199309L
LDLIBS = -lm

SRC = src/main.c src/terminals.c
OUT = gmae

all:
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(LDLIBS)

clean:
	rm -f $(OUT)

