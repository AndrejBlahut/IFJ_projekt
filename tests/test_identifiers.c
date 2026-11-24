#include "test_utils.h"

void run_identifier_tests(void) {
    printf("\n--- Testy identifikatoru, klicovych slov a operatoru ---\n");

    TokenType seq_prolog[] = {KW_IMPORT, TOKEN_ID, TOKEN_DOT_STAR, TOKEN_EOL, TOKEN_AT_MAIN, TOKEN_EOF};
    assert_sequence("Prolog import ifj26.* a @main", "import ifj26.*\n@main", seq_prolog, 6);

    TokenType seq_ops[] = {
        TOKEN_PLUS, TOKEN_MINUS, TOKEN_MUL, TOKEN_DIV,
        TOKEN_ASSIGN, TOKEN_EQ, TOKEN_NEQ, TOKEN_LT, TOKEN_LE, TOKEN_GT, TOKEN_GE,
        TOKEN_EOL, TOKEN_EOF
    };
    assert_sequence("Vsechny operatory", "+ - * / = == != < <= > >=\n", seq_ops, 13);

    // Chybové zápisy
    assert_status("Chyba: samotne podtrzitko (_)", "val _ = 5\n", LEX_ERROR);
    assert_status("Chyba: samostatny vykricnik (!)", "!x\n", LEX_ERROR);
    assert_status("Chyba: neplatna anotace (@foo)", "@foo\n", LEX_ERROR);
}
