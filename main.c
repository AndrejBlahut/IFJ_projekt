/*
 * IFJ26 – hlavní vstupní bod překladače
 * Autor: Filip Jeřábek (xjerabf00)
 *
 * Zajišťuje lexikální, syntaktickou a sémantickou analýzu
 * a následné generování cílového kódu IFJcode26.
 * Zdrojový program načítá ze standardního vstupu
 * a výsledný kód zapisuje na standardní výstup.
 */
#include "scanner.h"
#include "parser.h"
#include "semantic.h"
#include "generator.h"

#include <stdio.h>
#include <stdlib.h>

/* Předává tokeny ze scanneru syntaktickému analyzátoru. */
static int scanner_next(void *context, Token *token)
{
    return get_next_token((Scanner *)context, token);
}

/* Řídí jednotlivé fáze překladu a zpracování případných chyb. */
int main(void)
{
    Scanner scanner;
    AstNode *program = NULL;
    ParserError error = {0};
    ParserResult parse_result;
    SemanticResult semantic_result;
    Generator generator;
    int result = 99;

    /* Inicializuje scanner pro čtení zdrojového programu. */
    if (scanner_init(&scanner, stdin) != SCANNER_OK) {
        fprintf(stderr, "IFJ26: nepodarilo se inicializovat scanner\n");
        return 99;
    }

    /* Provede lexikální a syntaktickou analýzu a vytvoří AST. */
    parse_result = parser_parse(scanner_next, &scanner, &program, &error);
    scanner_free(&scanner);

    if (parse_result != PARSER_OK) {
        fprintf(stderr, "IFJ26: chyba analyzy %d na radku %zu\n",
                (int)parse_result, error.line);
        return (int)parse_result;
    }

    /* Ověří sémantickou správnost vytvořeného programu. */
    semantic_result = semantic_analyze_program(program);

    if (semantic_result != SEMANTIC_OK) {
        fprintf(stderr, "IFJ26: semanticka chyba %d\n", (int)semantic_result);
        result = (int)semantic_result;
        goto cleanup;
    }

    /* AI (ChatGPT), prompt: "ok" – souhlas s předchozím návrhem
     * odstranit tmpfile() a zapisovat přímo na stdout kvůli zákazu
     * vytváření souborů v zadání IFJ26 (dochovaný ifj_no_tmpfile.patch). */
    /* Inicializuje generátor pro přímý zápis na stdout. */
    if (generator_init(&generator, stdout) != 0) {
        fprintf(stderr, "IFJ26: nepodarilo se inicializovat generator\n");
        goto cleanup;
    }

    /* Vygeneruje cílový kód IFJcode26. */
    if (generator_emit_program(&generator, program) != 0) {
        fprintf(stderr, "IFJ26: generovani kodu selhalo\n");
        generator_destroy(&generator);
        goto cleanup;
    }

    generator_destroy(&generator);

    /* Ověří úspěšné dokončení zápisu. */
    if (fflush(stdout) != 0 || ferror(stdout)) {
        goto cleanup;
    }

    result = 0;

cleanup:
    /* Uvolní paměť abstraktního syntaktického stromu. */
    ast_destroy(program);
    return result;
}