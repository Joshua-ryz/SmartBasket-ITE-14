# SmartBasket Makefile
#   make          build ./SmartBasket from every file in src/
#   make run      build, then start the program
#   make stubs    build using stubs/stubs.c (only while modules are missing)
#   make test     build and run every tests/test_*.c
#   make clean    delete built files
#
# NOTE: the compile commands work everywhere. "run", "test" and "clean" use
# Unix-style commands, so on Windows use Git Bash or WSL for those three
# (or use the gcc commands in README.md).

CC      := gcc
CFLAGS  := -Wall -Wextra -std=c11 -Iinclude
TARGET  := SmartBasket

SRCS      := $(wildcard src/*.c)
HDRS      := $(wildcard include/*.h)
TESTS     := $(wildcard tests/test_*.c)
TEST_BINS := $(TESTS:.c=)

.PHONY: all run stubs test clean

all: $(TARGET)

# Rebuilds whenever any .c or .h file changes.
$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

# Placeholders for modules your groupmates have not pushed yet.
stubs:
	$(CC) $(CFLAGS) src/main.c src/product.c src/benchmark.c stubs/stubs.c -o $(TARGET)_stubs

# tests/test_NAME.c has its own main(). It is linked with src/NAME.c and src/product.c only,
# so a test never depends on the other members' unfinished modules.
tests/test_%: tests/test_%.c src/%.c src/product.c $(HDRS)
	$(CC) $(CFLAGS) $< $(sort src/$*.c src/product.c) -o $@

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "== $$t"; ./$$t || exit 1; done

clean:
	rm -f $(TARGET) $(TARGET)_stubs $(TARGET).exe $(TARGET)_stubs.exe $(TEST_BINS) tests/*.exe