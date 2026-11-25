/*
 * Ověřuje správnou registraci parametrů funkcí do lokálního rozsahu platnosti.
 * Testuje jejich dostupnost, datové typy a neměnnost.
 * Kontroluje odmítnutí duplicitních názvů, neplatných typů
 * a chybných vstupních údajů při registraci parametrů.
 * Ověřuje také, že při chybě nedojde k částečné registraci parametrů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje správnou registraci
 * parametrů funkcí do lokálního rozsahu platnosti. Testuje jejich
 * dostupnost, datové typy a neměnnost. Kontroluje odmítnutí duplicitních
 * názvů, neplatných typů a chybných vstupních údajů při registraci
 * parametrů. Ověřuje také, že při chybě nedojde k částečné registraci
 * parametrů. použij třeba scope_create, semantic_register_parameters,
 * scope_search.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    Scope *function_scope = scope_create(global);
    assert(function_scope != NULL);

    FunctionParam params[] = {{"a", TYPE_INT}, {"b", TYPE_DOUBLE}};

    /* 1. Ověří správnou registraci parametrů funkce. */
    assert(semantic_register_parameters(function_scope, params, 2) ==
           SEMANTIC_OK);

    /* 2. Ověří dostupnost parametrů a jejich datové typy v těle funkce. */
    AVLNode *a = scope_search(function_scope, "a");
    AVLNode *b = scope_search(function_scope, "b");

    assert(a != NULL);
    assert(b != NULL);

    assert(a->symbol.kind == SYMBOL_VARIABLE);
    assert(b->symbol.kind == SYMBOL_VARIABLE);

    assert(a->symbol.type == TYPE_INT);
    assert(b->symbol.type == TYPE_DOUBLE);

    /* 3. Ověří, že parametry funkce jsou neměnné. */
    assert(!a->symbol.is_mutable);
    assert(!b->symbol.is_mutable);

    /* 4. Ověří odmítnutí přiřazení do neměnných parametrů. */
    assert(semantic_check_assignment(function_scope, "a", TYPE_INT) ==
           SEMANTIC_IMMUTABLE);

    assert(semantic_check_assignment(function_scope, "b", TYPE_DOUBLE) ==
           SEMANTIC_IMMUTABLE);

    /* 5. Ověří odmítnutí opakované registrace ve stejném rozsahu. */
    assert(semantic_register_parameters(function_scope, params, 2) ==
           SEMANTIC_REDEFINITION);

    /* 6. Ověří, že parametry nejsou dostupné v globálním rozsahu. */
    assert(scope_search(global, "a") == NULL);
    assert(scope_search(global, "b") == NULL);

    /* 7. Ověří odmítnutí duplicitních názvů při první registraci. */
    Scope *invalid_scope = scope_create(global);
    assert(invalid_scope != NULL);

    FunctionParam duplicate_params[] = {{"x", TYPE_INT}, {"x", TYPE_DOUBLE}};

    assert(semantic_register_parameters(invalid_scope, duplicate_params, 2) ==
           SEMANTIC_REDEFINITION);

    /* Při chybě nesmí být vložen ani první parametr. */
    assert(scope_search(invalid_scope, "x") == NULL);

    scope_free(invalid_scope);

    /* 8. Ověří odmítnutí parametru s neplatným datovým typem. */
    Scope *type_scope = scope_create(global);
    assert(type_scope != NULL);

    FunctionParam invalid_type_params[] = {{"x", TYPE_INT},
                                           {"y", TYPE_UNKNOWN}};

    assert(semantic_register_parameters(type_scope, invalid_type_params, 2) ==
           SEMANTIC_TYPE_ERROR);

    /* Při chybě nesmí být zaregistrován žádný parametr. */
    assert(scope_search(type_scope, "x") == NULL);
    assert(scope_search(type_scope, "y") == NULL);

    scope_free(type_scope);

    /* 9. Ověří odmítnutí parametru s prázdným názvem. */
    Scope *empty_scope = scope_create(global);
    assert(empty_scope != NULL);

    FunctionParam empty_params[] = {{"", TYPE_INT}};

    assert(semantic_register_parameters(empty_scope, empty_params, 1) ==
           SEMANTIC_INTERNAL_ERROR);

    scope_free(empty_scope);

    /* 10. Ověří odmítnutí parametru s názvem NULL. */
    Scope *null_scope = scope_create(global);
    assert(null_scope != NULL);

    FunctionParam null_params[] = {{NULL, TYPE_INT}};

    assert(semantic_register_parameters(null_scope, null_params, 1) ==
           SEMANTIC_INTERNAL_ERROR);

    scope_free(null_scope);

    /* 11. Ověří správné zpracování prázdného seznamu parametrů. */
    Scope *empty_list_scope = scope_create(global);
    assert(empty_list_scope != NULL);

    assert(semantic_register_parameters(empty_list_scope, NULL, 0) ==
           SEMANTIC_OK);

    scope_free(empty_list_scope);

    /* 12. Ověří odmítnutí seznamu NULL při nenulovém počtu parametrů. */
    assert(semantic_register_parameters(function_scope, NULL, 2) ==
           SEMANTIC_INTERNAL_ERROR);

    /* Uvolní vytvořené rozsahy platnosti. */
    scope_free(function_scope);
    scope_free(global);

    printf("Vsechny testy parametru prosly!\n");

    return 0;
}
