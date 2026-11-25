/*
 * Ověřuje určení výsledného datového typu bloku.
 * Testuje různé druhy posledních příkazů a výrazů v bloku.
 * Kontroluje správné určení typu Int, String nebo Unit
 * a odmítnutí neznámých typů, neplatných příkazů
 * a chybějícího ukazatele na výsledek.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje určení výsledného
 * datového typu bloku. Testuje různé druhy posledních příkazů a výrazů v
 * bloku. Kontroluje správné určení typu Int, String nebo Unit a odmítnutí
 * neznámých typů, neplatných příkazů a chybějícího ukazatele na výsledek.
 * použij třeba semantic_get_block_result_type.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result = TYPE_UNKNOWN;

    /* Ověří výsledný typ Int u bloku zakončeného celočíselným výrazem. */
    assert(semantic_get_block_result_type(BLOCK_LAST_EXPRESSION, TYPE_INT,
                                          &result) == SEMANTIC_OK);
    assert(result == TYPE_INT);

    /* Ověří výsledný typ String u bloku zakončeného voláním funkce. */
    assert(semantic_get_block_result_type(BLOCK_LAST_FUNCTION_CALL, TYPE_STRING,
                                          &result) == SEMANTIC_OK);
    assert(result == TYPE_STRING);

    /* Ověří výsledný typ Unit u bloku zakončeného deklarací proměnné. */
    assert(semantic_get_block_result_type(BLOCK_LAST_DECLARATION, TYPE_INT,
                                          &result) == SEMANTIC_OK);
    assert(result == TYPE_UNIT);

    /* Ověří výsledný typ Unit u bloku zakončeného přiřazením. */
    assert(semantic_get_block_result_type(BLOCK_LAST_ASSIGNMENT, TYPE_INT,
                                          &result) == SEMANTIC_OK);
    assert(result == TYPE_UNIT);

    /* Ověří výsledný typ Unit u bloku zakončeného cyklem while. */
    assert(semantic_get_block_result_type(BLOCK_LAST_WHILE, TYPE_UNKNOWN,
                                          &result) == SEMANTIC_OK);
    assert(result == TYPE_UNIT);

    /* Ověří odmítnutí výrazu s neznámým datovým typem. */
    assert(semantic_get_block_result_type(BLOCK_LAST_EXPRESSION, TYPE_UNKNOWN,
                                          &result) == SEMANTIC_TYPE_ERROR);
    assert(result == TYPE_UNKNOWN);

    /* Ověří odmítnutí neplatného druhu posledního příkazu. */
    assert(semantic_get_block_result_type((BlockLastStatement)999, TYPE_INT,
                                          &result) == SEMANTIC_INTERNAL_ERROR);

    /* Ověří odmítnutí ukazatele NULL místo výsledného typu. */
    assert(semantic_get_block_result_type(BLOCK_LAST_EXPRESSION, TYPE_INT,
                                          NULL) == SEMANTIC_INTERNAL_ERROR);

    printf("Vsechny testy vysledneho typu bloku prosly!\n");

    return 0;
}
