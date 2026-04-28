#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "huffman.h"
#include "utils.h"
#include "compress.h"
#include "decompress.h"

static int read_metadata(FILE* input, FileMetadata** metadata, int* file_count) {
    char signature[6];
    if (fread(signature, 1, 6, input) != 6 || 
        memcmp(signature, HUFFMAN_SIGNATURE, 6) != 0) {
        return 0; // Неверный формат
    }
    if (fread(file_count, sizeof(int), 1, input) != 1) {
        return 0;
    }
    *metadata = malloc(*file_count * sizeof(FileMetadata));
    if (!*metadata) return 0;
    return fread(*metadata, sizeof(FileMetadata), *file_count, input) == *file_count;
}

static int extract_file(FILE* input, const FileMetadata* meta, const char* output_dir) {
    char output_path[1024];
    if (output_dir) {
        snprintf(output_path, sizeof(output_path), "%s/%s", output_dir, meta->filename);
    } else {
        strncpy(output_path, meta->filename, sizeof(output_path));
    }

    FILE* output = fopen(output_path, "wb");
    if (!output) {
        perror("Failed to open output file");
        return 0;
    }
    // Сбрасываем битовый поток перед чтением нового файла
    reset_bit_stream();

    fseek(input, meta->data_offset, SEEK_SET);
    Node* root = build_huffman_tree(meta->frequencies);
    Node* current = root;
    int bit;
    unsigned long remaining = meta->file_size;

    while (remaining > 0) {
        int bit = read_bit(input);
        if (bit == EOF) break;  // Выход, если конец файла

        current = bit ? current->right : current->left;
        if (!current->left && !current->right) {
            fputc(current->symbol, output);
            remaining--;
            current = root;
        }
    }
    if (remaining > 0) {
        fprintf(stderr, "Warning: File '%s' ended prematurely (missing %lu bytes)\n", meta->filename, remaining);
        if (current != root && !current->left && !current->right) {
            fputc(current->symbol, output);
            remaining--;
        }
    }

    fclose(output);
    free_tree(root);
    return remaining == 0;
}

int huffman_decompress(const char* input_file, const char** files_to_extract, int files_count, const char* output_dir) {
    FILE* input = fopen(input_file, "rb");
    if (!input) {
        perror("Error opening archive");
        return -1;
    }

    FileMetadata* metadata;
    int file_count;
    if (!read_metadata(input, &metadata, &file_count)) {
        fclose(input);
        fprintf(stderr, "Error reading metadata\n");
        return -1;
    }

    int extract_all = (files_count == 0);
    int success = 0;

    for (int i = 0; i < file_count; i++) {
        int should_extract = extract_all;

        if (!extract_all) {
            for (int j = 0; j < files_count; j++) {
                if (strcmp(metadata[i].filename, files_to_extract[j]) == 0) {
                    should_extract = 1;
                    break;
                }
            }
        }

        if (should_extract) {
            printf("Unpacking: %s\n", metadata[i].filename);
            if (extract_file(input, &metadata[i], output_dir)) {
                success++;
            } else {
                fprintf(stderr, "Error unpacking: %s\n", metadata[i].filename);
            }
        }
    }

    free(metadata);
    fclose(input);

    if (!extract_all && success != files_count) {
        fprintf(stderr, "Successfully unpacking %d from %d files\n", success, files_count);
        return -1;
    }

    return 0;
}

void huffman_list_files(const char* input_file) {
    FILE* input = fopen(input_file, "rb");
    if (!input) {
        perror("Error open archive");
        return;
    }

    FileMetadata* metadata;
    int file_count;
    if (!read_metadata(input, &metadata, &file_count)) {
        fclose(input);
        fprintf(stderr, "Error reading metadata\n");
        return;
    }

    printf("Files in archive :\n");
    for (int i = 0; i < file_count; i++) {
        printf("- %s (%lu bite)\n", metadata[i].filename, metadata[i].file_size);
    }

    free(metadata);
    fclose(input);
}