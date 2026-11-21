#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    // Funkce bez explicitniho navratoveho typu.
    assert(semantic_declare_function(
        global, "soucet",
        NULL, 0,
        TYPE_UNKNOWN, false
    ) == SEMANTIC_OK);

    AVLNode *node = scope_search(global, "soucet");
    assert(node != NULL);
    assert(!node->symbol.has_explicit_return_type);

    DataType result = TYPE_UNKNOWN;

    // Zatim nelze zjistit navratovy typ.
    assert(semantic_get_function_return_type(
        global, "soucet", &result
    ) == SEMANTIC_PENDING_TYPE);

    // Simulujeme odvozeni typu z tela funkce.
    assert(semantic_set_function_return_type(
        global, "soucet", TYPE_INT
    ) == SEMANTIC_OK);

    assert(node->symbol.return_type == TYPE_INT);
    assert(!node->symbol.has_explicit_return_type);

    // Nyni je navratovy typ znamy.
    assert(semantic_get_function_return_type(
        global, "soucet", &result
    ) == SEMANTIC_OK);

    assert(result == TYPE_INT);

    // Typ uz nesmime znovu zmenit.
    assert(semantic_set_function_return_type(
        global, "soucet", TYPE_STRING
    ) == SEMANTIC_TYPE_ERROR);

    // Neexistujici funkce.
    assert(semantic_set_function_return_type(
        global, "neexistuje", TYPE_INT
    ) == SEMANTIC_UNDEFINED);

    // Neplatny odvozeny typ.
    assert(semantic_set_function_return_type(
        global, "soucet", TYPE_UNKNOWN
    ) == SEMANTIC_TYPE_ERROR);

    scope_free(global);

    printf("Vsechny testy odvozovani navratovych typu prosly!\n");

    return 0;
}
