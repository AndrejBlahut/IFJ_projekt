#ifndef TEST_UTILS_H
#define TEST_UTILS_H

#include "../scanner.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

extern int tests_passed;
extern int tests_failed;

static inline void assert_status(const char *name, const char *code, int expected_status) {
    FILE *tmp = tmpfile();
    if (!tmp) {
        tests_failed++;
        return;
    }
    fputs(code, tmp);
    rewind(tmp);

    Scanner scanner;
    scanner_init(&scanner, tmp);

    Token tok;
    int status;
    while ((status = get_next_token(&scanner, &tok)) == SCANNER_OK) {
        TokenType t = tok.type;
        token_free(&tok);
        if (t == TOKEN_EOF) break;
    }

    scanner_free(&scanner);
    fclose(tmp);

    if (status == expected_status) {
        printf("[OK]    %s\n", name);
        tests_passed++;
    } else {
        printf("[CHYBA] %s (ocekavan kod %d, vracen %d)\n", name, expected_status, status);
        tests_failed++;
    }
}

// Ověří přesnou posloupnost očekávaných typů tokenů až do TOKEN_EOF
static inline void assert_sequence(const char *name, const char *code, const TokenType *expected, int count) {
    FILE *tmp = tmpfile();
    if (!tmp) {
        tests_failed++;
        return;
    }
    fputs(code, tmp);
    rewind(tmp);

    Scanner scanner;
    scanner_init(&scanner, tmp);

    Token tok;
    token_init(&tok);
    bool ok = true;
    int i = 0;
    int last_status = SCANNER_OK;

    for (i = 0; i < count; i++) {
        last_status = get_next_token(&scanner, &tok);
        if (last_status != SCANNER_OK || tok.type != expected[i]) {
            ok = false;
            token_free(&tok);
            break;
        }
        token_free(&tok);
    }

    scanner_free(&scanner);
    fclose(tmp);

    if (ok) {
        printf("[OK]    %s\n", name);
        tests_passed++;
    } else {
        printf("[CHYBA] %s (pozice %d: status=%d, ocekavan %s, vracen %s)\n",
               name, i, last_status, token_type_to_str(expected[i]), token_type_to_str(tok.type));
        tests_failed++;
    }
}


// Ověří jeden token typu Int včetně jeho číselné hodnoty
static inline void assert_int_val(const char *name, const char *code, long long expected_val) {
    FILE *tmp = tmpfile();
    if (!tmp) { tests_failed++; return; }
    fputs(code, tmp);
    rewind(tmp);

    Scanner scanner;
    scanner_init(&scanner, tmp);
    Token tok;
    int status = get_next_token(&scanner, &tok);

    bool ok = (status == SCANNER_OK && tok.type == TOKEN_INT_LIT && tok.value.int_val == expected_val);
    token_free(&tok);
    scanner_free(&scanner);
    fclose(tmp);

    if (ok) { printf("[OK]    %s\n", name); tests_passed++; }
    else    { printf("[CHYBA] %s\n", name); tests_failed++; }
}

// Ověří jeden token typu Double včetně jeho desetinné hodnoty (s malou tolerancí)
static inline void assert_double_val(const char *name, const char *code, double expected_val) {
    FILE *tmp = tmpfile();
    if (!tmp) { tests_failed++; return; }
    fputs(code, tmp);
    rewind(tmp);

    Scanner scanner;
    scanner_init(&scanner, tmp);
    Token tok;
    int status = get_next_token(&scanner, &tok);

    double diff = tok.value.double_val - expected_val;
    if (diff < 0) diff = -diff;

    bool ok = (status == SCANNER_OK && tok.type == TOKEN_DOUBLE_LIT && diff < 1e-9);
    token_free(&tok);
    scanner_free(&scanner);
    fclose(tmp);

    if (ok) { printf("[OK]    %s\n", name); tests_passed++; }
    else    { printf("[CHYBA] %s\n", name); tests_failed++; }
}

// Ověří jeden řetězcový literál (včetně vyhodnocených escape sekvencí)
static inline void assert_str_val(const char *name, const char *code, const char *expected_str) {
    FILE *tmp = tmpfile();
    if (!tmp) { tests_failed++; return; }
    fputs(code, tmp);
    rewind(tmp);

    Scanner scanner;
    scanner_init(&scanner, tmp);
    Token tok;
    int status = get_next_token(&scanner, &tok);

    bool ok = (status == SCANNER_OK && tok.type == TOKEN_STRING_LIT &&
               tok.value.str_val != NULL && strcmp(tok.value.str_val, expected_str) == 0);
    token_free(&tok);
    scanner_free(&scanner);
    fclose(tmp);

    if (ok) { printf("[OK]    %s\n", name); tests_passed++; }
    else    { printf("[CHYBA] %s\n", name); tests_failed++; }
}


#endif // TEST_UTILS_H
