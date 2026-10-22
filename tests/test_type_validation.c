#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    // Zakazany typ promenne
    assert(semantic_declare_variable(
        scope, "x", TYPE_ANY, TYPE_INT, true
    ) == SEMANTIC_TYPE_ERROR);

    // Boolean bez rozsireni BOOLTHEN
    assert(semantic_declare_variable(
        scope, "flag", TYPE_BOOLEAN, TYPE_BOOLEAN, false
    ) == SEMANTIC_TYPE_ERROR);

    // Platny typ promenne
    assert(semantic_declare_variable(
        scope, "pocet", TYPE_INT, TYPE_INT, true
    ) == SEMANTIC_OK);

    // Neplatny typ parametru
    FunctionParam params[] = {
        {.name = "a", .type = TYPE_ANY}
    };

    assert(semantic_declare_function(
        scope, "test", params, 1, TYPE_INT, false
    ) == SEMANTIC_TYPE_ERROR);

    // Platna funkce
    FunctionParam valid_params[] = {
        {.name = "a", .type = TYPE_DOUBLE}
    };

    assert(semantic_declare_function(
        scope, "foo", valid_params, 1,
        TYPE_DOUBLE, false
    ) == SEMANTIC_OK);

    scope_free(scope);

    printf("Vsechny testy validace typu prosly!\n");
    return 0;
}