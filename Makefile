CC = gcc
CFLAGS = -Wall -Wextra
LDFLAGS = 
TARGET = huffman
SOURCES = utils.c huffman.c main.c compress.c decompress.c
OBJECTS = $(SOURCES:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
