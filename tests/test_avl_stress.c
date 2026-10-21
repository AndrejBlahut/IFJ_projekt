#include "symtable.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Overeni vysky a vyvazeni celeho stromu
static int check_avl(const AVLNode *node) {
    if (node == NULL) {
        return 0;
    }

    int left = check_avl(node->left);
    int right = check_avl(node->right);

    int diff = left - right;

    assert(diff >= -1 && diff <= 1);

    int actual_height = 1 + (left > right ? left : right);

    assert(node->height == actual_height);

    return actual_height;
}

int main(void) {
    AVLNode *root = NULL;

    Symbol symbol = {
        .kind = SYMBOL_VARIABLE,
        .type = TYPE_INT,
        .is_mutable = true
    };

    // Vlozeni 1000 symbolu
    for (int i = 0; i < 1000; i++) {
        char key[32];
        snprintf(key, sizeof(key), "var_%04d", i);

        assert(symtable_insert(&root, key, &symbol)
               == SYMTABLE_OK);
    }

    // Kontrola AVL vlastnosti
    check_avl(root);

    // Vyhledani vsech symbolu
    for (int i = 0; i < 1000; i++) {
        char key[32];
        snprintf(key, sizeof(key), "var_%04d", i);

        AVLNode *found = avl_search(root, key);

        assert(found != NULL);
        assert(strcmp(found->key, key) == 0);
    }

    // Kontrola neexistujiciho symbolu
    assert(avl_search(root, "neexistuje") == NULL);

    avl_free(root);

    printf("AVL stress test uspesne prosel!\n");
    return 0;
}