/*
 * Ověřuje sémantickou kontrolu relačních a porovnávacích operátorů.
 * Testuje porovnávání číselných a řetězcových datových typů.
 * Kontroluje správné určení výsledného typu Boolean
 * a odmítnutí nekompatibilních nebo neznámých operandů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * relačních a porovnávacích operátorů. Testuje porovnávání číselných a
 * řetězcových datových typů. Kontroluje správné určení výsledného typu
 * Boolean a odmítnutí nekompatibilních nebo neznámých operandů. použij třeba
 * semantic_check_relational.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result = TYPE_UNKNOWN;

    /* Ověří platné porovnání Int < Double s výsledkem Boolean. */
    assert(semantic_check_relational(OP_LT, TYPE_INT, TYPE_DOUBLE, &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_BOOLEAN);

    /* Ověří platné porovnání String >= String. */
    assert(semantic_check_relational(OP_GE, TYPE_STRING, TYPE_STRING,
                                     &result) == SEMANTIC_OK);
    assert(result == TYPE_BOOLEAN);

    /* Ověří povolené porovnání rovnosti Int == Double. */
    assert(semantic_check_relational(OP_EQ, TYPE_INT, TYPE_DOUBLE, &result) ==
           SEMANTIC_OK);

    /* Ověří platné porovnání nerovnosti String != String. */
    assert(semantic_check_relational(OP_NE, TYPE_STRING, TYPE_STRING,
                                     &result) == SEMANTIC_OK);

    /* Ověří odmítnutí nekompatibilního porovnání Int < String. */
    assert(semantic_check_relational(OP_LT, TYPE_INT, TYPE_STRING, &result) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí nekompatibilního porovnání String == Int. */
    assert(semantic_check_relational(OP_EQ, TYPE_STRING, TYPE_INT, &result) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí porovnání operandů s neznámým typem. */
    assert(semantic_check_relational(OP_EQ, TYPE_UNKNOWN, TYPE_UNKNOWN,
                                     &result) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy relacnich operatoru prosly!\n");

    return 0;
}
