CC      := gcc
CFLAGS  := -Wall -Wextra -std=c11 -Iinclude
TARGET  := SmartBasket

SRCS      := $(wildcard src/*.c)
HDRS      := $(wildcard include/*.h)
TESTS     := $(wildcard tests/test_*.c)
TEST_BINS := $(TESTS:.c=)

.PHONY: all run stubs test clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

stubs:
	$(CC) $(CFLAGS) src/main.c src/product.c src/benchmark.c stubs/stubs.c -o $(TARGET)_stubs

tests/test_%: tests/test_%.c src/%.c src/product.c $(HDRS)
	$(CC) $(CFLAGS) $< $(sort src/$*.c src/product.c) -o $@

test: $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "== $$t"; ./$$t || exit 1; done

clean:
	rm -f $(TARGET) $(TARGET)_stubs $(TARGET).exe $(TARGET)_stubs.exe $(TEST_BINS) tests/*.exe