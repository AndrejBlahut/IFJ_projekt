#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    // Spravna deklarace
    assert(semantic_declare_variable(
        scope, "pocet", TYPE_INT, TYPE_INT, true
    ) == SEMANTIC_OK);

    // Duplicitni deklarace
    assert(semantic_declare_variable(
        scope, "pocet", TYPE_INT, TYPE_INT, false
    ) == SEMANTIC_REDEFINITION);

    // Odvozeni typu
    assert(semantic_declare_variable(
        scope, "jmeno", TYPE_UNKNOWN, TYPE_STRING, false
    ) == SEMANTIC_OK);

    // Povoleny prevod Int na Double
    assert(semantic_declare_variable(
        scope, "cislo", TYPE_DOUBLE, TYPE_INT, true
    ) == SEMANTIC_OK);

    // Nekompatibilni typ
    assert(semantic_declare_variable(
        scope, "chyba", TYPE_INT, TYPE_STRING, true
    ) == SEMANTIC_TYPE_ERROR);

    // Kontrola odvozeneho typu
    AVLNode *found = scope_search(scope, "jmeno");

    assert(found != NULL);
    assert(found->symbol.type == TYPE_STRING);

    scope_free(scope);

    printf("Vsechny testy deklaraci prosly!\n");
    return 0;
}