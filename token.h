#ifndef TOKEN_H
#define TOKEN_H

typedef enum {
    // Řízení struktury a konce řádků/souboru
    TOKEN_EOF,          // Konec souboru
    TOKEN_EOL,          // Konec řádku
    TOKEN_INDENT,       // Zvýšení odsazení
    TOKEN_DEDENT,       // Snížení odsazení

    // Identifikátory a literály
    TOKEN_ID,
    TOKEN_INT_LIT,
    TOKEN_DOUBLE_LIT,
    TOKEN_STRING_LIT,

    // Klíčová slova
    KW_DEF,
    KW_DO,
    KW_DOUBLE,
    KW_ELSE,
    KW_IF,
    KW_IMPORT,
    KW_INT,
    KW_RETURN,
    KW_STRING,
    KW_THEN,
    KW_UNIT,
    KW_VAL,
    KW_VAR,
    KW_WHILE,

    // Speciální konstrukce zadání
    TOKEN_AT_MAIN,
    TOKEN_DOT_STAR,

    // operátory
    TOKEN_PLUS,         // +
    TOKEN_MINUS,        // -
    TOKEN_MUL,          // *
    TOKEN_DIV,          // /
    TOKEN_ASSIGN,       // =
    TOKEN_EQ,           // ==
    TOKEN_NEQ,          // !=
    TOKEN_LT,           // <
    TOKEN_LE,           // <=
    TOKEN_GT,           // >
    TOKEN_GE,           // >=

    // Oddělovače a závorky
    TOKEN_LPAREN,       // (
    TOKEN_RPAREN,       // )
    TOKEN_COLON,        // :
    TOKEN_COMMA,        // ,
    TOKEN_SEMICOLON     // ;
} TokenType;

// Struktura pro jeden token
typedef struct {
    TokenType type;
    union {
        char *str_val;
        long long int_val;
        double double_val;
    } value;
    int line;
} Token;

/**
 * Inicializuje strukturu tokenu na výchozí hodnoty (TOKEN_EOF, NULL, řádek 1).
 * @param token Ukazatel na inicializovaný token.
 */
void token_init(Token *token);

/**
 * Uvolní dynamicky alokovanou paměť uvnitř tokenu (pro TOKEN_ID a TOKEN_STRING_LIT).
 * @param token Ukazatel na token určený k uvolnění.
 */
void token_free(Token *token);

/**
 * Převede hodnotu výčtového typu TokenType na textový řetězec pro ladění.
 * @param type Typ tokenu.
 * @return Konstantní řetězec s názvem typu tokenu.
 */
const char *token_type_to_str(TokenType type);

#endif