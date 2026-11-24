/*
 * Hlavní vstupní bod překladače IFJ26.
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
    FILE *output;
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
        fprintf(stderr, "IFJ26: semanticka chyba %d\n",
                (int)semantic_result);
        result = (int)semantic_result;
        goto cleanup;
    }

    /*
     * Vytvoří dočasný výstup pro generovaný kód.
     * Zabraňuje zápisu neúplného IFJcode26 na standardní výstup
     * v případě chyby během generování.
     */
    output = tmpfile();

    if (output == NULL) {
        fprintf(stderr, "IFJ26: nepodarilo se vytvorit vystupni soubor\n");
        goto cleanup;
    }

    /* Inicializuje generátor cílového kódu IFJcode26. */
    if (generator_init(&generator, output) != 0) {
        fprintf(stderr, "IFJ26: nepodarilo se inicializovat generator\n");
        fclose(output);
        goto cleanup;
    }

    /* Vygeneruje cílový kód IFJcode26 z abstraktního syntaktického stromu. */
    if (generator_emit_program(&generator, program) != 0) {
        fprintf(stderr, "IFJ26: generovani kodu selhalo\n");
        generator_destroy(&generator);
        fclose(output);
        goto cleanup;
    }

    generator_destroy(&generator);

    /* Připraví dočasný soubor pro čtení vygenerovaného kódu. */
    if (fflush(output) != 0 || fseek(output, 0, SEEK_SET) != 0) {
        fclose(output);
        goto cleanup;
    }

    /* Přenese vygenerovaný kód z dočasného souboru na stdout. */
    char buffer[4096];
    size_t count;

    while ((count = fread(buffer, 1, sizeof buffer, output)) != 0) {
        if (fwrite(buffer, 1, count, stdout) != count) {
            fclose(output);
            goto cleanup;
        }
    }

    /* Ověří úspěšné dokončení čtení, uzavření souboru a zápisu. */
    if (ferror(output) || fclose(output) != 0 || fflush(stdout) != 0) {
        goto cleanup;
    }

    result = 0;

cleanup:
    /* Uvolní paměť abstraktního syntaktického stromu. */
    ast_destroy(program);
    return result;
}