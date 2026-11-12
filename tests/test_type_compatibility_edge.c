#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(semantic_types_compatible(
        TYPE_INT, TYPE_INT
    ));

    assert(semantic_types_compatible(
        TYPE_DOUBLE, TYPE_INT
    ));

    assert(!semantic_types_compatible(
        TYPE_INT, TYPE_DOUBLE
    ));

    assert(!semantic_types_compatible(
        TYPE_ANY, TYPE_ANY
    ));

    assert(!semantic_types_compatible(
        TYPE_UNKNOWN, TYPE_UNKNOWN
    ));

    assert(!semantic_types_compatible(
        TYPE_BOOLEAN, TYPE_BOOLEAN
    ));

    assert(!semantic_types_compatible(
        (DataType)999, (DataType)999
    ));

    printf("Vsechny edge testy kompatibility typu prosly!\n");
    return 0;
}
