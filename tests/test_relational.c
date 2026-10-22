#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    DataType result = TYPE_UNKNOWN;

    // Int < Double
    assert(semantic_check_relational(
        OP_LT, TYPE_INT, TYPE_DOUBLE, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_BOOLEAN);

    // String >= String
    assert(semantic_check_relational(
        OP_GE, TYPE_STRING, TYPE_STRING, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_BOOLEAN);

    // Int == Double
    assert(semantic_check_relational(
        OP_EQ, TYPE_INT, TYPE_DOUBLE, &result
    ) == SEMANTIC_OK);

    // String != String
    assert(semantic_check_relational(
        OP_NE, TYPE_STRING, TYPE_STRING, &result
    ) == SEMANTIC_OK);

    // Int < String - chyba 6
    assert(semantic_check_relational(
        OP_LT, TYPE_INT, TYPE_STRING, &result
    ) == SEMANTIC_TYPE_ERROR);

    // String == Int - chyba 6
    assert(semantic_check_relational(
        OP_EQ, TYPE_STRING, TYPE_INT, &result
    ) == SEMANTIC_TYPE_ERROR);

    // Neznamy typ
    assert(semantic_check_relational(
        OP_EQ, TYPE_UNKNOWN, TYPE_UNKNOWN, &result
    ) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy relacnich operatoru prosly!\n");

    return 0;
}