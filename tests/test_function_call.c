#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    FunctionParam params[] = {
        {.name = "a", .type = TYPE_INT},
        {.name = "b", .type = TYPE_DOUBLE}
    };

    Symbol function = {
        .kind = SYMBOL_FUNCTION,
        .params = params,
        .param_count = 2,
        .return_type = TYPE_DOUBLE,
        .is_main = false
    };

    assert(scope_insert(scope, "soucet", &function)
           == SYMTABLE_OK);

    // Spravne typy argumentu
    DataType args_ok[] = {TYPE_INT, TYPE_DOUBLE};

    assert(semantic_check_function_call(
        scope, "soucet", args_ok, 2
    ) == SEMANTIC_OK);

    // Povolena implicitni konverze Int -> Double
    DataType args_conversion[] = {TYPE_INT, TYPE_INT};

    assert(semantic_check_function_call(
        scope, "soucet", args_conversion, 2
    ) == SEMANTIC_OK);

    // Spatny pocet argumentu
    DataType args_few[] = {TYPE_INT};

    assert(semantic_check_function_call(
        scope, "soucet", args_few, 1
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Spatny typ argumentu
    DataType args_wrong[] = {TYPE_STRING, TYPE_DOUBLE};

    assert(semantic_check_function_call(
        scope, "soucet", args_wrong, 2
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Nedefinovana funkce
    assert(semantic_check_function_call(
        scope, "neexistuje", args_ok, 2
    ) == SEMANTIC_UNDEFINED);

    scope_free(scope);

    printf("Vsechny testy volani funkci prosly!\n");

    return 0;
}