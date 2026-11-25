/*
 * Ověřuje sémantickou kontrolu podmínkových výrazů.
 * Testuje správné použití typu Boolean v podmínkách
 * a kontrolu požadavku na relační výraz.
 * Ověřuje odmítnutí neplatných datových typů,
 * neznámého typu a nepovoleného použití Boolean.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * podmínkových výrazů. Testuje správné použití typu Boolean v podmínkách a
 * kontrolu požadavku na relační výraz. Ověřuje odmítnutí neplatných datových
 * typů, neznámého typu a nepovoleného použití Boolean. použij třeba
 * semantic_check_condition.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Ověří platnou podmínku typu Boolean s relačním výrazem. */
    assert(semantic_check_condition(TYPE_BOOLEAN, true) == SEMANTIC_OK);

    /* Ověří odmítnutí celočíselné hodnoty jako podmínky. */
    assert(semantic_check_condition(TYPE_INT, false) == SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí řetězcové hodnoty jako podmínky. */
    assert(semantic_check_condition(TYPE_STRING, false) == SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí typu Boolean bez požadovaného relačního výrazu. */
    assert(semantic_check_condition(TYPE_BOOLEAN, false) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí podmínky s neznámým datovým typem. */
    assert(semantic_check_condition(TYPE_UNKNOWN, true) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy podminek prosly!\n");
    return 0;
}
