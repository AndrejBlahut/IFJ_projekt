#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    Symbol variable = {
        .kind = SYMBOL_VARIABLE,
        .type = TYPE_INT,
        .is_mutable = true
    };

    Symbol constant = {
        .kind = SYMBOL_VARIABLE,
        .type = TYPE_STRING,
        .is_mutable = false
    };

    assert(scope_insert(scope, "pocet", &variable)
           == SYMTABLE_OK);

    assert(scope_insert(scope, "jmeno", &constant)
           == SYMTABLE_OK);

    // Spravne prirazeni do var
    assert(semantic_check_assignment(
        scope, "pocet", TYPE_INT) == SEMANTIC_OK);

    // Nekompatibilni typ
    assert(semantic_check_assignment(
        scope, "pocet", TYPE_STRING) == SEMANTIC_TYPE_ERROR);

    // Zakazane prirazeni do val
    assert(semantic_check_assignment(
        scope, "jmeno", TYPE_STRING) == SEMANTIC_IMMUTABLE);

    // Nedefinovana promenna
    assert(semantic_check_assignment(
        scope, "neexistuje", TYPE_INT) == SEMANTIC_UNDEFINED);

    scope_free(scope);

    printf("Vsechny testy prirazeni prosly!\n");
    return 0;
}