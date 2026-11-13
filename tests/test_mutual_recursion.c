#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    FunctionParam params[] = {
        {"n", TYPE_INT}
    };

    // Prvni faze: registrace obou funkci.
    assert(semantic_declare_function(
        global, "suda", params, 1,
        TYPE_INT, false
    ) == SEMANTIC_OK);

    assert(semantic_declare_function(
        global, "licha", params, 1,
        TYPE_INT, false
    ) == SEMANTIC_OK);

    // Druha faze: kontrola vzajemnych volani.
    DataType args[] = {TYPE_INT};

    assert(semantic_check_function_call(
        global, "licha", args, 1
    ) == SEMANTIC_OK);

    assert(semantic_check_function_call(
        global, "suda", args, 1
    ) == SEMANTIC_OK);

    // Overeni navratovych typu.
    DataType result = TYPE_UNKNOWN;

    assert(semantic_get_function_return_type(
        global, "suda", &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_INT);

    assert(semantic_get_function_return_type(
        global, "licha", &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_INT);

    // Rekurzivni funkce vyzaduji explicitni typ.
    assert(semantic_check_function_return_requirement(
        true, false, true
    ) == SEMANTIC_OK);

    assert(semantic_check_function_return_requirement(
        false, false, true
    ) == SEMANTIC_TYPE_ERROR);

    scope_free(global);

    printf("Test vzajemne rekurze prosel!\n");

    return 0;
}
