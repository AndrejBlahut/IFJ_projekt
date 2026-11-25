/*
 * Obsahuje společné pomocné funkce pro testování generátoru IFJcode26.
 * Zajišťuje hlášení chyb, porovnání vygenerovaného textu
 * s očekávaným výstupem a kontrolu neúspěšných operací.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav pomocné testovací rozhraní v C: Obsahuje společné pomocné funkce
 * pro testování generátoru IFJcode26. Zajišťuje hlášení chyb, porovnání
 * vygenerovaného textu s očekávaným výstupem a kontrolu neúspěšných operací.
 */
#include "generator_test_common.h"

#include <stdlib.h>
#include <string.h>

/* Vypíše chybovou zprávu a ukončí test s neúspěšným výsledkem. */
void generator_test_fail(const char *message)
{
    fprintf(stderr, "generator test: %s\n", message);
    exit(EXIT_FAILURE);
}

/* Porovná obsah souboru s očekávaným textem. */
void generator_test_expect_text(FILE *file, const char *expected)
{
    char buffer[4096];
    size_t length;

    /* Ověří vstupní hodnoty a přesune se na začátek souboru. */
    if (file == NULL || expected == NULL || fseek(file, 0, SEEK_SET) != 0) {
        generator_test_fail("fseek selhal");
    }

    /* Načte vygenerovaný text do paměti. */
    length = fread(buffer, 1, sizeof(buffer) - 1, file);

    if (ferror(file)) {
        generator_test_fail("fread selhal");
    }

    buffer[length] = '\0';

    /* Při neshodě vypíše očekávaný i skutečný výstup. */
    if (strcmp(buffer, expected) != 0) {
        fprintf(stderr, "Ocekavano:\n%s\nZiskano:\n%s\n", expected, buffer);
        generator_test_fail("vygenerovany text neodpovida");
    }
}

/* Ověří, že testovaná operace správně skončila chybou. */
void generator_test_expect_failure(int result, const char *message)
{
    if (result == 0) {
        generator_test_fail(message);
    }
}
