#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "huffman.h"
#include "utils.h"
#include "compress.h"
#define BUFFER_SIZE 8192  // Оптимальный размер буфера (8 KB)
unsigned char buffer[BUFFER_SIZE];
size_t bytes_read;
int huffman_compress(char **files, int file_count, const char *output_file) {
    if (file_count <= 0 || !files || !output_file) {
        fprintf(stderr, "Incorrect parameters\n");
        return EXIT_FAILURE;
    }
    FileMetadata *metadata = calloc(file_count, sizeof(FileMetadata));
    if (!metadata) {
        perror("Error allocation memory");
        return EXIT_FAILURE;
    }
    // 1. Сбор статистики по файлам
    for (int i = 0; i < file_count; i++) {
        strncpy(metadata[i].filename, files[i], MAX_FILENAME_LEN-1);
        FILE *file = fopen(files[i], "rb");
        if (!file) {
            perror("Error open file");
            free(metadata);
            return EXIT_FAILURE;
        }
        fseek(file, 0, SEEK_END);
        metadata[i].file_size = ftell(file);
        fseek(file, 0, SEEK_SET);
        while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, file)) > 0) {
            for (size_t j = 0; j < bytes_read; j++) {
                metadata[i].frequencies[buffer[j]]++;
            }
        }
    }
    // 2. Создание архива
    FILE *output = fopen(output_file, "wb");
    if (!output) {
        perror("Error create");
        free(metadata);
        return EXIT_FAILURE;
    }
    // Запись сигнатуры
    fwrite(HUFFMAN_SIGNATURE, 1, 6, output);
    // Запись количества файлов
    fwrite(&file_count, sizeof(int), 1, output);
    long data_start = ftell(output) + file_count * sizeof(FileMetadata);
    // 3. Запись метаданных с временными смещениями
    for (int i = 0; i < file_count; i++) {
        metadata[i].data_offset = data_start;
        fwrite(&metadata[i], sizeof(FileMetadata), 1, output);
        // Расчет предполагаемого размера сжатых данных
        Node *root = build_huffman_tree(metadata[i].frequencies);
        HuffmanCode codes[256];
        int code_count = 0;
        char code[256] = {0};
        generate_codes(root, code, 0, codes, &code_count);
        unsigned long bits = 0;
        for (int j = 0; j < 256; j++) {
            if (metadata[i].frequencies[j] > 0) {
                for (int k = 0; k < code_count; k++) {
                    if (codes[k].symbol == (unsigned char)j) {
                        bits += metadata[i].frequencies[j] * strlen(codes[k].code);
                        break;
                    }
                }
            }
        }
        data_start += (bits + 7) / 8; // Байты с округлением вверх
        free_tree(root);
        free_codes(codes, code_count);
    }
   // 4. Запись сжатых данных
    for (int i = 0; i < file_count; i++) {
        FILE *input = fopen(files[i], "rb");
        if (!input) {
            perror("Ошибка открытия файла");
            fclose(output);
            free(metadata);
            return EXIT_FAILURE;
        }

        Node *root = build_huffman_tree(metadata[i].frequencies);
        HuffmanCode codes[256];
        int code_count = 0;
        char code[256] = {0};
        generate_codes(root, code, 0, codes, &code_count);

        // Оптимизация: создаем хеш-таблицу для быстрого доступа к кодам
        HuffmanCode *code_map[256] = {NULL};
        for (int k = 0; k < code_count; k++) {
            code_map[codes[k].symbol] = &codes[k];
        }

        // Использование буфера для оптимизации чтения
        unsigned char buffer[BUFFER_SIZE];
        size_t bytes_read;
        long processed = 0;

        while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, input)) > 0) {
            for (size_t j = 0; j < bytes_read; j++) {
                unsigned char byte = buffer[j];
                
                // Быстрый поиск кода через хеш-таблицу
                HuffmanCode *code = code_map[byte];
                if (code) {
                    for (char *c = code->code; *c; c++) {
                        write_bit(output, *c == '1');
                    }
                }
            }
            processed += bytes_read;
            show_progress(processed, metadata[i].file_size);
        }

        printf("\n");
        pad_bits(output); // Важно: выравнивание после каждого файла!
        fclose(input);

        free_tree(root);
        free_codes(codes, code_count);
    }
    flush_bits(output); 
    fclose(output);
    free(metadata);
    return EXIT_SUCCESS;
}