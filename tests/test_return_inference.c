/*
 * Ověřuje postupné odvozování návratového typu funkce.
 * Testuje deklaraci funkce bez explicitního návratového typu
 * a následné nastavení typu podle výsledku jejího těla.
 * Kontroluje také odmítnutí změny již určeného typu,
 * neexistující funkce a neplatného odvozeného typu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje postupné odvozování
 * návratového typu funkce. Testuje deklaraci funkce bez explicitního
 * návratového typu a následné nastavení typu podle výsledku jejího těla.
 * Kontroluje také odmítnutí změny již určeného typu, neexistující funkce a
 * neplatného odvozeného typu. použij třeba scope_create,
 * semantic_declare_function, scope_search.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    /* Deklaruje funkci soucet bez explicitního návratového typu. */
    assert(semantic_declare_function(global, "soucet", NULL, 0, TYPE_UNKNOWN,
                                     false) == SEMANTIC_OK);

    AVLNode *node = scope_search(global, "soucet");
    assert(node != NULL);
    assert(!node->symbol.has_explicit_return_type);

    DataType result = TYPE_UNKNOWN;

    /* Ověří, že návratový typ zatím není známý. */
    assert(semantic_get_function_return_type(global, "soucet", &result) ==
           SEMANTIC_PENDING_TYPE);

    /* Simuluje odvození návratového typu Int z těla funkce. */
    assert(semantic_set_function_return_type(global, "soucet", TYPE_INT) ==
           SEMANTIC_OK);

    assert(node->symbol.return_type == TYPE_INT);
    assert(!node->symbol.has_explicit_return_type);

    /* Ověří, že lze nyní získat správně odvozený typ Int. */
    assert(semantic_get_function_return_type(global, "soucet", &result) ==
           SEMANTIC_OK);

    assert(result == TYPE_INT);

    /* Ověří odmítnutí změny již odvozeného návratového typu. */
    assert(semantic_set_function_return_type(global, "soucet", TYPE_STRING) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří chybu při nastavování typu neexistující funkce. */
    assert(semantic_set_function_return_type(global, "neexistuje", TYPE_INT) ==
           SEMANTIC_UNDEFINED);

    /* Ověří odmítnutí neplatného odvozeného typu Unknown. */
    assert(semantic_set_function_return_type(global, "soucet", TYPE_UNKNOWN) ==
           SEMANTIC_TYPE_ERROR);

    scope_free(global);

    printf("Vsechny testy odvozovani navratovych typu prosly!\n");

    return 0;
}
