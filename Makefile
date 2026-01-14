CC      := gcc
CFLAGS  := -Wall -Wextra -Wshadow -pedantic -std=gnu11 -g3 -O3 -march=native
TARGET  := noughts
SRC     := noughts.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)
