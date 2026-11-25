/*
 * Ověřuje registraci a sémantickou kontrolu vestavěných funkcí.
 * Testuje správné volání funkcí print, readInt a toInt.
 * Kontroluje požadovaný počet a datové typy argumentů,
 * odmítnutí neplatných volání a správně uložený
 * návratový typ vestavěné funkce readInt.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje registraci a sémantickou
 * kontrolu vestavěných funkcí. Testuje správné volání funkcí print, readInt
 * a toInt. Kontroluje požadovaný počet a datové typy argumentů, odmítnutí
 * neplatných volání a správně uložený návratový typ vestavěné funkce
 * readInt. použij třeba scope_create, semantic_register_builtins,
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

    /* Ověří správné volání funkce print s argumentem typu String. */
    DataType print_args[] = {TYPE_STRING};

    assert(semantic_check_function_call(global, "print", print_args, 1) ==
           SEMANTIC_OK);

    /* Ověří správné volání funkce readInt bez argumentů. */
    assert(semantic_check_function_call(global, "readInt", NULL, 0) ==
           SEMANTIC_OK);

    /* Ověří odmítnutí volání readInt s nepovoleným argumentem. */
    DataType wrong_args[] = {TYPE_INT};

    assert(semantic_check_function_call(global, "readInt", wrong_args, 1) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří, že funkce toInt přijímá argument typu Double. */
    DataType double_args[] = {TYPE_DOUBLE};
    DataType string_args[] = {TYPE_STRING};

    assert(semantic_check_function_call(global, "toInt", double_args, 1) ==
           SEMANTIC_OK);

    /* Ověří odmítnutí nekompatibilního argumentu typu String. */
    assert(semantic_check_function_call(global, "toInt", string_args, 1) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří správné uložení návratového typu Int u funkce readInt. */
    AVLNode *found = scope_search(global, "readInt");

    assert(found != NULL);
    assert(found->symbol.return_type == TYPE_INT);

    scope_free(global);

    printf("Vsechny testy vestavenych funkci prosly!\n");

    return 0;
}
