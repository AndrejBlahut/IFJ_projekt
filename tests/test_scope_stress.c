#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    Scope *inner = scope_create(global);
    assert(inner != NULL);

    Scope *deep = scope_create(inner);
    assert(deep != NULL);

    Symbol global_var = {
        .kind = SYMBOL_VARIABLE,
        .type = TYPE_INT,
        .is_mutable = true
    };

    Symbol inner_var = {
        .kind = SYMBOL_VARIABLE,
        .type = TYPE_STRING,
        .is_mutable = false
    };

    // Globalni promenna
    assert(scope_insert(global, "x", &global_var)
           == SYMTABLE_OK);

    // Stineni promenne ve vnitrnim scope
    assert(scope_insert(inner, "x", &inner_var)
           == SYMTABLE_OK);

    // Kontrola vyhledavani
    assert(scope_search(global, "x")->symbol.type
           == TYPE_INT);

    assert(scope_search(inner, "x")->symbol.type
           == TYPE_STRING);

    assert(scope_search(deep, "x")->symbol.type
           == TYPE_STRING);

    // Vnitrni x je val, nelze do nej priradit
    assert(semantic_check_assignment(
        deep, "x", TYPE_STRING
    ) == SEMANTIC_IMMUTABLE);

    // Globalni x je var, lze do nej priradit
    assert(semantic_check_assignment(
        global, "x", TYPE_INT
    ) == SEMANTIC_OK);

    // Duplicita ve stejnem scope
    assert(scope_insert(inner, "x", &inner_var)
           == SYMTABLE_DUPLICATE);

    // Uvolnujeme od nejhlubsiho scope
    scope_free(deep);
    scope_free(inner);
    scope_free(global);

    printf("Vsechny testy scope prosly!\n");
    return 0;
}