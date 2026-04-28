#ifndef UTILS_H
#define UTILS_H
#include <stdio.h>
#include <stdbool.h>

void show_progress(long processed, long total);
void reset_bit_stream();
void write_bit(FILE* file, bool bit);
void flush_bits(FILE* file);
int read_bit(FILE* file);
void pad_bits(FILE* file);

#endif