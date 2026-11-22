CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -pedantic
SANFLAGS = -fsanitize=address,undefined -g

all: treestats test_bst

treestats: bst.c treestats.c bst.h
	$(CC) $(CFLAGS) bst.c treestats.c -o treestats

test_bst: bst.c tests/test_bst.c bst.h
	$(CC) $(CFLAGS) bst.c tests/test_bst.c -o test_bst

test: test_bst
	./test_bst

memcheck: bst.c tests/test_bst.c bst.h
	$(CC) $(CFLAGS) $(SANFLAGS) bst.c tests/test_bst.c -o test_bst_asan
	./test_bst_asan

bonus: bst.c tests/test_remove.c bst.h
	$(CC) $(CFLAGS) $(SANFLAGS) bst.c tests/test_remove.c -o test_remove_asan
	./test_remove_asan

clean:
	rm -f treestats test_bst test_bst_asan test_remove_asan *.o
