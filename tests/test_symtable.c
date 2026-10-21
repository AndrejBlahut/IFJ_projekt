#include "symtable.h"
#include <stdio.h>

int main(void) {
    AVLNode *root = NULL;

    FunctionParam params[] = {
        {.name = "a", .type = TYPE_INT},
        {.name = "b", .type = TYPE_INT}
    };

    Symbol function = {
        .kind = SYMBOL_FUNCTION,
        .params = params,
        .param_count = 2,
        .return_type = TYPE_INT,
        .is_main = false
    };

    SymtableResult result =
        symtable_insert(&root, "soucet", &function);

    if (result != SYMTABLE_OK) {
        printf("CHYBA: Vlozeni funkce\n");
        return 1;
    }

    AVLNode *found = avl_search(root, "soucet");

    if (found != NULL) {
        printf("Funkce: %s\n", found->key);
        printf("Pocet parametru: %zu\n",
               found->symbol.param_count);

        for (size_t i = 0;
             i < found->symbol.param_count; i++) {
            printf("Parametr: %s\n",
                   found->symbol.params[i].name);
        }

        printf("Navratovy typ Int: %s\n",
               found->symbol.return_type == TYPE_INT
                   ? "Ano" : "Ne");
    }

    avl_free(root);
    return 0;
}