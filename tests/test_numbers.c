/*
 * Ověřuje lexikální analýzu číselných literálů.
 * Testuje platné zápisy Int a Double, jejich hodnoty,
 * a odmítnutí chybných zápisů včetně přetečení.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Doplň testovací případy scanneru: Ověřuje lexikální analýzu číselných
 * literálů. Testuje platné zápisy Int a Double, jejich hodnoty, a odmítnutí
 * chybných zápisů včetně přetečení.
 */
#include "test_utils.h"

void run_number_tests(void)
{
    printf("\n--- Testy ciselnych literalu ---\n");

    /* Ověří rozpoznání platných číselných literálů. */
    TokenType seq1[] = {TOKEN_INT_LIT,    TOKEN_INT_LIT, TOKEN_DOUBLE_LIT,
                        TOKEN_DOUBLE_LIT, TOKEN_EOL,     TOKEN_EOF};
    assert_sequence("Platna cisla (0, 1_000, .5, 1.25e-2D)",
                    "0 1_000 .5 1.25e-2D\n", seq1, 6);

    /* Ověří odmítnutí neplatných zápisů. */
    assert_status("Chyba: cislo zacinajici nulou (012)", "012\n", LEX_ERROR);
    assert_status("Chyba: zdvojene podtrzitko (1__000)", "1__000\n", LEX_ERROR);
    assert_status("Chyba: podtrzitko na konci (100_)", "100_\n", LEX_ERROR);
    assert_status("Chyba: neuplne desetinne cislo (1.)", "1.\n", LEX_ERROR);
    assert_status("Chyba: nepovolena pripona (3.14f)", "3.14f\n", LEX_ERROR);
    assert_status("Chyba: neuplny exponent (1e+)", "1e+\n", LEX_ERROR);
    assert_status("Chyba: preteceni Int", "999999999999999999999999999\n",
                  LEX_ERROR);

    /* Ověří číselné hodnoty rozpoznaných literálů. */
    assert_int_val("Hodnota 1_000_000 == 1000000", "1_000_000\n", 1000000);
    assert_double_val("Hodnota .5 == 0.5", ".5\n", 0.5);
    assert_double_val("Hodnota 1.25e-2D == 0.0125", "1.25e-2D\n", 0.0125);

    /* Ověří další neplatné kombinace podtržítek a exponentu. */
    assert_status("Chyba: podtrzitko za nulou (0_1)", "0_1\n", LEX_ERROR);
    assert_status("Chyba: podtrzitko za teckou (1._5)", "1._5\n", LEX_ERROR);
    assert_status("Chyba: podtrzitko za exponentem (1e_5)", "1e_5\n",
                  LEX_ERROR);
    assert_status("Chyba: chybejici cislice pred exponentem (.e5)", ".e5\n",
                  LEX_ERROR);
}
