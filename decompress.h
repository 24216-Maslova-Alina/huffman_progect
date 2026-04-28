#ifndef DECOMPRESS_H
#define DECOMPRESS_H

int huffman_decompress(const char* input_file, const char** files_to_extract, int files_count, const char* output_dir);
void huffman_list_files(const char* input_file);

#endif