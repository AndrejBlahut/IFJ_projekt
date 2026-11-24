
#include "token.h"
#include <stdlib.h>

//Inicializuje strukturu tokenu na výchozí hodnoty
void token_init(Token *token) {
    if (token == NULL) {
        return;
    }
    token->type = TOKEN_EOF;
    token->value.str_val = NULL;
    token->line = 1;
}
// Uvolní dynamicky alokovanou paměť uvnitř tokenu
void token_free(Token *token) {
    if (token == NULL) {
        return;
    }

    // Paměť alokujeme pouze pro identifikátory a literály
    if (token->type == TOKEN_ID || token->type == TOKEN_STRING_LIT) {
        free(token->value.str_val);
        token->value.str_val = NULL;
    }
}

// Převede hodnotu TokenType textový řetězec
const char *token_type_to_str(TokenType type) {
    switch (type) {
        case TOKEN_EOF:        return "TOKEN_EOF";
        case TOKEN_EOL:        return "TOKEN_EOL";
        case TOKEN_INDENT:     return "TOKEN_INDENT";
        case TOKEN_DEDENT:     return "TOKEN_DEDENT";
        case TOKEN_ID:         return "TOKEN_ID";
        case TOKEN_INT_LIT:    return "TOKEN_INT_LIT";
        case TOKEN_DOUBLE_LIT: return "TOKEN_DOUBLE_LIT";
        case TOKEN_STRING_LIT: return "TOKEN_STRING_LIT";
        case KW_DEF:           return "KW_DEF";
        case KW_DO:            return "KW_DO";
        case KW_DOUBLE:        return "KW_DOUBLE";
        case KW_ELSE:          return "KW_ELSE";
        case KW_IF:            return "KW_IF";
        case KW_IMPORT:        return "KW_IMPORT";
        case KW_INT:           return "KW_INT";
        case KW_RETURN:        return "KW_RETURN";
        case KW_STRING:        return "KW_STRING";
        case KW_THEN:          return "KW_THEN";
        case KW_UNIT:          return "KW_UNIT";
        case KW_VAL:           return "KW_VAL";
        case KW_VAR:           return "KW_VAR";
        case KW_WHILE:         return "KW_WHILE";
        case TOKEN_AT_MAIN:    return "TOKEN_AT_MAIN";
        case TOKEN_DOT_STAR:   return "TOKEN_DOT_STAR";
        case TOKEN_PLUS:       return "TOKEN_PLUS";
        case TOKEN_MINUS:      return "TOKEN_MINUS";
        case TOKEN_MUL:        return "TOKEN_MUL";
        case TOKEN_DIV:        return "TOKEN_DIV";
        case TOKEN_ASSIGN:     return "TOKEN_ASSIGN";
        case TOKEN_EQ:         return "TOKEN_EQ";
        case TOKEN_NEQ:        return "TOKEN_NEQ";
        case TOKEN_LT:         return "TOKEN_LT";
        case TOKEN_LE:         return "TOKEN_LE";
        case TOKEN_GT:         return "TOKEN_GT";
        case TOKEN_GE:         return "TOKEN_GE";
        case TOKEN_LPAREN:     return "TOKEN_LPAREN";
        case TOKEN_RPAREN:     return "TOKEN_RPAREN";
        case TOKEN_COLON:      return "TOKEN_COLON";
        case TOKEN_COMMA:      return "TOKEN_COMMA";
        case TOKEN_SEMICOLON:  return "TOKEN_SEMICOLON";
        default:               return "UNKNOWN_TOKEN";
    }
} 
