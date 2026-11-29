CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g -fsanitize=address,undefined
LDLIBS = -lm

SRCS = main.c sensor.c fsm.c store.c aux.c report.c iom361_r4.c
OBJS = $(SRCS:.c=.o)
TARGET = logger

TEST_SRCS = tests/test_project.c fsm.c store.c aux.c report.c
TEST_BIN = tests/test_project

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN): $(TEST_SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

test: $(TARGET) $(TEST_BIN)
	./$(TEST_BIN)
	@for s in 1 2 3 4 5 7; do \
		./$(TARGET) scenarios/scenario$$s.txt | diff -u scenarios/scenario$$s.out - || exit 1; \
	done
	./$(TARGET) scenarios/scenario6.txt --report | diff -u scenarios/scenario6.out -
	@echo "ALL SCENARIO DIFF TESTS PASSED"

clean:
	rm -f $(TARGET) $(TEST_BIN) *.o tests/*.o

.PHONY: all test clean