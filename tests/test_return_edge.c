/*
 * Ověřuje krajní případy sémantické kontroly návratových hodnot.
 * Testuje kompatibilitu návratových typů a implicitní převod Int na Double.
 * Kontroluje správné zpracování příkazu return bez hodnoty
 * a odmítnutí neznámých, nepovolených nebo neplatných datových typů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje krajní případy sémantické
 * kontroly návratových hodnot. Testuje kompatibilitu návratových typů a
 * implicitní převod Int na Double. Kontroluje správné zpracování příkazu
 * return bez hodnoty a odmítnutí neznámých, nepovolených nebo neplatných
 * datových typů. použij třeba semantic_check_return.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Ověří platný návrat hodnoty Int z funkce typu Int. */
    assert(semantic_check_return(TYPE_INT, TYPE_INT, true) == SEMANTIC_OK);

    /* Ověří povolenou implicitní konverzi Int na Double. */
    assert(semantic_check_return(TYPE_DOUBLE, TYPE_INT, true) == SEMANTIC_OK);

    /* Ověří odmítnutí nekompatibilního návratového typu String. */
    assert(semantic_check_return(TYPE_INT, TYPE_STRING, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí neznámého typu vracené hodnoty. */
    assert(semantic_check_return(TYPE_UNIT, TYPE_UNKNOWN, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí TYPE_ANY jako nekonkrétního typu výrazu. */
    assert(semantic_check_return(TYPE_UNIT, TYPE_ANY, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí neznámého návratového typu funkce. */
    assert(semantic_check_return(TYPE_UNKNOWN, TYPE_INT, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří platný příkaz return bez hodnoty ve funkci typu Unit. */
    assert(semantic_check_return(TYPE_UNIT, TYPE_UNKNOWN, false) ==
           SEMANTIC_OK);

    /* Ověří odmítnutí příkazu return bez hodnoty ve funkci typu Int. */
    assert(semantic_check_return(TYPE_INT, TYPE_UNKNOWN, false) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí nepovoleného návratového datového typu Boolean. */
    assert(semantic_check_return(TYPE_UNIT, TYPE_BOOLEAN, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí neplatné hodnoty výčtového typu DataType. */
    assert(semantic_check_return(TYPE_UNIT, (DataType)999, true) ==
           SEMANTIC_TYPE_ERROR);

    printf("Vsechny krajni testy return prosly!\n");

    return 0;
}
