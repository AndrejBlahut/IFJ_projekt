
#ifndef SCANNER_H
#define SCANNER_H

#include "token.h"
#include <stdbool.h>
#include <stdio.h>

#define SCANNER_OK 0
#define LEX_ERROR 1
#define INTERNAL_ERROR 99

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

int scanner_init(Scanner *scanner, FILE *source);

void scanner_free(Scanner *scanner);

int get_next_token(Scanner *scanner, Token *token);

#endif // SCANNER_H