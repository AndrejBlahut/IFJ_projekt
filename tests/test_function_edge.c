/*
 * Ověřuje krajní případy deklarace funkcí a jejich parametrů.
 * Testuje neplatné názvy parametrů, duplicitní názvy
 * a správnou registraci funkce s platnými parametry.
 * Kontroluje odpovídající návratové kódy sémantické analýzy.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje krajní případy deklarace
 * funkcí a jejich parametrů. Testuje neplatné názvy parametrů, duplicitní
 * názvy a správnou registraci funkce s platnými parametry. Kontroluje
 * odpovídající návratové kódy sémantické analýzy. použij třeba scope_create,
 * semantic_declare_function, scope_free.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    /* Ověří odmítnutí funkce s prázdným názvem parametru. */
    FunctionParam empty_param[] = {{"", TYPE_INT}};

    assert(semantic_declare_function(global, "testEmpty", empty_param, 1,
                                     TYPE_INT,
                                     false) == SEMANTIC_INTERNAL_ERROR);

    /* Ověří odmítnutí funkce s názvem parametru NULL. */
    FunctionParam null_param[] = {{NULL, TYPE_INT}};

    assert(semantic_declare_function(global, "testNull", null_param, 1,
                                     TYPE_INT,
                                     false) == SEMANTIC_INTERNAL_ERROR);

    /* Ověří odmítnutí dvou parametrů se stejným názvem. */
    FunctionParam duplicate_params[] = {{"a", TYPE_INT}, {"a", TYPE_DOUBLE}};

    assert(semantic_declare_function(global, "testDuplicate", duplicate_params,
                                     2, TYPE_INT,
                                     false) == SEMANTIC_REDEFINITION);

    /* Ověří správnou deklaraci funkce se dvěma platnými parametry. */
    FunctionParam valid_params[] = {{"a", TYPE_INT}, {"b", TYPE_DOUBLE}};

    assert(semantic_declare_function(global, "testValid", valid_params, 2,
                                     TYPE_INT, false) == SEMANTIC_OK);

    scope_free(global);

    printf("Vsechny edge testy funkci prosly!\n");

    return 0;
}
