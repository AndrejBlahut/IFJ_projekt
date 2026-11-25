/*
 * Ověřuje rozpoznávání prologu, anotace @main a operátorů.
 * Testuje také odmítnutí samotného podtržítka,
 * vykřičníku a neplatné anotace.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Doplň testovací případy scanneru: Ověřuje rozpoznávání prologu, anotace
 * @main a operátorů. Testuje také odmítnutí samotného podtržítka, vykřičníku
 * a neplatné anotace.
 */
#include "test_utils.h"

void run_identifier_tests(void)
{
    printf("\n--- Testy identifikatoru, klicovych slov a operatoru ---\n");

    /* Ověří tokeny povinného prologu a anotace @main. */
    TokenType seq_prolog[] = {KW_IMPORT, TOKEN_ID,      TOKEN_DOT_STAR,
                              TOKEN_EOL, TOKEN_AT_MAIN, TOKEN_EOF};
    assert_sequence("Prolog import ifj26.* a @main", "import ifj26.*\n@main",
                    seq_prolog, 6);

    /* Ověří rozpoznání aritmetických a relačních operátorů. */
    TokenType seq_ops[] = {TOKEN_PLUS,   TOKEN_MINUS, TOKEN_MUL, TOKEN_DIV,
                           TOKEN_ASSIGN, TOKEN_EQ,    TOKEN_NEQ, TOKEN_LT,
                           TOKEN_LE,     TOKEN_GT,    TOKEN_GE,  TOKEN_EOL,
                           TOKEN_EOF};
    assert_sequence("Vsechny operatory", "+ - * / = == != < <= > >=\n", seq_ops,
                    13);

    /* Ověří odmítnutí neplatných zápisů. */
    assert_status("Chyba: samotne podtrzitko (_)", "val _ = 5\n", LEX_ERROR);
    assert_status("Chyba: samostatny vykricnik (!)", "!x\n", LEX_ERROR);
    assert_status("Chyba: neplatna anotace (@foo)", "@foo\n", LEX_ERROR);
}
