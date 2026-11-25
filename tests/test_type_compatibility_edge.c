/*
 * Ověřuje sémantickou kontrolu kompatibility datových typů.
 * Testuje přiřazení mezi typy Int a Double včetně povoleného
 * převodu Int na Double a odmítnutí opačného převodu.
 * Kontroluje také odmítnutí nepovolených, neznámých
 * a neplatných datových typů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * kompatibility datových typů. Testuje přiřazení mezi typy Int a Double
 * včetně povoleného převodu Int na Double a odmítnutí opačného převodu.
 * Kontroluje také odmítnutí nepovolených, neznámých a neplatných datových
 * typů. použij třeba semantic_types_compatible.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Ověří kompatibilitu dvou hodnot typu Int. */
    assert(semantic_types_compatible(TYPE_INT, TYPE_INT));

    /* Ověří povolený převod hodnoty Int na Double. */
    assert(semantic_types_compatible(TYPE_DOUBLE, TYPE_INT));

    /* Ověří odmítnutí převodu hodnoty Double na Int. */
    assert(!semantic_types_compatible(TYPE_INT, TYPE_DOUBLE));

    /* Ověří odmítnutí nepovoleného typu Any. */
    assert(!semantic_types_compatible(TYPE_ANY, TYPE_ANY));

    /* Ověří odmítnutí neznámého datového typu. */
    assert(!semantic_types_compatible(TYPE_UNKNOWN, TYPE_UNKNOWN));

    /* Ověří odmítnutí typu Boolean. */
    assert(!semantic_types_compatible(TYPE_BOOLEAN, TYPE_BOOLEAN));

    /* Ověří odmítnutí hodnoty mimo rozsah definovaných datových typů. */
    assert(!semantic_types_compatible((DataType)999, (DataType)999));

    printf("Vsechny edge testy kompatibility typu prosly!\n");
    return 0;
}
