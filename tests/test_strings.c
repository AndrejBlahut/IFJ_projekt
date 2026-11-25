/*
 * Ověřuje lexikální analýzu řetězcových literálů.
 * Testuje prázdné, běžné a víceřádkové řetězce,
 * escape sekvence a odmítnutí nepovolených znaků.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Doplň testovací případy scanneru: Ověřuje lexikální analýzu řetězcových
 * literálů. Testuje prázdné, běžné a víceřádkové řetězce, escape sekvence a
 * odmítnutí nepovolených znaků.
 */
#include "test_utils.h"

void run_string_tests(void)
{
    printf("\n--- Testy retezcu ---\n");

    /* Ověří prázdný, běžný a víceřádkový řetězec. */
    TokenType seq1[] = {TOKEN_STRING_LIT, TOKEN_STRING_LIT, TOKEN_STRING_LIT,
                        TOKEN_EOL, TOKEN_EOF};
    assert_sequence("Prazdny, bezny a viceradkovy retezec",
                    "\"\" \"ahoj\\n\\t\\\\\\\"\" \"\"\"radek1\nradek2\"\"\"\n",
                    seq1, 5);

    /* Ověří odmítnutí neplatných zápisů. */
    assert_status("Chyba: neukonceny jednoradkovy retezec", "\"ahoj\n",
                  LEX_ERROR);
    assert_status("Chyba: nepovolena escape sekvence (\\x)", "\"ahoj\\x\"\n",
                  LEX_ERROR);
    assert_status("Chyba: neukonceny viceradkovy retezec", "\"\"\"ahoj",
                  LEX_ERROR);

    /* Ověří zpracování escape sekvencí a doslovný obsah víceřádkového řetězce. */
    assert_str_val("Hodnota escape sekvenci v retezci",
                   "\"a\\nb\\tc\\\"\\\\\"\n", "a\nb\tc\"\\");
    assert_str_val("Hodnota doslovneho viceradkoveho retezce",
                   "\"\"\"a\\nb\"\"\"\n", "a\\nb");

    /* Ověří odmítnutí znaku mimo ASCII (0xE1). */
    assert_status("Chyba: znak mimo ASCII v retezci", "\"ahoj \xE1\"\n",
                  LEX_ERROR);

    /* Ověří zachování uvozovky před koncem víceřádkového řetězce. */
    assert_str_val("Viceradkovy retezec koncici 4 uvozovkami",
                   "\"\"\"ahoj\"\"\"\"\n", "ahoj\"");

    /* Odmítne nepovolený znak po jedné uvozovce. */
    assert_status("Chyba: nepovoleny znak po jedne uvozovce",
                  "\"\"\"a\"\x01"
                  "b\"\"\"",
                  LEX_ERROR);

    /* Odmítne nepovolený znak po dvou uvozovkách. */
    assert_status("Chyba: nepovoleny znak po dvou uvozovkach",
                  "\"\"\"a\"\"\x80"
                  "b\"\"\"",
                  LEX_ERROR);
}
