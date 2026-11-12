#include "symtable.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    // Puvodni nazvy v pameti volajiciho.
    char function_name[] = "soucet";
    char param1_name[] = "prvni";
    char param2_name[] = "druhy";

    FunctionParam params[] = {
        {param1_name, TYPE_INT},
        {param2_name, TYPE_INT}
    };

    Symbol function = {0};
    function.kind = SYMBOL_FUNCTION;
    function.params = params;
    function.param_count = 2;
    function.return_type = TYPE_INT;

    // Vlozeni funkce do tabulky symbolu.
    assert(scope_insert(
        global, function_name, &function
    ) == SYMTABLE_OK);

    // Zmena puvodnich retezcu.
    strcpy(function_name, "xxxxxx");
    strcpy(param1_name, "xxxxx");
    strcpy(param2_name, "xxxxx");

    // Tabulka musi zachovat puvodni hodnoty.
    AVLNode *node = scope_search(global, "soucet");

    assert(node != NULL);
    assert(node->symbol.kind == SYMBOL_FUNCTION);
    assert(node->symbol.param_count == 2);

    assert(strcmp(
        node->symbol.params[0].name, "prvni"
    ) == 0);

    assert(strcmp(
        node->symbol.params[1].name, "druhy"
    ) == 0);

    // Zmena puvodnich typu parametru.
    params[0].type = TYPE_STRING;

    // Ulozena kopie se nesmi zmenit.
    assert(node->symbol.params[0].type == TYPE_INT);

    // Puvodni zmeneny nazev v tabulce neexistuje.
    assert(scope_search(global, "xxxxxx") == NULL);

    scope_free(global);

    printf("Test hlubokeho kopirovani prosel!\n");

    return 0;
}
