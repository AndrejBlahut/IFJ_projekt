#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    DataType result = TYPE_UNKNOWN;

    assert(semantic_check_arithmetic(
        OP_ADD, TYPE_INT, TYPE_INT, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_INT);

    assert(semantic_check_arithmetic(
        OP_ADD, TYPE_INT, TYPE_DOUBLE, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_DOUBLE);

    assert(semantic_check_arithmetic(
        OP_ADD, TYPE_STRING, TYPE_STRING, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_STRING);

    assert(semantic_check_arithmetic(
        OP_DIV, TYPE_INT, TYPE_INT, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_INT);

    assert(semantic_check_arithmetic(
        OP_SUB, TYPE_STRING, TYPE_STRING, &result
    ) == SEMANTIC_TYPE_ERROR);

    assert(semantic_check_arithmetic(
        OP_MUL, TYPE_INT, TYPE_STRING, &result
    ) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy aritmetiky prosly!\n");
    return 0;
}