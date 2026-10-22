#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    // Program zatim nema @main
    assert(semantic_check_main(global)
           == SEMANTIC_UNDEFINED);

    // Prvni vstupni funkce
    assert(semantic_declare_function(
        global, "start", NULL, 0,
        TYPE_UNIT, true
    ) == SEMANTIC_OK);

    assert(semantic_check_main(global)
           == SEMANTIC_OK);

    // Druha vstupni funkce
    assert(semantic_declare_function(
        global, "druhyStart", NULL, 0,
        TYPE_UNIT, true
    ) == SEMANTIC_OK);

    assert(semantic_check_main(global)
           == SEMANTIC_REDEFINITION);

    scope_free(global);

    printf("Vsechny testy @main prosly!\n");
    return 0;
}