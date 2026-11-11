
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


// Inicializuje scanner
int scanner_init(Scanner *scanner, FILE *source) {

}

// Uvolni pamet
void scanner_free(Scanner *scanner) {
}


static int handle_indentation(Scanner *scanner, Token *token, bool *token_produced) {
    
    }
//Hlavní smyčka
int get_next_token(Scanner *scanner, Token *token) {
}
