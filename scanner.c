
#include "scanner.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    STATE_START,
    STATE_ID_OR_KW,
    STATE_EQ,
    STATE_NOT,
    STATE_LT,
    STATE_GT,
    STATE_SLASH,
    STATE_LINE_COMMENT,
    STATE_AT
} ScannerState;

typedef struct {
    const char *word;
    TokenType type;
} KeywordEntry;

static const KeywordEntry keywords[] = {
    {"def", KW_DEF},       {"do", KW_DO},         {"Double", KW_DOUBLE},
    {"else", KW_ELSE},     {"if", KW_IF},         {"import", KW_IMPORT},
    {"Int", KW_INT},       {"return", KW_RETURN}, {"String", KW_STRING},
    {"then", KW_THEN},     {"Unit", KW_UNIT},     {"val", KW_VAL},
    {"var", KW_VAR},       {"while", KW_WHILE},   {NULL, TOKEN_ID}
};

typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} StringBuffer;

static int buf_init(StringBuffer *buf) {
    buf->capacity = 64;
    buf->length = 0;
    buf->data = (char *)malloc(buf->capacity);
    if (!buf->data) {
        return INTERNAL_ERROR;
    }
    buf->data[0] = '\0';
    return SCANNER_OK;
}

static int buf_append(StringBuffer *buf, char c) {
    if (buf->length + 1 >= buf->capacity) {
        size_t new_cap = buf->capacity * 2;
        char *new_data = (char *)realloc(buf->data, new_cap);
        if (!new_data) {
            return INTERNAL_ERROR;
        }
        buf->data = new_data;
        buf->capacity = new_cap;
    }
    buf->data[buf->length++] = c;
    buf->data[buf->length] = '\0';
    return SCANNER_OK;
}

static void buf_free(StringBuffer *buf) {
    free(buf->data);
    buf->data = NULL;
}

static TokenType check_keyword(const char *str) {
    for (int i = 0; keywords[i].word != NULL; i++) {
        if (strcmp(str, keywords[i].word) == 0) {
            return keywords[i].type;
        }
    }
    return TOKEN_ID;
}



// Inicializuje scanner
int scanner_init(Scanner *scanner, FILE *source) {
    if (!scanner || !source) {
        return INTERNAL_ERROR;
    }

    scanner->source = source;
    scanner->line = 1;
    scanner->paren_depth = 0;
    scanner->at_line_start = true;
    scanner->pending_dedents = 0;

    scanner->indent_capacity = 32;
    scanner->indent_stack = (int *)malloc(sizeof(int) * scanner->indent_capacity);
    if (!scanner->indent_stack) {
        return INTERNAL_ERROR;
    }

    scanner->indent_top = 0;
    scanner->indent_stack[0] = 0;
    return SCANNER_OK;
}

// Uvolni pamet
void scanner_free(Scanner *scanner) {
    if (!scanner) {
        return;
    }
    free(scanner->indent_stack);
    scanner->indent_stack = NULL;
}


static int handle_indentation(Scanner *scanner, Token *token, bool *token_produced) {
    
    }
//Hlavní smyčka
int get_next_token(Scanner *scanner, Token *token) {
}