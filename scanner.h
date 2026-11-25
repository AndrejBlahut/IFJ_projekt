/*
 * IFJ26 – lexikální analyzátor
 * Autor: David Dobeš (xdobesd01)
 */
#ifndef SCANNER_H
#define SCANNER_H

#include "token.h"
#include <stdbool.h>
#include <stdio.h>

#define SCANNER_OK 0
#define LEX_ERROR 1
#define INTERNAL_ERROR 99

/* Uchovává stav vstupu, číslo řádku a zásobník odsazení. */
typedef struct {
    FILE *source;
    int line;
    int paren_depth;
    bool at_line_start;
    int pending_dedents;
    bool first_token_seen;
    int *indent_stack;
    int indent_top;
    int indent_capacity;
} Scanner;

/* Inicializuje analyzátor pro daný vstupní proud. */
int scanner_init(Scanner *scanner, FILE *source);

/* Uvolní pomocnou paměť analyzátoru, vstupní proud nezavírá. */
void scanner_free(Scanner *scanner);

/* Načte další token a vrátí stav lexikální analýzy. */
int get_next_token(Scanner *scanner, Token *token);

/*
 * Adaptér kompatibilní s rozhraním ParserNextToken.
 * context Ukazatel na inicializovanou strukturu Scanner.
 * out_token Výstupní token (při chybě obsahuje číslo řádku chyby).
 * Vrací: Návratový kód SCANNER_OK (0), LEX_ERROR (1) nebo INTERNAL_ERROR (99).
 */
int scanner_next_token(void *context, Token *out_token);

#endif // SCANNER_H