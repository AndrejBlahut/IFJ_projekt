/*
 * IFJ26 – syntaktický analyzátor
 * Autor: Andrej Blabút (xblahua00)
 */
#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

#include "ast.h"
#include "token.h"

typedef enum {
    PARSER_OK = 0,
    PARSER_LEXICAL_ERROR = 1,
    PARSER_SYNTAX_ERROR = 2,
    PARSER_INTERNAL_ERROR = 99
} ParserResult;

typedef struct {
    size_t line; /* Číslo riadka od 1, alebo 0, ak nie je známe. */
} ParserError;

/*
 * Pri úspechu vráti 0 a odovzdá parseru token aj vlastníctvo jeho textu.
 * Koniec vstupu sa odovzdáva ako TOKEN_EOF.
 * Pri chybe vráti 1 alebo 99 bez odovzdania textu. Ak pozná riadok chyby,
 * zapíše ho do out_token->line.
 */
typedef int (*ParserNextToken)(void *context, Token *out_token);

/*
 * Načíta program zo zdroja tokenov next_token s kontextom context.
 * out_program je povinný. Pri úspechu dostane AST, ktorý vlastní volajúci.
 * Pri chybe parser uvoľní rozpracovaný strom a nastaví *out_program na NULL.
 * Voliteľný out_error dostane riadok chyby, ak je známy.
 */
ParserResult parser_parse(ParserNextToken next_token, void *context,
                          AstNode **out_program, ParserError *out_error);

#endif
