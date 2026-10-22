#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    // Int funkce vraci Int
    assert(semantic_check_return(
        TYPE_INT, TYPE_INT, true
    ) == SEMANTIC_OK);

    // Povoleny prevod Int na Double
    assert(semantic_check_return(
        TYPE_DOUBLE, TYPE_INT, true
    ) == SEMANTIC_OK);

    // String neni kompatibilni s Int
    assert(semantic_check_return(
        TYPE_INT, TYPE_STRING, true
    ) == SEMANTIC_TYPE_ERROR);

    // Samostatny return ve funkci Unit
    assert(semantic_check_return(
        TYPE_UNIT, TYPE_UNIT, false
    ) == SEMANTIC_OK);

    // Samostatny return ve funkci Int
    assert(semantic_check_return(
        TYPE_INT, TYPE_UNIT, false
    ) == SEMANTIC_TYPE_ERROR);

    // Funkce s explicitnim Unit zahodi hodnotu
    assert(semantic_check_return(
        TYPE_UNIT, TYPE_INT, true
    ) == SEMANTIC_OK);

    // Neznamy navratovy typ
    assert(semantic_check_return(
        TYPE_UNKNOWN, TYPE_INT, true
    ) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy navratovych hodnot prosly!\n");

    return 0;
}