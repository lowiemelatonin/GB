CC = cc
LDLIBS = -lSDL2

SRC = $(wildcard src/*.c)
TARGET = main
CFLAGS = -O2

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDLIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
