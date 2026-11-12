#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    assert(semantic_register_builtins(global)
           == SEMANTIC_OK);

    DataType valid_int[] = {TYPE_INT};
    DataType valid_string[] = {TYPE_STRING};
    DataType invalid_unknown[] = {TYPE_UNKNOWN};
    DataType invalid_any[] = {TYPE_ANY};
    DataType invalid_boolean[] = {TYPE_BOOLEAN};

    // Spravne volani print(Int)
    assert(semantic_check_function_call(
        global, "print", valid_int, 1
    ) == SEMANTIC_OK);

    // Spravne volani toStr(String)
    assert(semantic_check_function_call(
        global, "toStr", valid_string, 1
    ) == SEMANTIC_OK);

    // Neznamy typ argumentu
    assert(semantic_check_function_call(
        global, "print", invalid_unknown, 1
    ) == SEMANTIC_ARGUMENT_ERROR);

    // TYPE_ANY neni konkretni typ vyrazu
    assert(semantic_check_function_call(
        global, "print", invalid_any, 1
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Boolean zatim nepovolujeme jako argument Any
    assert(semantic_check_function_call(
        global, "print", invalid_boolean, 1
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Chybny pocet argumentu
    assert(semantic_check_function_call(
        global, "print", NULL, 0
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Neexistujici funkce
    assert(semantic_check_function_call(
        global, "neexistuje", NULL, 0
    ) == SEMANTIC_UNDEFINED);

    // NULL argumenty pri nenulovem poctu
    assert(semantic_check_function_call(
        global, "print", NULL, 1
    ) == SEMANTIC_INTERNAL_ERROR);

    scope_free(global);

    printf("Vsechny edge testy vestavenych funkci prosly!\n");

    return 0;
}
