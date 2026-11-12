#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result = TYPE_UNKNOWN;

    // Unarni minus nad Int.
    assert(semantic_check_unary(
        OP_UNARY_MINUS, TYPE_INT, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_INT);

    // Unarni minus nad Double.
    assert(semantic_check_unary(
        OP_UNARY_MINUS, TYPE_DOUBLE, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_DOUBLE);

    // Unarni minus nad String.
    assert(semantic_check_unary(
        OP_UNARY_MINUS, TYPE_STRING, &result
    ) == SEMANTIC_TYPE_ERROR);
    assert(result == TYPE_UNKNOWN);

    // Unarni minus nad Unit.
    assert(semantic_check_unary(
        OP_UNARY_MINUS, TYPE_UNIT, &result
    ) == SEMANTIC_TYPE_ERROR);

    // Neplatny operator.
    assert(semantic_check_unary(
        (UnaryOp)999, TYPE_INT, &result
    ) == SEMANTIC_INTERNAL_ERROR);

    // Neplatny vystupni ukazatel.
    assert(semantic_check_unary(
        OP_UNARY_MINUS, TYPE_INT, NULL
    ) == SEMANTIC_INTERNAL_ERROR);

    printf("Vsechny testy unarnich operatoru prosly!\n");

    return 0;
}
