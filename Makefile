CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = bolusa
SRC = main.c bolusa.c
TEST_SRC = test_bolusa.c bolusa.c

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SRC) bolusa.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

test: $(TEST_SRC) bolusa.h greatest.h
	$(CC) $(CFLAGS) -o test_runner $(TEST_SRC)
	./test_runner

clean:
	rm -f $(TARGET) test_runner *.o .built .failed
