/*
 * Ověřuje sémantickou kontrolu unárního operátoru minus.
 * Testuje použití operátoru nad typy Int, Double, String a Unit.
 * Kontroluje správné určení výsledného datového typu
 * a odmítnutí neplatných operandů, operátorů a ukazatelů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * unárního operátoru minus. Testuje použití operátoru nad typy Int, Double,
 * String a Unit. Kontroluje správné určení výsledného datového typu a
 * odmítnutí neplatných operandů, operátorů a ukazatelů. použij třeba
 * semantic_check_unary.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result = TYPE_UNKNOWN;

    /* Ověří unární minus nad typem Int a správný výsledný typ. */
    assert(semantic_check_unary(OP_UNARY_MINUS, TYPE_INT, &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_INT);

    /* Ověří unární minus nad typem Double. */
    assert(semantic_check_unary(OP_UNARY_MINUS, TYPE_DOUBLE, &result) ==
           SEMANTIC_OK);
    assert(result == TYPE_DOUBLE);

    /* Ověří odmítnutí unárního minus nad typem String. */
    assert(semantic_check_unary(OP_UNARY_MINUS, TYPE_STRING, &result) ==
           SEMANTIC_TYPE_ERROR);
    assert(result == TYPE_UNKNOWN);

    /* Ověří odmítnutí unárního minus nad typem Unit. */
    assert(semantic_check_unary(OP_UNARY_MINUS, TYPE_UNIT, &result) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří vrácení interní chyby při neplatném operátoru. */
    assert(semantic_check_unary((UnaryOp)999, TYPE_INT, &result) ==
           SEMANTIC_INTERNAL_ERROR);

    /* Ověří vrácení interní chyby při neplatném výstupním ukazateli. */
    assert(semantic_check_unary(OP_UNARY_MINUS, TYPE_INT, NULL) ==
           SEMANTIC_INTERNAL_ERROR);

    printf("Vsechny testy unarnich operatoru prosly!\n");

    return 0;
}
