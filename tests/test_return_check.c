/*
 * Ověřuje sémantickou kontrolu návratových hodnot funkcí.
 * Testuje kompatibilitu deklarovaného návratového typu
 * se skutečným typem vrácené hodnoty.
 * Kontroluje povolené typové převody, příkaz return bez hodnoty
 * a správné odmítnutí nekompatibilních nebo neznámých typů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * návratových hodnot funkcí. Testuje kompatibilitu deklarovaného návratového
 * typu se skutečným typem vrácené hodnoty. Kontroluje povolené typové
 * převody, příkaz return bez hodnoty a správné odmítnutí nekompatibilních
 * nebo neznámých typů. použij třeba semantic_check_return.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Ověří správný návrat hodnoty Int z funkce typu Int. */
    assert(semantic_check_return(TYPE_INT, TYPE_INT, true) == SEMANTIC_OK);

    /* Ověří povolený implicitní převod Int na Double. */
    assert(semantic_check_return(TYPE_DOUBLE, TYPE_INT, true) == SEMANTIC_OK);

    /* Ověří odmítnutí návratu hodnoty String z funkce typu Int. */
    assert(semantic_check_return(TYPE_INT, TYPE_STRING, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří samostatný příkaz return ve funkci typu Unit. */
    assert(semantic_check_return(TYPE_UNIT, TYPE_UNIT, false) == SEMANTIC_OK);

    /* Ověří odmítnutí příkazu return bez hodnoty ve funkci typu Int. */
    assert(semantic_check_return(TYPE_INT, TYPE_UNIT, false) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří povolené zahození návratové hodnoty ve funkci typu Unit. */
    assert(semantic_check_return(TYPE_UNIT, TYPE_INT, true) == SEMANTIC_OK);

    /* Ověří odmítnutí neznámého návratového typu funkce. */
    assert(semantic_check_return(TYPE_UNKNOWN, TYPE_INT, true) ==
           SEMANTIC_TYPE_ERROR);

    printf("Vsechny testy navratovych hodnot prosly!\n");

    return 0;
}
