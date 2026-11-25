/*
 * Ověřuje spolupráci scanneru, parseru a AST.
 * Testuje vytvoření AST platného programu a předávání
 * lexikálních a syntaktických chyb včetně čísla řádku.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje spolupráci scanneru,
 * parseru a AST. Testuje vytvoření AST platného programu a předávání
 * lexikálních a syntaktických chyb včetně čísla řádku. použij třeba
 * scanner_init, parser_parse, scanner_free.
 */
#include "../parser.h"
#include "../scanner.h"
#include <stdbool.h>
#include <stdio.h>

static int passed = 0;
static int failed = 0;

/* Porovná výsledek parseru, AST a případné číslo chybného řádku. */
static void run_integration_case(const char *name, const char *code,
                                 ParserResult expected_res,
                                 size_t expected_err_line)
{
    FILE *tmp = tmpfile();
    if (!tmp) {
        failed++;
        return;
    }
    fputs(code, tmp);
    rewind(tmp);

    Scanner scanner;
    if (scanner_init(&scanner, tmp) != SCANNER_OK) {
        fclose(tmp);
        failed++;
        return;
    }

    AstNode *ast = NULL;
    ParserError err = {0};
    ParserResult res = parser_parse(scanner_next_token, &scanner, &ast, &err);

    scanner_free(&scanner);
    fclose(tmp);

    bool ok = (res == expected_res);
    if (expected_res == PARSER_OK) {
        ok = ok && (ast != NULL && ast->kind == AST_PROGRAM);
    } else {
        ok = ok && (ast == NULL);
        if (expected_err_line > 0) {
            ok = ok && (err.line == expected_err_line);
        }
    }

    if (ast != NULL) {
        ast_destroy(ast);
    }

    if (ok) {
        printf("[OK]    %s\n", name);
        passed++;
    } else {
        printf("[CHYBA] %s (res=%d, ocekavano=%d, line=%zu)\n", name, res,
               expected_res, err.line);
        failed++;
    }
}

int main(void)
{
    printf("--- Integracni testy: Scanner + Parser + AST ---\n");

    /* Ověří vytvoření AST programu s funkcemi, podmínkou a cyklem. */
    const char *valid_program =
        "import ifj26.*\n"
        "\n"
        "def vypocet(a: Int, b: Double): Double =\n"
        "    var vysledek = a + b\n"
        "    /* vnoreny /* komentar */ na zacatku bloku */\n"
        "    if vysledek >= 10.0 then\n"
        "        vysledek = vysledek - 1.5e0\n"
        "    else\n"
        "        while vysledek < 5.0 do\n"
        "            vysledek = vysledek + 1\n"
        "    return vysledek\n"
        "\n"
        "@main def run(): Unit =\n"
        "    val text = \"Ahoj\\n\"\n"
        "    val cislo = vypocet(4, .5)\n"
        "    print(text)\n"
        "    print(cislo)\n";

    run_integration_case("Platny program IFJ26 -> kompletni AST", valid_program,
                         PARSER_OK, 0);

    /* Ověří předání lexikální chyby 1 na třetím řádku. */
    const char *lex_err_program = "import ifj26.*\n"
                                  "@main def run(): Unit =\n"
                                  "    val x = 012\n";

    run_integration_case("Lexikalni chyba (012 na radku 3) -> kod 1",
                         lex_err_program, PARSER_LEXICAL_ERROR, 3);

    /* Ověří syntaktickou chybu 2 při chybějícím then. */
    const char *syn_err_program = "import ifj26.*\n"
                                  "@main def run(): Unit =\n"
                                  "    if 1 < 2\n"
                                  "        print(1)\n";

    run_integration_case("Syntakticka chyba (chybejici then) -> kod 2",
                         syn_err_program, PARSER_SYNTAX_ERROR, 3);

    printf("\nVysledek integrace: %d uspesnych, %d neuspesnych\n", passed,
           failed);
    return failed > 0 ? 1 : 0;
}
