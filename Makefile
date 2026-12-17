CC      ?= gcc
CFLAGS  ?= -Wall -Wextra -std=c99 -O2 -g
LDLIBS  += -lm

SRC      = src/bmp.c src/filters.c
TARGET   = imgtool
TEST_BIN = test_imgtool

all: $(TARGET)

$(TARGET): src/main.c $(SRC) src/bmp.h src/filters.h
	$(CC) $(CFLAGS) -o $@ src/main.c $(SRC) $(LDLIBS)

$(TEST_BIN): tests/test_imgtool.c $(SRC) src/bmp.h src/filters.h
	$(CC) $(CFLAGS) -o $@ tests/test_imgtool.c $(SRC) $(LDLIBS)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(TARGET) $(TEST_BIN) *.bmp
	rm -rf output

.PHONY: all test clean
