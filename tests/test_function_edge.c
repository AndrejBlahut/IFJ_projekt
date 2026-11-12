#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    // Funkce s prazdnym nazvem parametru
    FunctionParam empty_param[] = {
        {"", TYPE_INT}
    };

    assert(semantic_declare_function(
        global, "testEmpty",
        empty_param, 1,
        TYPE_INT, false
    ) == SEMANTIC_INTERNAL_ERROR);

    // Funkce s NULL nazvem parametru
    FunctionParam null_param[] = {
        {NULL, TYPE_INT}
    };

    assert(semantic_declare_function(
        global, "testNull",
        null_param, 1,
        TYPE_INT, false
    ) == SEMANTIC_INTERNAL_ERROR);

    // Dva parametry se stejnym nazvem
    FunctionParam duplicate_params[] = {
        {"a", TYPE_INT},
        {"a", TYPE_DOUBLE}
    };

    assert(semantic_declare_function(
        global, "testDuplicate",
        duplicate_params, 2,
        TYPE_INT, false
    ) == SEMANTIC_REDEFINITION);

    // Platne parametry
    FunctionParam valid_params[] = {
        {"a", TYPE_INT},
        {"b", TYPE_DOUBLE}
    };

    assert(semantic_declare_function(
        global, "testValid",
        valid_params, 2,
        TYPE_INT, false
    ) == SEMANTIC_OK);

    scope_free(global);

    printf("Vsechny edge testy funkci prosly!\n");

    return 0;
}
