/*
 * Ověřuje krajní případy sémantické kontroly vstupní funkce @main.
 * Testuje požadavky na počet parametrů a návratový typ funkce.
 * Kontroluje správné rozpoznání chybějící vstupní funkce,
 * platné deklarace a odmítnutí opakované deklarace.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje krajní případy sémantické
 * kontroly vstupní funkce @main. Testuje požadavky na počet parametrů a
 * návratový typ funkce. Kontroluje správné rozpoznání chybějící vstupní
 * funkce, platné deklarace a odmítnutí opakované deklarace. použij třeba
 * scope_create, semantic_check_main, semantic_declare_function.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    /* Ověří chybu při neexistující vstupní funkci @main. */
    assert(semantic_check_main(global) == SEMANTIC_UNDEFINED);

    /* Ověří odmítnutí vstupní funkce @main s parametrem. */
    FunctionParam params[] = {{"a", TYPE_INT}};

    assert(semantic_declare_function(global, "main", params, 1, TYPE_UNIT,
                                     true) == SEMANTIC_ARGUMENT_ERROR);

    /* Ověří odmítnutí návratového typu Int místo požadovaného Unit. */
    assert(semantic_declare_function(global, "main", NULL, 0, TYPE_INT, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Zaregistruje platnou vstupní funkci bez parametrů a s typem Unit. */
    assert(semantic_declare_function(global, "main", NULL, 0, TYPE_UNIT,
                                     true) == SEMANTIC_OK);

    /* Ověří úspěšné rozpoznání platné vstupní funkce. */
    assert(semantic_check_main(global) == SEMANTIC_OK);

    /* Ověří odmítnutí opakované deklarace funkce main. */
    assert(semantic_declare_function(global, "main", NULL, 0, TYPE_UNIT,
                                     true) == SEMANTIC_REDEFINITION);

    scope_free(global);

    printf("Vsechny edge testy main prosly!\n");
    return 0;
}
