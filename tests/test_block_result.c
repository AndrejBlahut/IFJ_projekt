#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result = TYPE_UNKNOWN;

    // Blok koncici vyrazem Int.
    assert(semantic_get_block_result_type(
        BLOCK_LAST_EXPRESSION, TYPE_INT, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_INT);

    // Blok koncici volanim funkce vracejici String.
    assert(semantic_get_block_result_type(
        BLOCK_LAST_FUNCTION_CALL, TYPE_STRING, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_STRING);

    // Blok koncici deklaraci.
    assert(semantic_get_block_result_type(
        BLOCK_LAST_DECLARATION, TYPE_INT, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_UNIT);

    // Blok koncici prirazenim.
    assert(semantic_get_block_result_type(
        BLOCK_LAST_ASSIGNMENT, TYPE_INT, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_UNIT);

    // Blok koncici cyklem while.
    assert(semantic_get_block_result_type(
        BLOCK_LAST_WHILE, TYPE_UNKNOWN, &result
    ) == SEMANTIC_OK);
    assert(result == TYPE_UNIT);

    // Neznamy typ vyrazu.
    assert(semantic_get_block_result_type(
        BLOCK_LAST_EXPRESSION, TYPE_UNKNOWN, &result
    ) == SEMANTIC_TYPE_ERROR);
    assert(result == TYPE_UNKNOWN);

    // Neplatny druh prikazu.
    assert(semantic_get_block_result_type(
        (BlockLastStatement)999, TYPE_INT, &result
    ) == SEMANTIC_INTERNAL_ERROR);

    // Neplatny vystupni ukazatel.
    assert(semantic_get_block_result_type(
        BLOCK_LAST_EXPRESSION, TYPE_INT, NULL
    ) == SEMANTIC_INTERNAL_ERROR);

    printf("Vsechny testy vysledneho typu bloku prosly!\n");

    return 0;
}
