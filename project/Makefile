# Compiler, strict C11 warnings, debug symbols, and Address/UB sanitizers
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g -fsanitize=address,undefined
LDLIBS = -lm

# Main executable sources and object files
SRCS = main.c sensor.c fsm.c store.c aux.c report.c iom361_r4.c
OBJS = $(SRCS:.c=.o)
TARGET = logger

# Unit test binary sources
TEST_SRCS = tests/test_project.c fsm.c store.c aux.c report.c
TEST_BIN = tests/test_project

# Default target: build logger
all: $(TARGET)

# Link object files into final logger binary
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Compile each .c source into its .o object file
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Build unit test executable
$(TEST_BIN): $(TEST_SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

# Run unit tests, then diff scenarios 1-5 & 7 (trace) and scenario 6 (--report)
test: $(TARGET) $(TEST_BIN)
	./$(TEST_BIN)
	@for s in 1 2 3 4 5 7; do \
		./$(TARGET) scenarios/scenario$$s.txt | diff -u scenarios/scenario$$s.out - || exit 1; \
	done
	./$(TARGET) scenarios/scenario6.txt --report | diff -u scenarios/scenario6.out -
	@echo "ALL SCENARIO DIFF TESTS PASSED"

# Remove binaries and object files
clean:
	rm -f $(TARGET) $(TEST_BIN) *.o tests/*.o

.PHONY: all test clean