/*
 * Ověřuje sémantickou kontrolu dopředného volání funkcí.
 * Testuje dvouprůchodové zpracování programu, při kterém
 * se nejprve zaregistrují funkce a následně kontrolují jejich volání.
 * Kontroluje správné argumenty, návratové typy, platnost vstupní
 * funkce a odmítnutí chybných nebo nedefinovaných volání.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * dopředného volání funkcí. Testuje dvouprůchodové zpracování programu, při
 * kterém se nejprve zaregistrují funkce a následně kontrolují jejich volání.
 * Kontroluje správné argumenty, návratové typy, platnost vstupní funkce a
 * odmítnutí chybných nebo nedefinovaných volání. použij třeba scope_create,
 * semantic_declare_function, semantic_check_main.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    /*
     * Simuluje první průchod programem.
     * Nejprve zaregistruje funkce před kontrolou jejich těl.
     */
    FunctionParam params[] = {{"a", TYPE_INT}, {"b", TYPE_INT}};

    assert(semantic_declare_function(global, "soucet", params, 2, TYPE_INT,
                                     false) == SEMANTIC_OK);

    assert(semantic_declare_function(global, "run", NULL, 0, TYPE_UNIT, true) ==
           SEMANTIC_OK);

    /* Ověří správnou registraci vstupní funkce programu. */
    assert(semantic_check_main(global) == SEMANTIC_OK);

    /*
     * Simuluje druhý průchod programem.
     * Ověří volání dříve zaregistrované funkce soucet
     * se dvěma argumenty typu Int.
     */
    DataType arguments[] = {TYPE_INT, TYPE_INT};

    assert(semantic_check_function_call(global, "soucet", arguments, 2) ==
           SEMANTIC_OK);

    /* Ověří správné získání návratového typu volané funkce. */
    DataType return_type = TYPE_UNKNOWN;

    assert(semantic_get_function_return_type(global, "soucet", &return_type) ==
           SEMANTIC_OK);

    assert(return_type == TYPE_INT);

    /* Ověří odmítnutí volání s nedostatečným počtem argumentů. */
    assert(semantic_check_function_call(global, "soucet", arguments, 1) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří odmítnutí volání s nekompatibilním typem argumentu. */
    DataType wrong_arguments[] = {TYPE_STRING, TYPE_INT};

    assert(semantic_check_function_call(global, "soucet", wrong_arguments, 2) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří chybu při volání nedefinované funkce. */
    assert(semantic_check_function_call(global, "neexistuje", NULL, 0) ==
           SEMANTIC_UNDEFINED);

    scope_free(global);

    printf("Test dopredneho volani funkci prosel!\n");

    return 0;
}
