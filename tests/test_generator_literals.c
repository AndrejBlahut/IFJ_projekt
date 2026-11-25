/*
 * Ověřuje správné formátování celočíselných a desetinných literálů.
 * Testuje převod čísel do formátu IFJcode26 a escapování
 * speciálních znaků v řetězcových konstantách.
 * Kontroluje také odmítnutí neplatného řetězcového literálu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje správné formátování celočíselných a
 * desetinných literálů. Testuje převod čísel do formátu IFJcode26 a
 * escapování speciálních znaků v řetězcových konstantách. Kontroluje také
 * odmítnutí neplatného řetězcového literálu. použij třeba
 * generator_format_int_literal, generator_format_float_literal,
 * generator_init.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static const char input[] = {'A', '\n', '#', '\\', '\t', '\0'};
    static const char expected[] = "string@A\\010\\035\\092\\009\\000";
    char integer[64];
    char floating[64];
    Generator generator;
    FILE *file;

    /* Ověří formátování kladných, záporných a nulových čísel. */
    if (generator_format_int_literal(integer, sizeof(integer), 0) != 0 ||
        strcmp(integer, "int@0") != 0 ||
        generator_format_int_literal(integer, sizeof(integer), -5) != 0 ||
        strcmp(integer, "int@-5") != 0 ||
        generator_format_int_literal(integer, sizeof(integer), 100) != 0 ||
        strcmp(integer, "int@100") != 0 ||
        generator_format_float_literal(floating, sizeof(floating), 0.0) != 0 ||
        strcmp(floating, "float@0x0p+0") != 0 ||
        generator_format_float_literal(floating, sizeof(floating), -2.5) != 0 ||
        strcmp(floating, "float@-0x1.4p+1") != 0) {
        generator_test_fail("formatovani literalu selhalo");
    }

    /* Ověří escapování speciálních znaků v řetězcovém literálu. */
    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_string_constant(&generator, input, sizeof(input)) != 0) {
        generator_test_fail("generovani String literalu selhalo");
    }

    /* Porovná vygenerovaný řetězec s očekávaným výstupem. */
    generator_test_expect_text(file, expected);

    /* Ověří, že generátor odmítne neplatný řetězcový literál. */
    generator_test_expect_failure(
        generator_emit_string_constant(&generator, NULL, 0),
        "NULL String literal byl prijat");

    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    puts("test_generator_literals: OK");
    return 0;
}
