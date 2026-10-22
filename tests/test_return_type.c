#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    assert(semantic_declare_function(
        global, "soucet", NULL, 0,
        TYPE_INT, false
    ) == SEMANTIC_OK);

    DataType result_type = TYPE_UNKNOWN;

    assert(semantic_get_function_return_type(
        global, "soucet", &result_type
    ) == SEMANTIC_OK);

    assert(result_type == TYPE_INT);

    assert(semantic_get_function_return_type(
        global, "neexistuje", &result_type
    ) == SEMANTIC_UNDEFINED);

    scope_free(global);

    printf("Vsechny testy navratovych typu prosly!\n");
    return 0;
}