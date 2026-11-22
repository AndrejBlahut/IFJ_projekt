#include "../scanner.h"
#include <stdio.h>
#include <inttypes.h> 

int main(void) {
    Scanner scanner;
    if (scanner_init(&scanner, stdin) != SCANNER_OK) {
        fprintf(stderr, "Interni chyba pri inicializaci scanneru.\n");
        return INTERNAL_ERROR;
    }

    Token token;
    int status;

    while ((status = get_next_token(&scanner, &token)) == SCANNER_OK) {
        printf("Radek %2d: %-16s", token.line, token_type_to_str(token.type));

        if (token.type == TOKEN_ID || token.type == TOKEN_STRING_LIT) {
            printf(" -> \"%s\"", token.value.str_val);
        } else if (token.type == TOKEN_INT_LIT) {
            printf(" -> %" PRId64, token.value.int_val); // 2. Použij PRId64 místo %lld
        } else if (token.type == TOKEN_DOUBLE_LIT) {
            printf(" -> %g", token.value.double_val);
        }
        printf("\n");

        TokenType current_type = token.type;
        token_free(&token);

        if (current_type == TOKEN_EOF) {
            break;
        }
    }

    if (status != SCANNER_OK) {
        fprintf(stderr, "Lexikalni chyba (kod %d) na radku %d.\n", status, scanner.line);
    }

    scanner_free(&scanner);
    return status;
}
