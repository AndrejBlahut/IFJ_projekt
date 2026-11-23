#include "test_utils.h"

void run_number_tests(void) {
    printf("\n--- Testy ciselnych literalu ---\n");

    // Platné zápisy
    TokenType seq1[] = {TOKEN_INT_LIT, TOKEN_INT_LIT, TOKEN_DOUBLE_LIT, TOKEN_DOUBLE_LIT, TOKEN_EOL, TOKEN_EOF};
    assert_sequence("Platna cisla (0, 1_000, .5, 1.25e-2D)", "0 1_000 .5 1.25e-2D\n", seq1, 6);

    // Chybové zápisy
    assert_status("Chyba: cislo zacinajici nulou (012)", "012\n", LEX_ERROR);
    assert_status("Chyba: zdvojene podtrzitko (1__000)", "1__000\n", LEX_ERROR);
    assert_status("Chyba: podtrzitko na konci (100_)", "100_\n", LEX_ERROR);
    assert_status("Chyba: neuplne desetinne cislo (1.)", "1.\n", LEX_ERROR);
    assert_status("Chyba: nepovolena pripona (3.14f)", "3.14f\n", LEX_ERROR);
    assert_status("Chyba: neuplny exponent (1e+)", "1e+\n", LEX_ERROR);
    assert_status("Chyba: preteceni Int", "999999999999999999999999999\n", LEX_ERROR);
}
