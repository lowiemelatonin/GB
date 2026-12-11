TARGET = main
SRC = *.c

CC = gcc
CFLAGS = -Wall -std=c99 -I. -L.
LIBS = -lraylib -lm

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(SRC) $(CFLAGS) -o $(TARGET) $(LIBS)

clean:
	rm -f $(TARGET)