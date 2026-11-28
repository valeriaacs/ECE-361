CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -g
SANFLAGS = -fsanitize=address,undefined

TARGET = test_ht
SRCS = ht.c tests/test_ht.c
HDRS = ht.h

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SANFLAGS) $(SRCS) -o $(TARGET)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
