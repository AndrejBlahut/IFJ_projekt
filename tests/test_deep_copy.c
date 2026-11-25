/*
 * Ověřuje hluboké kopírování symbolů při vkládání do tabulky symbolů.
 * Testuje nezávislost uložených názvů funkcí a parametrů
 * na původních řetězcích v paměti volajícího.
 * Kontroluje také zachování datových typů parametrů
 * po změně původních hodnot.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje hluboké kopírování
 * symbolů při vkládání do tabulky symbolů. Testuje nezávislost uložených
 * názvů funkcí a parametrů na původních řetězcích v paměti volajícího.
 * Kontroluje také zachování datových typů parametrů po změně původních
 * hodnot. použij třeba scope_create, scope_insert, scope_search.
 */
#include "symtable.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    /* Připraví původní názvy funkce a parametrů v paměti volajícího. */
    char function_name[] = "soucet";
    char param1_name[] = "prvni";
    char param2_name[] = "druhy";

    FunctionParam params[] = {{param1_name, TYPE_INT}, {param2_name, TYPE_INT}};

    Symbol function = {0};
    function.kind = SYMBOL_FUNCTION;
    function.params = params;
    function.param_count = 2;
    function.return_type = TYPE_INT;

    /* Vloží funkci do tabulky symbolů. */
    assert(scope_insert(global, function_name, &function) == SYMTABLE_OK);

    /* Změní původní řetězce po vložení funkce. */
    strcpy(function_name, "xxxxxx");
    strcpy(param1_name, "xxxxx");
    strcpy(param2_name, "xxxxx");

    /* Ověří, že tabulka symbolů zachovala původní hodnoty. */
    AVLNode *node = scope_search(global, "soucet");

    assert(node != NULL);
    assert(node->symbol.kind == SYMBOL_FUNCTION);
    assert(node->symbol.param_count == 2);

    assert(strcmp(node->symbol.params[0].name, "prvni") == 0);

    assert(strcmp(node->symbol.params[1].name, "druhy") == 0);

    /* Změní datový typ parametru v původním poli. */
    params[0].type = TYPE_STRING;

    /* Ověří, že uložená kopie parametru zůstala nezměněná. */
    assert(node->symbol.params[0].type == TYPE_INT);

    /* Ověří, že změněný název funkce v tabulce neexistuje. */
    assert(scope_search(global, "xxxxxx") == NULL);

    scope_free(global);

    printf("Test hlubokeho kopirovani prosel!\n");

    return 0;
}
