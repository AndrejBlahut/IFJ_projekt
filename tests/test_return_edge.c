#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    // Platny navrat Int.
    assert(semantic_check_return(
        TYPE_INT, TYPE_INT, true
    ) == SEMANTIC_OK);

    // Implicitni konverze Int na Double.
    assert(semantic_check_return(
        TYPE_DOUBLE, TYPE_INT, true
    ) == SEMANTIC_OK);

    // Nespravny navratovy typ.
    assert(semantic_check_return(
        TYPE_INT, TYPE_STRING, true
    ) == SEMANTIC_TYPE_ERROR);

    // Neznamy typ vracene hodnoty.
    assert(semantic_check_return(
        TYPE_UNIT, TYPE_UNKNOWN, true
    ) == SEMANTIC_TYPE_ERROR);

    // TYPE_ANY neni konkretni typ vyrazu.
    assert(semantic_check_return(
        TYPE_UNIT, TYPE_ANY, true
    ) == SEMANTIC_TYPE_ERROR);

    // Neznamy navratovy typ funkce.
    assert(semantic_check_return(
        TYPE_UNKNOWN, TYPE_INT, true
    ) == SEMANTIC_TYPE_ERROR);

    // Samostatny return ve funkci Unit.
    assert(semantic_check_return(
        TYPE_UNIT, TYPE_UNKNOWN, false
    ) == SEMANTIC_OK);

    // Samostatny return ve funkci Int.
    assert(semantic_check_return(
        TYPE_INT, TYPE_UNKNOWN, false
    ) == SEMANTIC_TYPE_ERROR);

    // Boolean neni povoleny navratovy datovy typ.
    assert(semantic_check_return(
        TYPE_UNIT, TYPE_BOOLEAN, true
    ) == SEMANTIC_TYPE_ERROR);

    // Neplatna hodnota enumu.
    assert(semantic_check_return(
        TYPE_UNIT, (DataType)999, true
    ) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny krajni testy return prosly!\n");

    return 0;
}
