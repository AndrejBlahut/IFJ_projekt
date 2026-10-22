#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    assert(semantic_register_builtins(global)
           == SEMANTIC_OK);

    // Spravne volani print
    DataType print_args[] = {TYPE_STRING};

    assert(semantic_check_function_call(
        global, "print", print_args, 1
    ) == SEMANTIC_OK);

    // readInt bez argumentu
    assert(semantic_check_function_call(
        global, "readInt", NULL, 0
    ) == SEMANTIC_OK);

    // readInt s argumentem - chyba 5
    DataType wrong_args[] = {TYPE_INT};

    assert(semantic_check_function_call(
        global, "readInt", wrong_args, 1
    ) == SEMANTIC_ARGUMENT_ERROR);

    // toInt vyzaduje Double
    DataType double_args[] = {TYPE_DOUBLE};
    DataType string_args[] = {TYPE_STRING};

    assert(semantic_check_function_call(
        global, "toInt", double_args, 1
    ) == SEMANTIC_OK);

    assert(semantic_check_function_call(
        global, "toInt", string_args, 1
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Kontrola navratoveho typu
    AVLNode *found = scope_search(global, "readInt");

    assert(found != NULL);
    assert(found->symbol.return_type == TYPE_INT);

    scope_free(global);

    printf("Vsechny testy vestavenych funkci prosly!\n");

    return 0;
}