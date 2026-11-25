/*
 * Ověřuje sémantickou kontrolu vstupní funkce @main.
 * Testuje chování programu bez vstupní funkce,
 * po registraci první vstupní funkce a při registraci druhé.
 * Kontroluje správné rozpoznání chybějící a duplicitní
 * vstupní funkce programu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * vstupní funkce @main. Testuje chování programu bez vstupní funkce, po
 * registraci první vstupní funkce a při registraci druhé. Kontroluje správné
 * rozpoznání chybějící a duplicitní vstupní funkce programu. použij třeba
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

    /* Zaregistruje první vstupní funkci programu. */
    assert(semantic_declare_function(global, "start", NULL, 0, TYPE_UNIT,
                                     true) == SEMANTIC_OK);

    /* Ověří úspěšné rozpoznání jediné vstupní funkce. */
    assert(semantic_check_main(global) == SEMANTIC_OK);

    /* Zaregistruje druhou funkci označenou jako vstupní. */
    assert(semantic_declare_function(global, "druhyStart", NULL, 0, TYPE_UNIT,
                                     true) == SEMANTIC_OK);

    /* Ověří odmítnutí programu s více vstupními funkcemi. */
    assert(semantic_check_main(global) == SEMANTIC_REDEFINITION);

    scope_free(global);

    printf("Vsechny testy @main prosly!\n");
    return 0;
}
