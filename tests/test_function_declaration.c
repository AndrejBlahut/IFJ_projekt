/*
 * Ověřuje správnou deklaraci funkcí v tabulce symbolů.
 * Testuje registraci funkcí, duplicitní deklarace a názvy parametrů.
 * Kontroluje také požadavky na vstupní funkci @main
 * a správné uložení signatury funkce v tabulce symbolů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje správnou deklaraci funkcí
 * v tabulce symbolů. Testuje registraci funkcí, duplicitní deklarace a názvy
 * parametrů. Kontroluje také požadavky na vstupní funkci @main a správné
 * uložení signatury funkce v tabulce symbolů. použij třeba scope_create,
 * semantic_declare_function, avl_search.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    FunctionParam params[] = {{.name = "a", .type = TYPE_INT},
                              {.name = "b", .type = TYPE_DOUBLE}};

    /* Ověří správnou deklaraci funkce se dvěma parametry. */
    assert(semantic_declare_function(global, "soucet", params, 2, TYPE_DOUBLE,
                                     false) == SEMANTIC_OK);

    /* Ověří odmítnutí opakované deklarace stejné funkce. */
    assert(semantic_declare_function(global, "soucet", params, 2, TYPE_DOUBLE,
                                     false) == SEMANTIC_REDEFINITION);

    /* Ověří odmítnutí funkce s duplicitními názvy parametrů. */
    FunctionParam duplicate_params[] = {{.name = "x", .type = TYPE_INT},
                                        {.name = "x", .type = TYPE_DOUBLE}};

    assert(semantic_declare_function(global, "spatna", duplicate_params, 2,
                                     TYPE_INT, false) == SEMANTIC_REDEFINITION);

    /* Ověří odmítnutí vstupní funkce @main s parametry. */
    assert(semantic_declare_function(global, "mainSParametrem", params, 2,
                                     TYPE_UNIT,
                                     true) == SEMANTIC_ARGUMENT_ERROR);

    /* Ověří odmítnutí vstupní funkce @main s návratovým typem Int. */
    assert(semantic_declare_function(global, "mainSpatnyTyp", NULL, 0, TYPE_INT,
                                     true) == SEMANTIC_TYPE_ERROR);

    /* Ověří správnou deklaraci vstupní funkce bez parametrů a s typem Unit. */
    assert(semantic_declare_function(global, "spusteni", NULL, 0, TYPE_UNIT,
                                     true) == SEMANTIC_OK);

    /* Ověří správné uložení signatury funkce soucet v tabulce symbolů. */
    AVLNode *found = avl_search(global->symbols, "soucet");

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
