/*
 * Společné pomocné funkce pro testování generátoru IFJcode26.
 * Umožňují hlásit chyby, porovnávat vygenerovaný výstup
 * a ověřovat správné odmítnutí neplatných vstupů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav pomocné testovací rozhraní v C: Společné pomocné funkce pro
 * testování generátoru IFJcode26. Umožňují hlásit chyby, porovnávat
 * vygenerovaný výstup a ověřovat správné odmítnutí neplatných vstupů.
 */
#ifndef GENERATOR_TEST_COMMON_H
#define GENERATOR_TEST_COMMON_H

#include <stdio.h>

/* Vypíše chybovou zprávu a ukončí neúspěšný test. */
void generator_test_fail(const char *message);

/* Porovná obsah výstupního souboru s očekávaným textem. */
void generator_test_expect_text(FILE *file, const char *expected);

/* Ověří, že testovaná operace skončila chybou. */
void generator_test_expect_failure(int result, const char *message);

#endif
