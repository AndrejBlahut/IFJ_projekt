#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    Scope *function_scope = scope_create(global);
    assert(function_scope != NULL);

    FunctionParam params[] = {
        {"a", TYPE_INT},
        {"b", TYPE_DOUBLE}
    };

    // 1. Spravna registrace parametru.
    assert(semantic_register_parameters(
        function_scope, params, 2
    ) == SEMANTIC_OK);

    // 2. Parametry jsou dostupne v tele funkce.
    AVLNode *a = scope_search(function_scope, "a");
    AVLNode *b = scope_search(function_scope, "b");

    assert(a != NULL);
    assert(b != NULL);

    assert(a->symbol.kind == SYMBOL_VARIABLE);
    assert(b->symbol.kind == SYMBOL_VARIABLE);

    assert(a->symbol.type == TYPE_INT);
    assert(b->symbol.type == TYPE_DOUBLE);

    // 3. Parametry jsou nemodifikovatelne.
    assert(!a->symbol.is_mutable);
    assert(!b->symbol.is_mutable);

    // 4. Prirazeni do parametru je chyba 7.
    assert(semantic_check_assignment(
        function_scope, "a", TYPE_INT
    ) == SEMANTIC_IMMUTABLE);

    assert(semantic_check_assignment(
        function_scope, "b", TYPE_DOUBLE
    ) == SEMANTIC_IMMUTABLE);

    // 5. Opakovane vlozeni do stejneho scope.
    assert(semantic_register_parameters(
        function_scope, params, 2
    ) == SEMANTIC_REDEFINITION);

    // 6. Parametry nejsou v globalnim scope.
    assert(scope_search(global, "a") == NULL);
    assert(scope_search(global, "b") == NULL);

    // 7. Duplicitni nazvy pri prvni registraci.
    Scope *invalid_scope = scope_create(global);
    assert(invalid_scope != NULL);

    FunctionParam duplicate_params[] = {
        {"x", TYPE_INT},
        {"x", TYPE_DOUBLE}
    };

    assert(semantic_register_parameters(
        invalid_scope, duplicate_params, 2
    ) == SEMANTIC_REDEFINITION);

    // Pri chybe se nesmi vlozit ani prvni parametr.
    assert(scope_search(invalid_scope, "x") == NULL);

    scope_free(invalid_scope);

    // 8. Neplatny datovy typ parametru.
    Scope *type_scope = scope_create(global);
    assert(type_scope != NULL);

    FunctionParam invalid_type_params[] = {
        {"x", TYPE_INT},
        {"y", TYPE_UNKNOWN}
    };

    assert(semantic_register_parameters(
        type_scope, invalid_type_params, 2
    ) == SEMANTIC_TYPE_ERROR);

    // Pri chybe se nesmi vlozit zadny parametr.
    assert(scope_search(type_scope, "x") == NULL);
    assert(scope_search(type_scope, "y") == NULL);

    scope_free(type_scope);

    // 9. Prazdny nazev parametru.
    Scope *empty_scope = scope_create(global);
    assert(empty_scope != NULL);

    FunctionParam empty_params[] = {
        {"", TYPE_INT}
    };

    assert(semantic_register_parameters(
        empty_scope, empty_params, 1
    ) == SEMANTIC_INTERNAL_ERROR);

    scope_free(empty_scope);

    // 10. NULL nazev parametru.
    Scope *null_scope = scope_create(global);
    assert(null_scope != NULL);

    FunctionParam null_params[] = {
        {NULL, TYPE_INT}
    };

    assert(semantic_register_parameters(
        null_scope, null_params, 1
    ) == SEMANTIC_INTERNAL_ERROR);

    scope_free(null_scope);

    // 11. Prazdny seznam parametru.
    Scope *empty_list_scope = scope_create(global);
    assert(empty_list_scope != NULL);

    assert(semantic_register_parameters(
        empty_list_scope, NULL, 0
    ) == SEMANTIC_OK);

    scope_free(empty_list_scope);

    // 12. NULL seznam pri nenulovem poctu.
    assert(semantic_register_parameters(
        function_scope, NULL, 2
    ) == SEMANTIC_INTERNAL_ERROR);

    // Uvolneni pameti.
    scope_free(function_scope);
    scope_free(global);

    printf("Vsechny testy parametru prosly!\n");

    return 0;
}
