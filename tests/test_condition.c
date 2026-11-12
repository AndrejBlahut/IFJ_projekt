#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(semantic_check_condition(
        TYPE_BOOLEAN, true
    ) == SEMANTIC_OK);

    assert(semantic_check_condition(
        TYPE_INT, false
    ) == SEMANTIC_TYPE_ERROR);

    assert(semantic_check_condition(
        TYPE_STRING, false
    ) == SEMANTIC_TYPE_ERROR);

    assert(semantic_check_condition(
        TYPE_BOOLEAN, false
    ) == SEMANTIC_TYPE_ERROR);

    assert(semantic_check_condition(
        TYPE_UNKNOWN, true
    ) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy podminek prosly!\n");
    return 0;
}
