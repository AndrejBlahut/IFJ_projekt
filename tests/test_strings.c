#include "test_utils.h"

void run_string_tests(void) {
    printf("\n--- Testy retezcu ---\n");

    TokenType seq1[] = {TOKEN_STRING_LIT, TOKEN_STRING_LIT, TOKEN_STRING_LIT, TOKEN_EOL, TOKEN_EOF};
    assert_sequence("Prazdny, bezny a viceradkovy retezec",
                    "\"\" \"ahoj\\n\\t\\\\\\\"\" \"\"\"radek1\nradek2\"\"\"\n", seq1, 5);

    // Chybové zápisy
    assert_status("Chyba: neukonceny jednoradkovy retezec", "\"ahoj\n", LEX_ERROR);
    assert_status("Chyba: nepovolena escape sekvence (\\x)", "\"ahoj\\x\"\n", LEX_ERROR);
    assert_status("Chyba: neukonceny viceradkovy retezec", "\"\"\"ahoj", LEX_ERROR);
}
