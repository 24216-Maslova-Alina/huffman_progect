#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "huffman.h"
#include "compress.h"
#include "decompress.h"

#define MAX_FILES 256
#define NAME_PROJECT "huffman"
#define VERSION "1.0.0"
#define HELP "Usage: huffman [options] [files]\n" \
    "Compress or decompress files using the Huffman algorithm\n" \
    "Options:\n" \
    "   -c, --compress        Compress the specified files\n" \
    "   -d, --decompress      Decompress the specified files\n" \
    "   -v, --version         Outputs the program version\n" \
    "   -h, --help            Outputs this message\n" \
    "   -o, --output          Specify the output file or directory\n" \
    "   -l, --list            List files in the archive\n" \
    "   -f, --file            Specify files to extract (can be used multiple times)\n" \
    "Examples:\n" \
    "   huffman --compress file1.txt file2.txt -o archive.huf\n" \
    "                        (Compress file1.txt and file2.txt into archive.huf)\n" \
    "   huffman --decompress archive.huf -f file1.txt -f file2.txt -o output_dir/\n" \
    "                        (Decompress file1.txt and file2.txt from archive.huf into output_dir/)\n" \
    "   huffman --decompress archive.huf -o output_dir/\n" \
    "                        (Decompress all files from archive.huf into output_dir/)\n" \
    "   huffman --list archive.huf\n" \
    "                        (List files in archive.huf)\n"

void print_version() {
    printf("%s version %s\n", NAME_PROJECT, VERSION);
}

void help() {
    printf("%s\n", HELP);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Error: No arguments provided.\n");
        help();
        return EXIT_FAILURE;
    }

    char *files[MAX_FILES];
    char *output = NULL;
    char *files_to_extract[MAX_FILES];
    int file_count = 0;
    int files_to_extract_count = 0;
    int compress_flag = -1; // 0 - сжатие, 1 - распаковка
    int result;

    // Разбор аргументов командной строки
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v") || !strcmp(argv[i], "--version")) {
            print_version();
            return EXIT_SUCCESS;
        } else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            help();
            return EXIT_SUCCESS;
        } else if (!strcmp(argv[i], "-l") || !strcmp(argv[i], "--list")) {
            if (i + 1 < argc) {
                huffman_list_files(argv[i + 1]);
                return EXIT_SUCCESS;
            } else {
                fprintf(stderr, "Error: No archive file specified for listing.\n");
                help();
                return EXIT_FAILURE;
            }
        } else if (!strcmp(argv[i], "-c") || !strcmp(argv[i], "--compress")) {
            compress_flag = 0;
        } else if (!strcmp(argv[i], "-d") || !strcmp(argv[i], "--decompress")) {
            compress_flag = 1;
        } else if (!strcmp(argv[i], "-o") || !strcmp(argv[i], "--output")) {
            if (i + 1 < argc) {
                output = argv[++i];
            } else {
                fprintf(stderr, "Error: No output file or directory specified with -o option.\n");
                help();
                return EXIT_FAILURE;
            }
        } else if (!strcmp(argv[i], "-f") || !strcmp(argv[i], "--file")) {
            if (i + 1 < argc) {
                if (files_to_extract_count < MAX_FILES) {
                    files_to_extract[files_to_extract_count++] = argv[++i];
                } else {
                    fprintf(stderr, "Error: Too many files to extract (max %d).\n", MAX_FILES);
                    return EXIT_FAILURE;
                }
            } else {
                fprintf(stderr, "Error: No file specified with -f option.\n");
                help();
                return EXIT_FAILURE;
            }
        } else {
            if (file_count < MAX_FILES) {
                files[file_count++] = argv[i];
            } else {
                fprintf(stderr, "Error: Too many files (max %d).\n", MAX_FILES);
                return EXIT_FAILURE;
            }
        }
    }

    if (compress_flag == -1) {
        fprintf(stderr, "Error: No operation specified (use -c or -d or -l).\n");
        help();
        return EXIT_FAILURE;
    }

    if (compress_flag == 0) {
        if (file_count == 0) {
            fprintf(stderr, "Error: No input files provided.\n");
            return EXIT_FAILURE;
        }
        const char *output_file = output ? output : "archive.huf";
        result = huffman_compress(files, file_count, output_file);
        if (result == 0) {
            FILE *output_file_ptr = fopen(output_file, "rb");
            if (!output_file_ptr) {
                perror("Failed to open output file");
                return EXIT_FAILURE;
            }
            fseek(output_file_ptr, 0, SEEK_END);
            long compressed_size = ftell(output_file_ptr);
            fclose(output_file_ptr);
            long original_size = 0;
            for (int i = 0; i < file_count; i++) {
                FILE *file = fopen(files[i], "rb");
                if (!file) {
                    perror("Failed to open input file");
                    return EXIT_FAILURE;
                }
                fseek(file, 0, SEEK_END);
                original_size += ftell(file);
                fclose(file);
            }
            double ratio = (double)compressed_size / original_size;
            printf("Original size: %ld bytes\n", original_size);
            printf("Compressed size: %ld bytes\n", compressed_size);
            printf("Compression ratio: %.2f\n", ratio);
        }
    } else if (compress_flag == 1) {
        if (file_count != 1) {
            fprintf(stderr, "Error: Exactly one archive file must be specified for decompression.\n");
            return EXIT_FAILURE;
        }
        result = huffman_decompress(files[0], 
                                   (const char**)files_to_extract, 
                                   files_to_extract_count, 
                                   output);
        if (result != 0) {
            fprintf(stderr, "Error during decompression.\n");
            return EXIT_FAILURE;
        }
    }

    if (result != 0) {
        fprintf(stderr, "Operation failed with error code %d\n", result);
        return EXIT_FAILURE;
    }

    return 0;
}