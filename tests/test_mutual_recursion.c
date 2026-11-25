/*
 * Ověřuje sémantickou kontrolu vzájemně rekurzivních funkcí.
 * Testuje registraci dvou funkcí, které se mohou navzájem volat,
 * a správnou kontrolu jejich argumentů a návratových typů.
 * Kontroluje také požadavek na explicitní návratový typ
 * při použití rekurzivního volání.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * vzájemně rekurzivních funkcí. Testuje registraci dvou funkcí, které se
 * mohou navzájem volat, a správnou kontrolu jejich argumentů a návratových
 * typů. Kontroluje také požadavek na explicitní návratový typ při použití
 * rekurzivního volání. použij třeba scope_create, semantic_declare_function,
 * semantic_check_function_call.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    FunctionParam params[] = {{"n", TYPE_INT}};

    /* První fáze: zaregistruje obě funkce do globálního rozsahu. */
    assert(semantic_declare_function(global, "suda", params, 1, TYPE_INT,
                                     false) == SEMANTIC_OK);

    assert(semantic_declare_function(global, "licha", params, 1, TYPE_INT,
                                     false) == SEMANTIC_OK);

    /* Druhá fáze: ověří platnost vzájemných volání s argumentem Int. */
    DataType args[] = {TYPE_INT};

    assert(semantic_check_function_call(global, "licha", args, 1) ==
           SEMANTIC_OK);

    assert(semantic_check_function_call(global, "suda", args, 1) ==
           SEMANTIC_OK);

    /* Ověří správné získání návratového typu Int u obou funkcí. */
    DataType result = TYPE_UNKNOWN;

    assert(semantic_get_function_return_type(global, "suda", &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_INT);

    assert(semantic_get_function_return_type(global, "licha", &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_INT);

    /* Ověří požadavek na explicitní návratový typ při rekurzi. */
    assert(semantic_check_function_return_requirement(true, false, true) ==
           SEMANTIC_OK);

    assert(semantic_check_function_return_requirement(false, false, true) ==
           SEMANTIC_TYPE_ERROR);

    scope_free(global);

    printf("Test vzajemne rekurze prosel!\n");

    return 0;
}
