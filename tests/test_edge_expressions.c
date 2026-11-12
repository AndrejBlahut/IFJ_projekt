#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result;

    // 1. Neplatny aritmeticky operator
    result = TYPE_INT;
    assert(semantic_check_arithmetic(
        (ArithmeticOp)999,
        TYPE_INT,
        TYPE_INT,
        &result
    ) == SEMANTIC_INTERNAL_ERROR);

    assert(result == TYPE_UNKNOWN);

    // 2. Neplatny relacni operator
    result = TYPE_INT;
    assert(semantic_check_relational(
        (RelationalOp)999,
        TYPE_INT,
        TYPE_INT,
        &result
    ) == SEMANTIC_INTERNAL_ERROR);

    assert(result == TYPE_UNKNOWN);

    // 3. NULL misto ukazatele na vysledek
    assert(semantic_check_arithmetic(
        OP_ADD,
        TYPE_INT,
        TYPE_INT,
        NULL
    ) == SEMANTIC_INTERNAL_ERROR);

    assert(semantic_check_relational(
        OP_EQ,
        TYPE_INT,
        TYPE_INT,
        NULL
    ) == SEMANTIC_INTERNAL_ERROR);

    // 4. Neplatna kombinace Int + String
    result = TYPE_DOUBLE;
    assert(semantic_check_arithmetic(
        OP_ADD,
        TYPE_INT,
        TYPE_STRING,
        &result
    ) == SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    // 5. Nepovolene typy ve vyrazech
    result = TYPE_INT;
    assert(semantic_check_arithmetic(
        OP_MUL,
        TYPE_UNIT,
        TYPE_INT,
        &result
    ) == SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    // 6. Neplatne porovnani String < Int
    result = TYPE_STRING;
    assert(semantic_check_relational(
        OP_LT,
        TYPE_STRING,
        TYPE_INT,
        &result
    ) == SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    // 7. Nezname typy
    result = TYPE_INT;
    assert(semantic_check_relational(
        OP_EQ,
        TYPE_UNKNOWN,
        TYPE_UNKNOWN,
        &result
    ) == SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    // 8. Spravna aritmetika
    assert(semantic_check_arithmetic(
        OP_ADD,
        TYPE_INT,
        TYPE_DOUBLE,
        &result
    ) == SEMANTIC_OK);

    assert(result == TYPE_DOUBLE);

    // 9. Spravne porovnani
    assert(semantic_check_relational(
        OP_LT,
        TYPE_INT,
        TYPE_DOUBLE,
        &result
    ) == SEMANTIC_OK);

    assert(result == TYPE_BOOLEAN);

    printf("Vsechny edge testy vyrazu prosly!\n");

    return 0;
}
