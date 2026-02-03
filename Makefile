# @file: Makefile
# @author: Radim Kopunec, xkopunr00
# @brief: Makefile pro kompilaci proj2.c

CC = gcc
CFLAGS = -std=gnu99 -Wall -Wextra -Werror -pedantic -pthread

.PHONY: all clean zip

all: proj2

proj2: proj2.o
	$(CC) $(CFLAGS) -o $@ $^

proj2.o: proj2.c
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o proj2 proj2.out

zip: *.c Makefile
	zip proj2.zip $^
