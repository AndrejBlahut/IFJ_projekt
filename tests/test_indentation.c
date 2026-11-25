/*
 * Ověřuje zpracování odsazení, závorek a komentářů scannerem.
 * Testuje posloupnosti tokenů INDENT a DEDENT, čísla řádků
 * a odmítnutí chybných zápisů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Doplň testovací případy scanneru: Ověřuje zpracování odsazení, závorek a
 * komentářů scannerem. Testuje posloupnosti tokenů INDENT a DEDENT, čísla
 * řádků a odmítnutí chybných zápisů. použij třeba scanner_init,
 * get_next_token, scanner_free.
 */
#include "test_utils.h"

void run_indentation_tests(void)
{
    printf("\n--- Testy odsazeni a komentaru ---\n");

    /* Ověří vytvoření tokenů INDENT a DEDENT. */
    TokenType seq_indent[] = {KW_IF,     TOKEN_ID,     KW_THEN,
                              TOKEN_EOL, TOKEN_INDENT, TOKEN_ID,
                              TOKEN_EOL, TOKEN_DEDENT, TOKEN_EOF};
    assert_sequence("Zakladni INDENT a DEDENT", "if x then\n    y\n",
                    seq_indent, 9);

    /* Ověří potlačení EOL uvnitř víceřádkových závorek. */
    TokenType seq_parens[] = {TOKEN_ID, TOKEN_LPAREN, TOKEN_ID,  TOKEN_COMMA,
                              TOKEN_ID, TOKEN_RPAREN, TOKEN_EOL, TOKEN_EOF};
    assert_sequence("Kulate zavorky pres vice radku (ignoruje EOL)",
                    "foo(\n    a,\n    b\n)\n", seq_parens, 8);

    /* Ověří víceřádkové závorky uvnitř odsazeného bloku. */
    TokenType seq_nested_parens[] = {
        KW_DEF,       TOKEN_ID,     TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_COLON,
        KW_UNIT,      TOKEN_ASSIGN, TOKEN_EOL,    TOKEN_INDENT, TOKEN_ID,
        TOKEN_LPAREN, TOKEN_ID,     TOKEN_COMMA,  TOKEN_ID,     TOKEN_RPAREN,
        TOKEN_EOL,    TOKEN_DEDENT, TOKEN_EOF};
    assert_sequence("Zavorky pres vice radku uvnitr bloku",
                    "def f(): Unit =\n    foo(\n        a,\n        b\n    )\n",
                    seq_nested_parens, 18);

    /* Ověří přijetí dvou navazujících blokových komentářů. */
    assert_status("Dva blokove komentare na stejnem radku",
                  "/* r1\nr2 */ /* dalsi komentar */\nval x = 1\n", SCANNER_OK);

    /* Ověří lexikální chyby odsazení a komentářů (LEX_ERROR). */
    assert_status("Chyba: tabulator na zacatku radku",
                  "def f(): Unit =\n\tval x = 1\n", LEX_ERROR);
    assert_status("Chyba: nekonzistentni dedent", "if x then\n    y\n  z\n",
                  LEX_ERROR);
    assert_status("Chyba: token po viceradkovem komentari",
                  "/* r1\nr2 */ val x = 1\n", LEX_ERROR);
    assert_status("Chyba: neukonceny vnoreny komentar", "/* a /* b */\n",
                  LEX_ERROR);
    assert_status("Chyba: spatne odsazeni uvnitr zavorek",
                  "def f(): Unit =\n    foo(\n    a\n    )\n", LEX_ERROR);

    /* Ověří čísla řádků tokenů ve víceřádkovém výrazu. */
    {
        FILE *tmp = tmpfile();
        fputs("foo(\n    a,\n    b\n)\n", tmp);
        rewind(tmp);
        Scanner s;
        scanner_init(&s, tmp);
        Token t;
        int expected_lines[] = {1, 1, 2, 2,
                                3, 4, 4, 5}; // foo, (, a, ,, b, ), EOL, EOF
        bool lines_ok = true;
        for (int i = 0; i < 8; i++) {
            if (get_next_token(&s, &t) != SCANNER_OK ||
                t.line != expected_lines[i]) {
                lines_ok = false;
            }
            token_free(&t);
        }
        scanner_free(&s);
        fclose(tmp);
        if (lines_ok) {
            printf("[OK]    Cislovani radku ve viceradkovem vyrazu\n");
            tests_passed++;
        } else {
            printf("[CHYBA] Cislovani radku ve viceradkovem vyrazu\n");
            tests_failed++;
        }
    }
    /* Ověří, že odsazený komentář nevytváří falešný INDENT ani DEDENT. */
    TokenType seq_leading_bc[] = {
        KW_VAL,   TOKEN_ID,     TOKEN_ASSIGN,  TOKEN_INT_LIT, TOKEN_EOL, KW_VAL,
        TOKEN_ID, TOKEN_ASSIGN, TOKEN_INT_LIT, TOKEN_EOL,     TOKEN_EOF};
    assert_sequence("Blokovy komentar na zacatku odsazeneho radku",
                    "val a = 1\n    /* komentar bez kodu */\nval b = 2\n",
                    seq_leading_bc, 11);

    /* Ověří ignorování blokového komentáře uvnitř příkazu. */
    TokenType seq_inline_bc[] = {KW_VAL,        TOKEN_ID,  TOKEN_ASSIGN,
                                 TOKEN_INT_LIT, TOKEN_EOL, TOKEN_EOF};
    assert_sequence("Jednoradkovy blokovy komentar uprostred prikazu",
                    "val /* komentar */ x = 5\n", seq_inline_bc, 6);
    /* Ověří víceúrovňové odsazení a dvojitý DEDENT před EOF. */
    TokenType seq_multi_dedent[] = {
        KW_DEF,    TOKEN_ID,     TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_COLON,
        KW_UNIT,   TOKEN_ASSIGN, TOKEN_EOL,    TOKEN_INDENT, KW_IF,
        TOKEN_ID,  KW_THEN,      TOKEN_EOL,    TOKEN_INDENT, TOKEN_ID,
        TOKEN_EOL, TOKEN_DEDENT, TOKEN_DEDENT, TOKEN_EOF};
    assert_sequence("Vicenasobny INDENT a dvojity DEDENT pred EOF",
                    "def f(): Unit =\n    if x then\n        y\n",
                    seq_multi_dedent, 19);

    /* Ověří, že prázdný vstup a samotné komentáře vracejí EOF. */
    TokenType seq_empty[] = {TOKEN_EOF};
    assert_sequence("Prazdny soubor vraci pouze EOF", "", seq_empty, 1);
    assert_sequence("Soubor jen s komentari vraci pouze EOF",
                    "// radek 1\n   /* komentar */\n\n", seq_empty, 1);

    /* Ověří odmítnutí úvodního odsazení programu. */
    assert_status("Chyba: uvodni odsazeni na zacatku souboru",
                  "    val x = 1\n", LEX_ERROR);
    /* Ověří vnořené závorky na více řádcích. */
    TokenType seq_nested_calls[] = {TOKEN_ID,     TOKEN_LPAREN, TOKEN_ID,
                                    TOKEN_LPAREN, TOKEN_ID,     TOKEN_COMMA,
                                    TOKEN_ID,     TOKEN_RPAREN, TOKEN_RPAREN,
                                    TOKEN_EOL,    TOKEN_EOF};
    assert_sequence("Vnorenene kulate zavorky pres vice radku",
                    "foo(\n    bar(\n        a,\n        b\n    )\n)\n",
                    seq_nested_calls, 11);

    /* Ověří odsazený blok po víceřádkové podmínce v závorkách. */
    TokenType seq_if_parens[] = {
        KW_IF,        TOKEN_LPAREN,  TOKEN_ID,  TOKEN_GT,     TOKEN_INT_LIT,
        TOKEN_RPAREN, KW_THEN,       TOKEN_EOL, TOKEN_INDENT, TOKEN_ID,
        TOKEN_ASSIGN, TOKEN_INT_LIT, TOKEN_EOL, TOKEN_DEDENT, TOKEN_EOF};
    assert_sequence("Viceladkova podminka v zavorkach pred INDENT",
                    "if (\n    a > 0\n) then\n    x = 1\n", seq_if_parens, 15);

    /* Ověří číslo řádku prvního tokenu za vnořeným komentářem. */
    {
        FILE *tmp = tmpfile();
        fputs("/* r1\n   /* r2\n      r3 */\n   r4 */\nval x = 1\n", tmp);
        rewind(tmp);
        Scanner s;
        scanner_init(&s, tmp);
        Token t;
        int res = get_next_token(&s, &t);
        bool ok = (res == SCANNER_OK && t.type == KW_VAL && t.line == 5);
        token_free(&t);
        scanner_free(&s);
        fclose(tmp);
        if (ok) {
            printf("[OK]    Pokracovani kodu a cislo radku za vnorenym "
                   "komentarem\n");
            tests_passed++;
        } else {
            printf("[CHYBA] Pokracovani kodu a cislo radku za vnorenym "
                   "komentarem\n");
            tests_failed++;
        }
    }

    /* Ověří ignorování víceřádkového komentáře uvnitř závorek. */
    TokenType seq_bc_in_parens[] = {TOKEN_ID,    TOKEN_LPAREN, TOKEN_ID,
                                    TOKEN_COMMA, TOKEN_ID,     TOKEN_RPAREN,
                                    TOKEN_EOL,   TOKEN_EOF};
    assert_sequence("Viceradkovy blokovy komentar uvnitr zavorek",
                    "foo(\n    a,\n    /* r1\n       r2 */\n    b\n)\n",
                    seq_bc_in_parens, 8);
}