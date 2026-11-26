/*
 * IFJ26 – lexikální analyzátor
 * Autor: David Dobeš (xdobesd01)
 */
#include "scanner.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* Stavy konečného automatu lexikálního analyzátoru. */
typedef enum {
    STATE_START,
    STATE_ID_OR_KW,
    STATE_EQ,
    STATE_NOT,
    STATE_LT,
    STATE_GT,
    STATE_SLASH,
    STATE_LINE_COMMENT,
    STATE_AT,
    STATE_ZERO,
    STATE_INT,
    STATE_INT_UNDERSCORE,
    STATE_DOT,
    STATE_DOUBLE_DOT,
    STATE_DOUBLE_FRAC,
    STATE_FRAC_UNDERSCORE,
    STATE_EXP,
    STATE_EXP_SIGN,
    STATE_EXP_NUM,
    STATE_EXP_UNDERSCORE,
    STATE_DOUBLE_SUFFIX,
    STATE_QUOTE_1,
    STATE_QUOTE_2,
    STATE_STRING,
    STATE_STRING_ESCAPE,
    STATE_MULTILINE_STR,
    STATE_ML_QUOTE_1,
    STATE_ML_QUOTE_2,
    STATE_BLOCK_COMMENT,
    STATE_AFTER_ML_COMMENT
} ScannerState;

/* Přiřazuje klíčovému slovu odpovídající typ tokenu. */
typedef struct {
    const char *word;
    TokenType type;
} KeywordEntry;

/* Tabulka klíčových slov ukončená položkou s hodnotou NULL. */
static const KeywordEntry keywords[] = {
    {"def", KW_DEF},   {"do", KW_DO},         {"Double", KW_DOUBLE},
    {"else", KW_ELSE}, {"if", KW_IF},         {"import", KW_IMPORT},
    {"Int", KW_INT},   {"return", KW_RETURN}, {"String", KW_STRING},
    {"then", KW_THEN}, {"Unit", KW_UNIT},     {"val", KW_VAL},
    {"var", KW_VAR},   {"while", KW_WHILE},   {NULL, TOKEN_ID}};

/* Dynamický zásobník znaků pro sestavení textu tokenu. */
typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} StringBuffer;

/* Alokuje prázdný řetězcový buffer s počáteční kapacitou. */
static int buf_init(StringBuffer *buf)
{
    buf->capacity = 64;
    buf->length = 0;
    buf->data = (char *)malloc(buf->capacity);
    if (!buf->data) {
        return INTERNAL_ERROR;
    }
    buf->data[0] = '\0';
    return SCANNER_OK;
}

/* Přidá znak a podle potřeby zvětší kapacitu bufferu. */
static int buf_append(StringBuffer *buf, char c)
{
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

/* Uvolní paměť řetězcového bufferu. */
static void buf_free(StringBuffer *buf)
{
    free(buf->data);
    buf->data = NULL;
}

/* Rozpozná klíčové slovo, jinak vrátí typ identifikátoru. */
static TokenType check_keyword(const char *str)
{
    for (int i = 0; keywords[i].word != NULL; i++) {
        if (strcmp(str, keywords[i].word) == 0) {
            return keywords[i].type;
        }
    }
    return TOKEN_ID;
}

/*
 * AI (Gemini) – rekonstruovaný prompt:
 * oprav kontrolu endptr a přetečení rozsahu u strtoll a strtod přes errno před
 * uvolněním bufferu
 */

/* Převede text čísla na hodnotu tokenu, ověří převod a uvolní buffer. */
static int finish_number(StringBuffer *buf, Token *token, bool is_double)
{
    char *endptr = NULL;
    errno = 0;

    if (is_double) {
        token->type = TOKEN_DOUBLE_LIT;
        token->value.double_val = strtod(buf->data, &endptr);
    } else {
        token->type = TOKEN_INT_LIT;
        token->value.int_val = strtoll(buf->data, &endptr, 10);
    }

    bool valid = (endptr != NULL && *endptr == '\0' && errno != ERANGE);
    buf_free(buf);

    if (!valid) {
        return LEX_ERROR;
    }
    return SCANNER_OK;
}

/* Inicializuje lexikální analyzátor a zásobník odsazení. */
int scanner_init(Scanner *scanner, FILE *source)
{
    if (!scanner || !source) {
        return INTERNAL_ERROR;
    }

    scanner->source = source;
    scanner->line = 1;
    scanner->paren_depth = 0;
    scanner->at_line_start = true;
    scanner->pending_dedents = 0;
    scanner->first_token_seen = false;

    scanner->indent_capacity = 32;
    scanner->indent_stack =
        (int *)malloc(sizeof(int) * scanner->indent_capacity);
    if (!scanner->indent_stack) {
        return INTERNAL_ERROR;
    }

    scanner->indent_top = 0;
    scanner->indent_stack[0] = 0;
    return SCANNER_OK;
}

/* Uvolní zásobník odsazení lexikálního analyzátoru. */
void scanner_free(Scanner *scanner)
{
    if (!scanner) {
        return;
    }
    free(scanner->indent_stack);
    scanner->indent_stack = NULL;
}

/*
 * AI (Gemini) – rekonstruovaný prompt:
 * uprav zpracování odsazení na začátku řádku pro vnořené blokové komentáře,
 * závorky a vícenásobný DEDENT
 */

/* Zpracuje odsazení fyzického řádku a případně vytvoří INDENT nebo DEDENT. */
static int handle_indentation(Scanner *scanner, Token *token,
                              bool *token_produced)
{
    *token_produced = false;
    int spaces = 0;
    int c;

    while ((c = fgetc(scanner->source)) != EOF) {
        if (c == ' ') {
            spaces++;
        } else if (c == '\t') {
            return LEX_ERROR;
        } else if (c == '\n') {
            scanner->line++;
            spaces = 0;
        } else if (c == '/') {
            int next = fgetc(scanner->source);
            if (next == '/') {
                while ((c = fgetc(scanner->source)) != EOF && c != '\n')
                    ;
                if (c == '\n') {
                    scanner->line++;
                }
                spaces = 0;
            } else if (next == '*') {
                int depth = 1;
                bool has_nl = false;
                while (depth > 0 && (c = fgetc(scanner->source)) != EOF) {
                    if (c == '\n') {
                        scanner->line++;
                        has_nl = true;
                    } else if (c == '/') {
                        int n2 = fgetc(scanner->source);
                        if (n2 == '*') {
                            depth++;
                        } else if (n2 != EOF) {
                            ungetc(n2, scanner->source);
                        }
                    } else if (c == '*') {
                        int n2 = fgetc(scanner->source);
                        if (n2 == '/') {
                            depth--;
                        } else if (n2 != EOF) {
                            ungetc(n2, scanner->source);
                        }
                    }
                }
                if (depth > 0) {
                    return LEX_ERROR;
                }
                if (has_nl) {
                    while (true) {
                        while ((c = fgetc(scanner->source)) != EOF &&
                               (c == ' ' || c == '\t' || c == '\r'))
                            ;
                        if (c == '/') {
                            int n2 = fgetc(scanner->source);
                            if (n2 == '/') {
                                while ((c = fgetc(scanner->source)) != EOF &&
                                       c != '\n')
                                    ;
                                break;
                            } else if (n2 == '*') {
                                int d2 = 1;
                                while (d2 > 0 &&
                                       (c = fgetc(scanner->source)) != EOF) {
                                    if (c == '\n')
                                        scanner->line++;
                                    else if (c == '/') {
                                        int n3 = fgetc(scanner->source);
                                        if (n3 == '*')
                                            d2++;
                                        else if (n3 != EOF)
                                            ungetc(n3, scanner->source);
                                    } else if (c == '*') {
                                        int n3 = fgetc(scanner->source);
                                        if (n3 == '/')
                                            d2--;
                                        else if (n3 != EOF)
                                            ungetc(n3, scanner->source);
                                    }
                                }
                                if (d2 > 0)
                                    return LEX_ERROR;
                                continue;
                            } else {
                                if (n2 != EOF)
                                    ungetc(n2, scanner->source);
                                return LEX_ERROR;
                            }
                        }
                        break;
                    }
                    if (c == '\n') {
                        scanner->line++;
                    } else if (c != EOF) {
                        return LEX_ERROR;
                    }
                    spaces = 0;
                }
            } else {
                if (next != EOF) {
                    ungetc(next, scanner->source);
                }
                ungetc(c, scanner->source);
                break;
            }
        } else {
            ungetc(c, scanner->source);
            break;
        }
    }

    scanner->at_line_start = false;

    if (c == EOF) {
        if (scanner->indent_top > 0) {
            scanner->pending_dedents = scanner->indent_top - 1;
            scanner->indent_top = 0;
            token->type = TOKEN_DEDENT;
            token->line = scanner->line;
            *token_produced = true;
        }
        return SCANNER_OK;
    }

    if (scanner->paren_depth > 0) {
        int next_char = fgetc(scanner->source);
        if (next_char != EOF) {
            ungetc(next_char, scanner->source);
        }

        if (next_char == ')') {
            if (spaces < scanner->indent_stack[scanner->indent_top]) {
                return LEX_ERROR;
            }
        } else if (spaces <= scanner->indent_stack[scanner->indent_top]) {
            return LEX_ERROR;
        }
        return SCANNER_OK;
    }

    if (!scanner->first_token_seen) {
        if (spaces > 0) {
            return LEX_ERROR; // První příkaz v souboru nesmí být odsazený
        }
        scanner->first_token_seen = true;
    }

    int current_indent = scanner->indent_stack[scanner->indent_top];

    if (spaces > current_indent) {
        if (scanner->indent_top + 1 >= scanner->indent_capacity) {
            scanner->indent_capacity *= 2;
            int *tmp = (int *)realloc(scanner->indent_stack,
                                      sizeof(int) * scanner->indent_capacity);
            if (!tmp) {
                return INTERNAL_ERROR;
            }
            scanner->indent_stack = tmp;
        }
        scanner->indent_stack[++scanner->indent_top] = spaces;
        token->type = TOKEN_INDENT;
        token->line = scanner->line;
        *token_produced = true;
    } else if (spaces < current_indent) {
        while (scanner->indent_top > 0 &&
               scanner->indent_stack[scanner->indent_top] > spaces) {
            scanner->indent_top--;
            scanner->pending_dedents++;
        }
        if (scanner->indent_stack[scanner->indent_top] != spaces) {
            return LEX_ERROR;
        }
        if (scanner->pending_dedents > 0) {
            scanner->pending_dedents--;
            token->type = TOKEN_DEDENT;
            token->line = scanner->line;
            *token_produced = true;
        }
    }

    return SCANNER_OK;
}
/* Načte další token pomocí stavového automatu. */
int get_next_token(Scanner *scanner, Token *token)
{
    token_init(token);

    if (scanner->pending_dedents > 0) {
        scanner->pending_dedents--;
        token->type = TOKEN_DEDENT;
        token->line = scanner->line;
        return SCANNER_OK;
    }

    if (scanner->at_line_start) {
        bool produced = false;
        int res = handle_indentation(scanner, token, &produced);
        if (res != SCANNER_OK || produced) {
            return res;
        }
    }

    token->line = scanner->line;

    ScannerState state = STATE_START;
    int comment_depth = 0;
    bool comment_has_newline = false;
    StringBuffer buf;
    if (buf_init(&buf) != SCANNER_OK) {
        return INTERNAL_ERROR;
    }

    int c;
    while (true) {
        c = fgetc(scanner->source);

        switch (state) {
        case STATE_START:
            if (c == EOF) {
                buf_free(&buf);
                token->line = scanner->line;
                if (scanner->indent_top > 0) {
                    scanner->pending_dedents = scanner->indent_top - 1;
                    scanner->indent_top = 0;
                    token->type = TOKEN_DEDENT;
                    return SCANNER_OK;
                }
                token->type = TOKEN_EOF;
                return SCANNER_OK;
            }

            if (c == ' ' || c == '\t' || c == '\r') {
                continue;
            }

            if (c == '\n') {
                scanner->line++;
                scanner->at_line_start = true;
                if (scanner->paren_depth == 0) {
                    buf_free(&buf);
                    token->type = TOKEN_EOL;
                    return SCANNER_OK;
                }
                bool produced = false;
                int res = handle_indentation(scanner, token, &produced);
                if (res != SCANNER_OK) {
                    buf_free(&buf);
                    return res;
                }
                token->line = scanner->line;
                continue;
            }

            if (isalpha(c) || c == '_') {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_ID_OR_KW;
                break;
            }

            if (c == '0') {
                if (buf_append(&buf, '0') != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_ZERO;
                break;
            }

            if (c >= '1' && c <= '9') {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_INT;
                break;
            }

            switch (c) {
            case '(':
                scanner->paren_depth++;
                buf_free(&buf);
                token->type = TOKEN_LPAREN;
                return SCANNER_OK;
            case ')':
                if (scanner->paren_depth > 0) {
                    scanner->paren_depth--;
                }
                buf_free(&buf);
                token->type = TOKEN_RPAREN;
                return SCANNER_OK;
            case '+':
                buf_free(&buf);
                token->type = TOKEN_PLUS;
                return SCANNER_OK;
            case '-':
                buf_free(&buf);
                token->type = TOKEN_MINUS;
                return SCANNER_OK;
            case '*':
                buf_free(&buf);
                token->type = TOKEN_MUL;
                return SCANNER_OK;
            case ':':
                buf_free(&buf);
                token->type = TOKEN_COLON;
                return SCANNER_OK;
            case ',':
                buf_free(&buf);
                token->type = TOKEN_COMMA;
                return SCANNER_OK;
            case ';':
                buf_free(&buf);
                token->type = TOKEN_SEMICOLON;
                return SCANNER_OK;
            case '=':
                state = STATE_EQ;
                break;
            case '!':
                state = STATE_NOT;
                break;
            case '<':
                state = STATE_LT;
                break;
            case '>':
                state = STATE_GT;
                break;
            case '/':
                state = STATE_SLASH;
                break;
            case '@':
                state = STATE_AT;
                break;
            case '.':
                state = STATE_DOT;
                break;
            case '"':
                state = STATE_QUOTE_1;
                break;

            default:
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_ID_OR_KW:
            if (isalnum(c) || c == '_') {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
            } else {
                if (c != EOF) {
                    ungetc(c, scanner->source);
                }
                if (strcmp(buf.data, "_") == 0) {
                    buf_free(&buf);
                    return LEX_ERROR;
                }
                TokenType kw = check_keyword(buf.data);
                token->type = kw;
                if (kw == TOKEN_ID) {
                    token->value.str_val = buf.data;
                } else {
                    buf_free(&buf);
                }
                return SCANNER_OK;
            }
            break;

        case STATE_EQ:
            buf_free(&buf);
            if (c == '=') {
                token->type = TOKEN_EQ;
            } else {
                if (c != EOF) {
                    ungetc(c, scanner->source);
                }
                token->type = TOKEN_ASSIGN;
            }
            return SCANNER_OK;

        case STATE_NOT:
            buf_free(&buf);
            if (c == '=') {
                token->type = TOKEN_NEQ;
                return SCANNER_OK;
            }
            return LEX_ERROR;

        case STATE_LT:
            buf_free(&buf);
            if (c == '=') {
                token->type = TOKEN_LE;
            } else {
                if (c != EOF) {
                    ungetc(c, scanner->source);
                }
                token->type = TOKEN_LT;
            }
            return SCANNER_OK;

        case STATE_GT:
            buf_free(&buf);
            if (c == '=') {
                token->type = TOKEN_GE;
            } else {
                if (c != EOF) {
                    ungetc(c, scanner->source);
                }
                token->type = TOKEN_GT;
            }
            return SCANNER_OK;

        case STATE_SLASH:
            if (c == '/') {
                state = STATE_LINE_COMMENT;
            } else if (c == '*') {
                comment_depth = 1;
                comment_has_newline = false;
                state = STATE_BLOCK_COMMENT;
            } else {
                if (c != EOF) {
                    ungetc(c, scanner->source);
                }
                buf_free(&buf);
                token->type = TOKEN_DIV;
                return SCANNER_OK;
            }
            break;

         /*
         * AI (Gemini) – rekonstruovaný prompt:
         * doplň podporu vnořených blokových komentářů přes comment_depth a
         * ošetři navazující komentáře nebo konec řádku po víceřádkovém komentáři
         */

        case STATE_BLOCK_COMMENT:
            if (c == EOF) {
                buf_free(&buf);
                return LEX_ERROR;
            } else if (c == '\n') {
                scanner->line++;
                comment_has_newline = true;
            } else if (c == '/') {
                int next = fgetc(scanner->source);
                if (next == '*') {
                    comment_depth++;
                } else if (next != EOF) {
                    ungetc(next, scanner->source);
                }
            } else if (c == '*') {
                int next = fgetc(scanner->source);
                if (next == '/') {
                    comment_depth--;
                    if (comment_depth == 0) {
                        if (comment_has_newline) {
                            state = STATE_AFTER_ML_COMMENT;
                        } else {
                            state = STATE_START;
                        }
                    }
                } else if (next != EOF) {
                    ungetc(next, scanner->source);
                }
            }
            break;

        case STATE_AFTER_ML_COMMENT:
            if (c == ' ' || c == '\t' || c == '\r') {
                continue;
            } else if (c == '/') {
                int next = fgetc(scanner->source);
                if (next == '/') {
                    state = STATE_LINE_COMMENT;
                } else if (next == '*') {
                    comment_depth = 1;
                    comment_has_newline = true;
                    state = STATE_BLOCK_COMMENT;
                } else {
                    if (next != EOF) {
                        ungetc(next, scanner->source);
                    }
                    buf_free(&buf);
                    return LEX_ERROR;
                }
            } else if (c == '\n' || c == EOF) {
                if (c == '\n') {
                    scanner->line++;
                    scanner->at_line_start = true;
                }
                buf_free(&buf);
                if (scanner->paren_depth == 0) {
                    token->type = TOKEN_EOL;
                    return SCANNER_OK;
                }
                state = STATE_START;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_LINE_COMMENT:
            if (c == '\n' || c == EOF) {
                if (c == '\n') {
                    scanner->line++;
                    scanner->at_line_start = true;
                }
                buf_free(&buf);
                if (scanner->paren_depth == 0) {
                    token->type = TOKEN_EOL;
                    return SCANNER_OK;
                }
                state = STATE_START;
            }
            break;

        case STATE_AT:
            if (isalpha(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                while ((c = fgetc(scanner->source)) != EOF && isalnum(c)) {
                    if (buf_append(&buf, (char)c) != SCANNER_OK) {
                        buf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                }
                if (c != EOF) {
                    ungetc(c, scanner->source);
                }
                if (strcmp(buf.data, "main") == 0) {
                    buf_free(&buf);
                    token->type = TOKEN_AT_MAIN;
                    return SCANNER_OK;
                }
            }
            buf_free(&buf);
            return LEX_ERROR;
        case STATE_ZERO:
            if (c == '.') {
                if (buf_append(&buf, '.') != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_DOUBLE_DOT;
            } else if (c == 'e' || c == 'E') {
                if (buf_append(&buf, 'e') != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_EXP;
            } else if (c == 'd' || c == 'D') {
                state = STATE_DOUBLE_SUFFIX;
            } else if (isdigit(c) || c == '_' || isalpha(c)) {
                // Nenulový literál nesmí začínat nulou (např. 01, 0_1, 0f)
                buf_free(&buf);
                return LEX_ERROR;
            } else {
                if (c != EOF)
                    ungetc(c, scanner->source);
                return finish_number(&buf, token, false);
            }
            break;

        case STATE_INT:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
            } else if (c == '_') {
                state = STATE_INT_UNDERSCORE;
            } else if (c == '.') {
                if (buf_append(&buf, '.') != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_DOUBLE_DOT;
            } else if (c == 'e' || c == 'E') {
                if (buf_append(&buf, 'e') != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_EXP;
            } else if (c == 'd' || c == 'D') {
                state = STATE_DOUBLE_SUFFIX;
            } else if (isalpha(c)) {
                // Nepovolená přípona (např. 123L, 123f) nebo identifikátor nalepený na číslo
                buf_free(&buf);
                return LEX_ERROR;
            } else {
                if (c != EOF)
                    ungetc(c, scanner->source);
                return finish_number(&buf, token, false);
            }
            break;

        case STATE_INT_UNDERSCORE:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_INT;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_DOT:
            if (c == '*') {
                buf_free(&buf);
                token->type = TOKEN_DOT_STAR;
                return SCANNER_OK;
            } else if (isdigit(c)) {
                if (buf_append(&buf, '.') != SCANNER_OK ||
                    buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_DOUBLE_FRAC;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_DOUBLE_DOT:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_DOUBLE_FRAC;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_DOUBLE_FRAC:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
            } else if (c == '_') {
                state = STATE_FRAC_UNDERSCORE;
            } else if (c == 'e' || c == 'E') {
                if (buf_append(&buf, 'e') != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_EXP;
            } else if (c == 'd' || c == 'D') {
                state = STATE_DOUBLE_SUFFIX;
            } else if (isalpha(c) || c == '.') {
                buf_free(&buf);
                return LEX_ERROR;
            } else {
                if (c != EOF)
                    ungetc(c, scanner->source);
                return finish_number(&buf, token, true);
            }
            break;

        case STATE_FRAC_UNDERSCORE:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_DOUBLE_FRAC;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_EXP:
            if (c == '+' || c == '-') {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_EXP_SIGN;
            } else if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_EXP_NUM;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_EXP_SIGN:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_EXP_NUM;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_EXP_NUM:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
            } else if (c == '_') {
                state = STATE_EXP_UNDERSCORE;
            } else if (c == 'd' || c == 'D') {
                state = STATE_DOUBLE_SUFFIX;
            } else if (isalpha(c) || c == '.') {
                buf_free(&buf);
                return LEX_ERROR;
            } else {
                if (c != EOF)
                    ungetc(c, scanner->source);
                return finish_number(&buf, token, true);
            }
            break;

        case STATE_EXP_UNDERSCORE:
            if (isdigit(c)) {
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_EXP_NUM;
            } else {
                buf_free(&buf);
                return LEX_ERROR;
            }
            break;

        case STATE_DOUBLE_SUFFIX:
            if (isalnum(c) || c == '_' || c == '.') {
                buf_free(&buf);
                return LEX_ERROR;
            }
            if (c != EOF)
                ungetc(c, scanner->source);
            return finish_number(&buf, token, true);

        /*
         * AI (Gemini) – rekonstruovaný prompt:
         * oprav počítání řádků ve víceřádkových řetězcích, přidej kontrolu
         * rozsahu ASCII a ošetři řetězce končící čtyřmi a více uvozovkami
         */

        case STATE_QUOTE_1:

        case STATE_QUOTE_1:
            if (c == '"') {
                state = STATE_QUOTE_2;
            } else if (c == '\n' || c == EOF) {
                buf_free(&buf);
                return LEX_ERROR;
            } else if (c == '\\') {
                state = STATE_STRING_ESCAPE;
            } else {
                if (c < 32 || c > 126) {
                    buf_free(&buf);
                    return LEX_ERROR;
                }
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
                state = STATE_STRING;
            }
            break;

        case STATE_QUOTE_2:
            if (c == '"') {
                // Třetí uvozovka -> začíná víceřádkový řetězec """
                state = STATE_MULTILINE_STR;
            } else {
                // Byl to jen prázdný jednořádkový řetězec ""
                if (c != EOF)
                    ungetc(c, scanner->source);
                token->type = TOKEN_STRING_LIT;
                token->value.str_val = buf.data;
                return SCANNER_OK;
            }
            break;

        case STATE_STRING:
            if (c == '"') {
                token->type = TOKEN_STRING_LIT;
                token->value.str_val = buf.data;
                return SCANNER_OK;
            } else if (c == '\\') {
                state = STATE_STRING_ESCAPE;
            } else if (c == '\n' || c == EOF) {
                buf_free(&buf);
                return LEX_ERROR;
            } else {
                if (c < 32 || c > 126) {
                    buf_free(&buf);
                    return LEX_ERROR;
                }
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
            }
            break;

        case STATE_STRING_ESCAPE: {
            char escaped;
            switch (c) {
            case '\\':
                escaped = '\\';
                break;
            case '"':
                escaped = '"';
                break;
            case 'n':
                escaped = '\n';
                break;
            case 'r':
                escaped = '\r';
                break;
            case 't':
                escaped = '\t';
                break;
            default:
                buf_free(&buf);
                return LEX_ERROR;
            }
            if (buf_append(&buf, escaped) != SCANNER_OK) {
                buf_free(&buf);
                return INTERNAL_ERROR;
            }
            state = STATE_STRING;
            break;
        }

        case STATE_MULTILINE_STR:
            if (c == EOF) {
                buf_free(&buf);
                return LEX_ERROR;
            } else if (c == '"') {
                state = STATE_ML_QUOTE_1;
            } else {
                if (c == '\n') {
                    scanner->line++;
                } else if ((c < 32 && c != '\t' && c != '\r') || c > 126) {
                    buf_free(&buf);
                    return LEX_ERROR;
                }
                if (buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }
            }
            break;

        case STATE_ML_QUOTE_1:
            if (c == EOF) {
                buf_free(&buf);
                return LEX_ERROR;
            } else if (c == '"') {
                state = STATE_ML_QUOTE_2;
            } else {
                /* Ověří platnost znaku po první uvozovce. */
                if ((c < 32 && c != '\n' && c != '\t' && c != '\r') ||
                    c > 126) {
                    buf_free(&buf);
                    return LEX_ERROR;
                }

                if (c == '\n')
                    scanner->line++;

                if (buf_append(&buf, '"') != SCANNER_OK ||
                    buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }

                state = STATE_MULTILINE_STR;
            }
            break;

        case STATE_ML_QUOTE_2:
            if (c == EOF) {
                buf_free(&buf);
                return LEX_ERROR;
            } else if (c == '"') {
                int next = fgetc(scanner->source);

                if (next == '"') {
                    /* Další uvozovka patří do obsahu řetězce. */
                    ungetc(next, scanner->source);

                    if (buf_append(&buf, '"') != SCANNER_OK) {
                        buf_free(&buf);
                        return INTERNAL_ERROR;
                    }
                } else {
                    if (next != EOF) {
                        ungetc(next, scanner->source);
                    }

                    token->type = TOKEN_STRING_LIT;
                    token->value.str_val = buf.data;
                    return SCANNER_OK;
                }
            } else {
                /* Ověří platnost znaku po druhé uvozovce. */
                if ((c < 32 && c != '\n' && c != '\t' && c != '\r') ||
                    c > 126) {
                    buf_free(&buf);
                    return LEX_ERROR;
                }

                if (c == '\n')
                    scanner->line++;

                if (buf_append(&buf, '"') != SCANNER_OK ||
                    buf_append(&buf, '"') != SCANNER_OK ||
                    buf_append(&buf, (char)c) != SCANNER_OK) {
                    buf_free(&buf);
                    return INTERNAL_ERROR;
                }

                state = STATE_MULTILINE_STR;
            }
            break;
        }
    }
}

/*
 * AI (Gemini) – rekonstruovaný prompt:
 * napiš adaptér scanner_next_token kompatibilní s rozhraním ParserNextToken a
 * doplň číslo řádku při lexikální chybě
 */

/* Předá token parseru a při chybě doplní číslo řádku. */
int scanner_next_token(void *context, Token *out_token)
{
    if (!context || !out_token) {
        return INTERNAL_ERROR;
    }
    Scanner *scanner = (Scanner *)context;
    int status = get_next_token(scanner, out_token);
    if (status != SCANNER_OK) {
        out_token->line = scanner->line;
    }
    return status;
}