#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// Статические переменные для каждого потока
static struct {
    unsigned char buffer;
    int bit_count;
    FILE *file;
} bit_stream = {0, 0, NULL};

// Отображение прогресса
void show_progress(long processed, long total) {
    if (total == 0) return;
    int percent = (processed * 100) / total;
    printf("\rProgress: %d%%", percent);
    fflush(stdout);
}

void reset_bit_stream() {
    bit_stream.buffer = 0;
    bit_stream.bit_count = 0;
    bit_stream.file = NULL;
}

void write_bit(FILE* file, bool bit) {
    if (file != bit_stream.file) {
        reset_bit_stream();
        bit_stream.file = file;
    }
    bit_stream.buffer |= (bit << (7 - bit_stream.bit_count++));
    if (bit_stream.bit_count == 8) {
        fwrite(&bit_stream.buffer, 1, 1, file);
        bit_stream.buffer = 0;
        bit_stream.bit_count = 0;
    }
}

void flush_bits(FILE* file) {
    if (bit_stream.bit_count > 0 && file == bit_stream.file) {
        bit_stream.buffer <<= (8 - bit_stream.bit_count);
        fwrite(&bit_stream.buffer, 1, 1, file);
        reset_bit_stream();
    }
}

int read_bit(FILE* file) {
    if (file != bit_stream.file) {
        reset_bit_stream();
        bit_stream.file = file;
    }
    if (bit_stream.bit_count == 0) {
        if (fread(&bit_stream.buffer, 1, 1, file) != 1) {
            return EOF;
        }
        bit_stream.bit_count = 8;
    }
    return (bit_stream.buffer >> (--bit_stream.bit_count)) & 1;
}

void pad_bits(FILE* file) {
    if (bit_stream.bit_count > 0 && file == bit_stream.file) {
        bit_stream.buffer <<= (8 - bit_stream.bit_count);
        fwrite(&bit_stream.buffer, 1, 1, file);
        reset_bit_stream();
    }
}