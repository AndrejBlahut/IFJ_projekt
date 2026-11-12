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

    assert(semantic_register_parameters(
        function_scope, params, 2
    ) == SEMANTIC_OK);

    // Parametry jsou dostupne v tele funkce.
    AVLNode *a = scope_search(function_scope, "a");
    AVLNode *b = scope_search(function_scope, "b");

    assert(a != NULL);
    assert(b != NULL);

    assert(a->symbol.type == TYPE_INT);
    assert(b->symbol.type == TYPE_DOUBLE);

    // Parametry jsou nemodifikovatelne.
    assert(!a->symbol.is_mutable);
    assert(!b->symbol.is_mutable);

    // Prirazeni do parametru je chyba 7.
    assert(semantic_check_assignment(
        function_scope, "a", TYPE_INT
    ) == SEMANTIC_IMMUTABLE);

    // Opakovany parametr ve stejnem scope.
    assert(semantic_register_parameters(
        function_scope, params, 2
    ) == SEMANTIC_REDEFINITION);

    // Parametry neexistuji v globalnim scope.
    assert(scope_search(global, "a") == NULL);

    scope_free(function_scope);
    scope_free(global);

    printf("Vsechny testy parametru prosly!\n");

    return 0;
}
