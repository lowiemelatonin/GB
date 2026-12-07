CC = cc

SRC = $(wildcard src/*.c)
TARGET = main

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@

clean:
	rm -f $(TARGET)

.PHONY: all clean
