#include "semantic.h"
#include <stdio.h>
#include <assert.h>

int main(void) {
    // Stejne typy
    assert(semantic_types_compatible(TYPE_INT, TYPE_INT));
    assert(semantic_types_compatible(TYPE_DOUBLE, TYPE_DOUBLE));
    assert(semantic_types_compatible(TYPE_STRING, TYPE_STRING));
    assert(semantic_types_compatible(TYPE_UNIT, TYPE_UNIT));

    // Povolena implicitni konverze Int -> Double
    assert(semantic_types_compatible(TYPE_DOUBLE, TYPE_INT));

    // Zakazana implicitni konverze Double -> Int
    assert(!semantic_types_compatible(TYPE_INT, TYPE_DOUBLE));

    // Nekompatibilni typy
    assert(!semantic_types_compatible(TYPE_INT, TYPE_STRING));
    assert(!semantic_types_compatible(TYPE_STRING, TYPE_DOUBLE));
    assert(!semantic_types_compatible(TYPE_UNIT, TYPE_INT));

    // Neznamy typ
    assert(!semantic_types_compatible(TYPE_UNKNOWN, TYPE_INT));
    assert(!semantic_types_compatible(TYPE_INT, TYPE_UNKNOWN));
    assert(!semantic_types_compatible(TYPE_UNKNOWN, TYPE_UNKNOWN));

    printf("Vsechny testy kompatibility typu prosly!\n");

    return 0;
}