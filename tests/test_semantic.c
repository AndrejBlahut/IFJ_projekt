/*
 * Ověřuje sémantickou kontrolu kompatibility datových typů.
 * Testuje kompatibilitu shodných typů a povolený implicitní
 * převod z Int na Double.
 * Kontroluje také odmítnutí nepovolených převodů,
 * nekompatibilních a neznámých datových typů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje sémantickou kontrolu
 * kompatibility datových typů. Testuje kompatibilitu shodných typů a
 * povolený implicitní převod z Int na Double. Kontroluje také odmítnutí
 * nepovolených převodů, nekompatibilních a neznámých datových typů. Použij
 * např. semantic_types_compatible.
 */
#include "semantic.h"
#include <stdio.h>
#include <assert.h>

int main(void)
{
    /* Ověří kompatibilitu shodných datových typů. */
    assert(semantic_types_compatible(TYPE_INT, TYPE_INT));
    assert(semantic_types_compatible(TYPE_DOUBLE, TYPE_DOUBLE));
    assert(semantic_types_compatible(TYPE_STRING, TYPE_STRING));
    assert(semantic_types_compatible(TYPE_UNIT, TYPE_UNIT));

    /* Ověří povolený implicitní převod z Int na Double. */
    assert(semantic_types_compatible(TYPE_DOUBLE, TYPE_INT));

    /* Ověří odmítnutí implicitního převodu z Double na Int. */
    assert(!semantic_types_compatible(TYPE_INT, TYPE_DOUBLE));

    /* Ověří odmítnutí vzájemně nekompatibilních datových typů. */
    assert(!semantic_types_compatible(TYPE_INT, TYPE_STRING));
    assert(!semantic_types_compatible(TYPE_STRING, TYPE_DOUBLE));
    assert(!semantic_types_compatible(TYPE_UNIT, TYPE_INT));

    /* Ověří odmítnutí neznámého typu na obou stranách porovnání. */
    assert(!semantic_types_compatible(TYPE_UNKNOWN, TYPE_INT));
    assert(!semantic_types_compatible(TYPE_INT, TYPE_UNKNOWN));
    assert(!semantic_types_compatible(TYPE_UNKNOWN, TYPE_UNKNOWN));

    printf("Vsechny testy kompatibility typu prosly!\n");

    return 0;
}
