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

    // Kontrola vyhodnocení escape sekvencí vs. doslovný víceřádkový řetězec
    assert_str_val("Hodnota escape sekvenci v retezci", "\"a\\nb\\tc\\\"\\\\\"\n", "a\nb\tc\"\\");
    assert_str_val("Hodnota doslovneho viceradkoveho retezce", "\"\"\"a\\nb\"\"\"\n", "a\\nb");

    // Chyba: znak mimo ASCII (např. znak s kódem 0xE1 / 'á' v Latin-1)
    assert_status("Chyba: znak mimo ASCII v retezci", "\"ahoj \xE1\"\n", LEX_ERROR);
    
    // Víceřádkový řetězec obsahující uvozovku těsně před uzavíracími """
    assert_str_val("Viceradkovy retezec koncici 4 uvozovkami", "\"\"\"ahoj\"\"\"\"\n", "ahoj\"");

}
