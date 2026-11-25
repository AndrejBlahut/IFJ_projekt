/*
 * Ověřuje generování programu s vestavěnou funkcí strLength.
 * Testuje předání řetězcového argumentu, získání návratové
 * hodnoty a její výpis pomocí instrukce WRITE.
 * Vygenerovaný IFJcode26 ukládá pro spuštění v interpretu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování programu s vestavěnou
 * funkcí strLength. Testuje předání řetězcového argumentu, získání návratové
 * hodnoty a její výpis pomocí instrukce WRITE. Vygenerovaný IFJcode26 ukládá
 * pro spuštění v interpretu. použij třeba generator_init,
 * generator_emit_header, generator_emit_createframe.
 */
#include "../generator.h"

#include <stdio.h>

int main(void)
{
    Generator generator;

    /* Otevře soubor pro uložení vygenerovaného programu. */
    FILE *output = fopen("build/tests/generated_builtin.ifjcode26", "w");

    if (output == NULL) {
        fprintf(stderr, "Nelze otevrit vystupni soubor\n");
        return 1;
    }

    /* Inicializuje generátor s otevřeným výstupním souborem. */
    if (generator_init(&generator, output) != 0) {
        fclose(output);
        return 1;
    }

    /*
     * Vygeneruje program:
     *
     * main:
     *   result = strLength("ahoj")
     *   WRITE result
     *
     * Očekávaný výsledek po spuštění v interpretu: 4
     */
    if (generator_emit_header(&generator) != 0 ||
        generator_emit_createframe(&generator) != 0 ||
        generator_emit_call(&generator, "%main") != 0 ||
        generator_emit_exit(&generator, "int@0") != 0 ||

        generator_emit_builtin_strlen(&generator) != 0 ||

        generator_emit_label(&generator, "%main") != 0 ||
        generator_emit_pushframe(&generator) != 0 ||

        generator_emit_createframe(&generator) != 0 ||
        generator_emit_defvar(&generator, "TF", "arg0") != 0 ||
        generator_emit_move(&generator, "TF@arg0", "string@ahoj") != 0 ||

        generator_emit_call(&generator, "%builtin_strLength") != 0 ||

        generator_emit_defvar(&generator, "LF", "result") != 0 ||
        generator_emit_pops(&generator, "LF@result") != 0 ||

        generator_emit_write(&generator, "LF@result") != 0 ||
        generator_emit_popframe(&generator) != 0 ||
        generator_emit_return(&generator) != 0) {

        fprintf(stderr, "Chyba generovani IFJcode26\n");
        generator_destroy(&generator);
        fclose(output);
        return 1;
    }

    /* Uvolní prostředky generátoru po úspěšném generování. */
    generator_destroy(&generator);

    /* Uzavře soubor s vygenerovaným programem. */
    if (fclose(output) != 0) {
        return 1;
    }

    puts("test_generator_builtin_runtime: OK");
    return 0;
}
