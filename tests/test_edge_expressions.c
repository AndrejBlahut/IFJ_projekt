/*
 * Ověřuje krajní případy sémantické kontroly výrazů.
 * Testuje neplatné aritmetické a relační operátory,
 * chybějící ukazatele na výsledek a nekompatibilní datové typy.
 * Kontroluje správné vracení chybových kódů, nastavení
 * výsledného typu na Unknown a zpracování platných výrazů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje krajní případy sémantické
 * kontroly výrazů. Testuje neplatné aritmetické a relační operátory,
 * chybějící ukazatele na výsledek a nekompatibilní datové typy. Kontroluje
 * správné vracení chybových kódů, nastavení výsledného typu na Unknown a
 * zpracování platných výrazů. použij třeba semantic_check_arithmetic,
 * semantic_check_relational.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    DataType result;

    /* 1. Ověří odmítnutí neplatného aritmetického operátoru. */
    result = TYPE_INT;
    assert(semantic_check_arithmetic((ArithmeticOp)999, TYPE_INT, TYPE_INT,
                                     &result) == SEMANTIC_INTERNAL_ERROR);

    assert(result == TYPE_UNKNOWN);

    /* 2. Ověří odmítnutí neplatného relačního operátoru. */
    result = TYPE_INT;
    assert(semantic_check_relational((RelationalOp)999, TYPE_INT, TYPE_INT,
                                     &result) == SEMANTIC_INTERNAL_ERROR);

    assert(result == TYPE_UNKNOWN);

    /* 3. Ověří odmítnutí ukazatele NULL místo výsledného typu. */
    assert(semantic_check_arithmetic(OP_ADD, TYPE_INT, TYPE_INT, NULL) ==
           SEMANTIC_INTERNAL_ERROR);

    assert(semantic_check_relational(OP_EQ, TYPE_INT, TYPE_INT, NULL) ==
           SEMANTIC_INTERNAL_ERROR);

    /* 4. Ověří odmítnutí nekompatibilní operace Int + String. */
    result = TYPE_DOUBLE;
    assert(semantic_check_arithmetic(OP_ADD, TYPE_INT, TYPE_STRING, &result) ==
           SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    /* 5. Ověří odmítnutí nepovoleného typu Unit v aritmetickém výrazu. */
    result = TYPE_INT;
    assert(semantic_check_arithmetic(OP_MUL, TYPE_UNIT, TYPE_INT, &result) ==
           SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    /* 6. Ověří odmítnutí nekompatibilního porovnání String < Int. */
    result = TYPE_STRING;
    assert(semantic_check_relational(OP_LT, TYPE_STRING, TYPE_INT, &result) ==
           SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    /* 7. Ověří odmítnutí porovnání operandů s neznámými typy. */
    result = TYPE_INT;
    assert(semantic_check_relational(OP_EQ, TYPE_UNKNOWN, TYPE_UNKNOWN,
                                     &result) == SEMANTIC_TYPE_ERROR);

    assert(result == TYPE_UNKNOWN);

    /* 8. Ověří platnou aritmetickou operaci s výsledným typem Double. */
    assert(semantic_check_arithmetic(OP_ADD, TYPE_INT, TYPE_DOUBLE, &result) ==
           SEMANTIC_OK);

    assert(result == TYPE_DOUBLE);

    /* 9. Ověří platné relační porovnání s výsledným typem Boolean. */
    assert(semantic_check_relational(OP_LT, TYPE_INT, TYPE_DOUBLE, &result) ==
           SEMANTIC_OK);

    assert(result == TYPE_BOOLEAN);

    printf("Vsechny edge testy vyrazu prosly!\n");

    return 0;
}
