/*
 * Ověřuje krajní případy volání vestavěných funkcí.
 * Testuje správné předávání argumentů funkcím print a toStr.
 * Kontroluje odmítnutí neznámých a nepovolených datových typů,
 * nesprávného počtu argumentů, nedefinovaných funkcí
 * a neplatného seznamu argumentů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje krajní případy volání
 * vestavěných funkcí. Testuje správné předávání argumentů funkcím print a
 * toStr. Kontroluje odmítnutí neznámých a nepovolených datových typů,
 * nesprávného počtu argumentů, nedefinovaných funkcí a neplatného seznamu
 * argumentů. použij třeba scope_create, semantic_register_builtins,
 * semantic_check_function_call.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    /* Zaregistruje vestavěné funkce do globálního rozsahu platnosti. */
    assert(semantic_register_builtins(global) == SEMANTIC_OK);

    DataType valid_int[] = {TYPE_INT};
    DataType valid_string[] = {TYPE_STRING};
    DataType invalid_unknown[] = {TYPE_UNKNOWN};
    DataType invalid_any[] = {TYPE_ANY};
    DataType invalid_boolean[] = {TYPE_BOOLEAN};

    /* Ověří správné volání funkce print s argumentem typu Int. */
    assert(semantic_check_function_call(global, "print", valid_int, 1) ==
           SEMANTIC_OK);

    /* Ověří správné volání funkce toStr s argumentem typu String. */
    assert(semantic_check_function_call(global, "toStr", valid_string, 1) ==
           SEMANTIC_OK);

    /* Ověří odmítnutí argumentu s neznámým datovým typem. */
    assert(semantic_check_function_call(global, "print", invalid_unknown, 1) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří odmítnutí TYPE_ANY jako nekonkrétního typu výrazu. */
    assert(semantic_check_function_call(global, "print", invalid_any, 1) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří odmítnutí typu Boolean jako argumentu typu Any. */
    assert(semantic_check_function_call(global, "print", invalid_boolean, 1) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří odmítnutí volání print bez požadovaného argumentu. */
    assert(semantic_check_function_call(global, "print", NULL, 0) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří chybu při volání nedefinované funkce. */
    assert(semantic_check_function_call(global, "neexistuje", NULL, 0) ==
           SEMANTIC_UNDEFINED);

    /* Ověří odmítnutí seznamu NULL při nenulovém počtu argumentů. */
    assert(semantic_check_function_call(global, "print", NULL, 1) ==
           SEMANTIC_INTERNAL_ERROR);

    scope_free(global);

    printf("Vsechny edge testy vestavenych funkci prosly!\n");

    return 0;
}
