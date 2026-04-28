#ifndef COMPRESS_H
#define COMPRESS_H

#define HUFFMAN_SIGNATURE "HUFFv1"  // 6-байтовая сигнатура
#define MAX_FILENAME_LEN 256

#pragma pack(push, 1)
typedef struct {
    char filename[MAX_FILENAME_LEN];
    unsigned long file_size;
    unsigned long data_offset;
    unsigned int frequencies[256];
} FileMetadata;
#pragma pack(pop)

int huffman_compress(char **files, int file_count, const char *output_file);

#endif