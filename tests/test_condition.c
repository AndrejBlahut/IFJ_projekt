/*
 * Ověřuje sémantickou kontrolu podmínkových výrazů.
 * Testuje správné použití typu Boolean v podmínkách
 * a kontrolu požadavku na relační výraz.
 * Ověřuje odmítnutí neplatných datových typů,
 * neznámého typu a nepovoleného použití Boolean.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Ověří platnou podmínku typu Boolean s relačním výrazem. */
    assert(semantic_check_condition(
        TYPE_BOOLEAN, true
    ) == SEMANTIC_OK);

    /* Ověří odmítnutí celočíselné hodnoty jako podmínky. */
    assert(semantic_check_condition(
        TYPE_INT, false
    ) == SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí řetězcové hodnoty jako podmínky. */
    assert(semantic_check_condition(
        TYPE_STRING, false
    ) == SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí typu Boolean bez požadovaného relačního výrazu. */
    assert(semantic_check_condition(
        TYPE_BOOLEAN, false
    ) == SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí podmínky s neznámým datovým typem. */
    assert(semantic_check_condition(
        TYPE_UNKNOWN, true
    ) == SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy podminek prosly!\n");
    return 0;
}
