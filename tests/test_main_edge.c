#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    // Zatim neexistuje zadna funkce @main.
    assert(semantic_check_main(global)
           == SEMANTIC_UNDEFINED);

    // @main nesmi mit parametry.
    FunctionParam params[] = {
        {"a", TYPE_INT}
    };

    assert(semantic_declare_function(
        global, "main",
        params, 1,
        TYPE_UNIT, true
    ) == SEMANTIC_ARGUMENT_ERROR);

    // @main musi mit navratovy typ Unit.
    assert(semantic_declare_function(
        global, "main",
        NULL, 0,
        TYPE_INT, true
    ) == SEMANTIC_TYPE_ERROR);

    // Platna vstupni funkce.
    assert(semantic_declare_function(
        global, "main",
        NULL, 0,
        TYPE_UNIT, true
    ) == SEMANTIC_OK);

    assert(semantic_check_main(global)
           == SEMANTIC_OK);

    // Opakovana deklarace funkce.
    assert(semantic_declare_function(
        global, "main",
        NULL, 0,
        TYPE_UNIT, true
    ) == SEMANTIC_REDEFINITION);

    scope_free(global);

    printf("Vsechny edge testy main prosly!\n");
    return 0;
}
