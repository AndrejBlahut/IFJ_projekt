#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    // Simulujeme prvni pruchod programem.
    // Zaregistrujeme funkce pred kontrolou jejich tel.

    FunctionParam params[] = {
        {"a", TYPE_INT},
        {"b", TYPE_INT}
    };

    assert(semantic_declare_function(
        global, "soucet",
        params, 2,
        TYPE_INT, false
    ) == SEMANTIC_OK);

    assert(semantic_declare_function(
        global, "run",
        NULL, 0,
        TYPE_UNIT, true
    ) == SEMANTIC_OK);

    // Overime platnost vstupni funkce.
    assert(semantic_check_main(global)
           == SEMANTIC_OK);

    // Simulujeme druhy pruchod:
    // Kontrolujeme volani soucet z funkce run.
    DataType arguments[] = {
        TYPE_INT,
        TYPE_INT
    };

    assert(semantic_check_function_call(
        global, "soucet",
        arguments, 2
    ) == SEMANTIC_OK);

    // Zjistime navratovy typ volane funkce.
    DataType return_type = TYPE_UNKNOWN;

    assert(semantic_get_function_return_type(
        global, "soucet", &return_type
    ) == SEMANTIC_OK);

    assert(return_type == TYPE_INT);

    // Kontrola spatneho poctu argumentu.
    assert(semantic_check_function_call(
        global, "soucet",
        arguments, 1
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Kontrola spatneho typu argumentu.
    DataType wrong_arguments[] = {
        TYPE_STRING,
        TYPE_INT
    };

    assert(semantic_check_function_call(
        global, "soucet",
        wrong_arguments, 2
    ) == SEMANTIC_ARGUMENT_ERROR);

    // Neexistujici funkce.
    assert(semantic_check_function_call(
        global, "neexistuje",
        NULL, 0
    ) == SEMANTIC_UNDEFINED);

    scope_free(global);

    printf("Test dopredneho volani funkci prosel!\n");

    return 0;
}
