#ifndef HUFFMAN_H
#define HUFFMAN_H
#include <stdio.h>

typedef struct Node {
    unsigned char symbol;
    int frequency;
    struct Node *left;
    struct Node *right;
} Node;

typedef struct {
    unsigned char symbol;
    char* code;
} HuffmanCode;

Node* build_huffman_tree(const unsigned int frequencies[256]);
void generate_codes(Node* root, char* current_code, int length, HuffmanCode codes[], int *code_count);
void free_tree(Node* root);
void free_codes(HuffmanCode codes[], int code_count);

#endif