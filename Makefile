CC = cc
LDLIBS = -lSDL2

SRC = $(wildcard src/*.c)
TARGET = main

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDLIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
