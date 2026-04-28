#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include "utils.h"
#include "huffman.h"

// Функция для создания нового узла
Node* create_node(unsigned char symbol, int frequency) {
    Node* node = malloc(sizeof(Node));
    if (!node) {
        perror("Failed to allocate memory for node");
        exit(EXIT_FAILURE);
    }
    node->symbol = symbol;
    node->frequency = frequency;
    node->left = NULL;
    node->right = NULL;
    return node;
}

int compare_nodes(const void *a, const void *b) {
    Node *nodeA = *(Node **)a;
    Node *nodeB = *(Node **)b;
    return nodeA->frequency - nodeB->frequency;
}

Node* build_huffman_tree(const unsigned int frequencies[256]) {
    Node *nodes[256];
    int node_count = 0;
    // Создаем листовые узлы для всех символов с ненулевой частотой
    for (int i = 0; i < 256; i++) {
        if (frequencies[i] > 0) {
            nodes[node_count++] = create_node(i, frequencies[i]);
        }
    }
    // Пока в списке больше одного узла
    while (node_count > 1) {
        qsort(nodes, node_count, sizeof(Node*), compare_nodes);
        Node *left = nodes[0];
        Node *right = nodes[1];
        // Создаем новый родительский узел
        Node *parent = create_node(0, left->frequency + right->frequency);
        parent->left = left;
        parent->right = right;
        // Удаляем два узла и добавляем родительский
        nodes[0] = parent;
        for (int i = 1; i < node_count - 1; i++) {
            nodes[i] = nodes[i + 1];
        }
        node_count--;
    }
    return nodes[0];
}

// Генерация кодов Хаффмана
void generate_codes(Node* root, char* current_code, int length, HuffmanCode codes[], int *code_count) {
    if (root == NULL) return;
    if (root->left == NULL && root->right == NULL) {
        codes[*code_count].symbol = root->symbol;
        codes[*code_count].code = malloc((length + 1) * sizeof(char));
        if (!codes[*code_count].code) {
            perror("Failed to allocate memory for code");
            exit(EXIT_FAILURE);
        }
        strncpy(codes[*code_count].code, current_code, length);
        codes[*code_count].code[length] = '\0';
        (*code_count)++;
    }
    if (root->left != NULL) {
        current_code[length] = '0';
        generate_codes(root->left, current_code, length + 1, codes, code_count);
    }
    if (root->right != NULL) {
        current_code[length] = '1';
        generate_codes(root->right, current_code, length + 1, codes, code_count);
    }
}

void free_tree(Node* root) {
    if (root == NULL) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

void free_codes(HuffmanCode codes[], int code_count) {
    for (int i = 0; i < code_count; i++) {
        free(codes[i].code);
    }
}