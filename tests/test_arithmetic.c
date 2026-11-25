/*
 * Ověřuje sémantickou kontrolu aritmetických operací.
 * Testuje sčítání, odčítání, násobení a dělení různých datových typů.
 * Kontroluje správné určení výsledného typu, implicitní převod
 * Int na Double, spojování řetězců a odmítnutí
 * nekompatibilních kombinací operandů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * aritmetických operací. Testuje sčítání, odčítání, násobení a dělení
 * různých datových typů. Kontroluje správné určení výsledného typu,
 * implicitní převod Int na Double, spojování řetězců a odmítnutí
 * nekompatibilních kombinací operandů. použij třeba
 * semantic_check_arithmetic.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result = TYPE_UNKNOWN;

    /* Ověří sčítání dvou hodnot Int s výsledným typem Int. */
    assert(semantic_check_arithmetic(OP_ADD, TYPE_INT, TYPE_INT, &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_INT);

    /* Ověří sčítání Int a Double s výsledným typem Double. */
    assert(semantic_check_arithmetic(OP_ADD, TYPE_INT, TYPE_DOUBLE, &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_DOUBLE);

    /* Ověří povolené spojování dvou řetězců typu String. */
    assert(semantic_check_arithmetic(OP_ADD, TYPE_STRING, TYPE_STRING,
                                     &result) == SEMANTIC_OK);
    assert(result == TYPE_STRING);

    /* Ověří celočíselné dělení dvou hodnot Int. */
    assert(semantic_check_arithmetic(OP_DIV, TYPE_INT, TYPE_INT, &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_INT);

    /* Ověří odmítnutí odčítání dvou řetězců typu String. */
    assert(semantic_check_arithmetic(OP_SUB, TYPE_STRING, TYPE_STRING,
                                     &result) == SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí násobení nekompatibilních typů Int a String. */
    assert(semantic_check_arithmetic(OP_MUL, TYPE_INT, TYPE_STRING, &result) ==
           SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy aritmetiky prosly!\n");
    return 0;
}
