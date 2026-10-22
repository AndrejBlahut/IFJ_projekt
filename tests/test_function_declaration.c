#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    FunctionParam params[] = {
        {.name = "a", .type = TYPE_INT},
        {.name = "b", .type = TYPE_DOUBLE}
    };

    // Spravna deklarace funkce
    assert(semantic_declare_function(
        global, "soucet", params, 2,
        TYPE_DOUBLE, false
    ) == SEMANTIC_OK);

    // Opakovana deklarace stejne funkce
    assert(semantic_declare_function(
        global, "soucet", params, 2,
        TYPE_DOUBLE, false
    ) == SEMANTIC_REDEFINITION);

    // Duplicitni nazvy parametru
    FunctionParam duplicate_params[] = {
        {.name = "x", .type = TYPE_INT},
        {.name = "x", .type = TYPE_DOUBLE}
    };

    assert(semantic_declare_function(
        global, "spatna", duplicate_params, 2,
        TYPE_INT, false
    ) == SEMANTIC_REDEFINITION);

    // @main nesmi mit parametry
    assert(semantic_declare_function(
        global, "mainSParametrem", params, 2,
        TYPE_UNIT, true
    ) == SEMANTIC_ARGUMENT_ERROR);

    // @main musi vracet Unit
    assert(semantic_declare_function(
        global, "mainSpatnyTyp", NULL, 0,
        TYPE_INT, true
    ) == SEMANTIC_TYPE_ERROR);

    // Spravna vstupni funkce
    assert(semantic_declare_function(
        global, "spusteni", NULL, 0,
        TYPE_UNIT, true
    ) == SEMANTIC_OK);

    // Kontrola ulozene signatury
    AVLNode *found = avl_search(
        global->symbols, "soucet"
    );

    assert(found != NULL);
    assert(found->symbol.kind == SYMBOL_FUNCTION);
    assert(found->symbol.param_count == 2);
    assert(found->symbol.params[0].type == TYPE_INT);
    assert(found->symbol.params[1].type == TYPE_DOUBLE);
    assert(found->symbol.return_type == TYPE_DOUBLE);

    scope_free(global);

    printf("Vsechny testy deklaraci funkci prosly!\n");
    return 0;
}