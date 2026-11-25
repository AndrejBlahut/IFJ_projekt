/*
 * Ověřuje generování rámců, volání funkcí a řídicích instrukcí.
 * Testuje rekurzivní faktoriál, podmínky if/else, cykly while,
 * práci se zásobníkem, skoky a jedinečnost pomocných návěští.
 * Kontroluje také odmítání neplatných operandů a názvů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování rámců, volání funkcí a
 * řídicích instrukcí. Testuje rekurzivní faktoriál, podmínky if/else, cykly
 * while, práci se zásobníkem, skoky a jedinečnost pomocných návěští.
 * Kontroluje také odmítání neplatných operandů a názvů. použij třeba
 * generator_emit_header, generator_emit_defvar, generator_emit_createframe.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <string.h>

/* Vygeneruje program pro výpočet faktoriálu pomocí rekurzivního volání. */
static void emit_factorial(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "n") != 0 ||
        generator_emit_move(generator, "TF@n", "int@5") != 0 ||
        generator_emit_call(generator, "factorial") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_label(generator, "factorial") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_defvar(generator, "LF", "next_n") != 0 ||
        generator_emit_defvar(generator, "LF", "recursive_result") != 0 ||
        generator_emit_jumpifeq(generator, "factorial_base", "LF@n", "int@0") !=
            0 ||
        generator_emit_sub(generator, "LF@next_n", "LF@n", "int@1") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "n") != 0 ||
        generator_emit_move(generator, "TF@n", "LF@next_n") != 0 ||
        generator_emit_call(generator, "factorial") != 0 ||
        generator_emit_pops(generator, "LF@recursive_result") != 0 ||
        generator_emit_mul(generator, "LF@result", "LF@n",
                           "LF@recursive_result") != 0 ||
        generator_emit_jump(generator, "factorial_end") != 0 ||
        generator_emit_label(generator, "factorial_base") != 0 ||
        generator_emit_move(generator, "LF@result", "int@1") != 0 ||
        generator_emit_label(generator, "factorial_end") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        generator_test_fail("generovani faktorialu selhalo");
    }
}

/* Vygeneruje jednoduchý cyklus while s výpisem hodnot od 0 do 2. */
static void emit_while_program(Generator *generator)
{
    char start_label[32];
    char end_label[32];

    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "i") != 0 ||
        generator_emit_defvar(generator, "GF", "condition") != 0 ||
        generator_emit_move(generator, "GF@i", "int@0") != 0 ||
        generator_emit_while_begin(generator, start_label, sizeof(start_label),
                                   end_label, sizeof(end_label)) != 0 ||
        generator_emit_lt(generator, "GF@condition", "GF@i", "int@3") != 0 ||
        generator_emit_while_condition(generator, "GF@condition", end_label) !=
            0 ||
        generator_emit_write(generator, "GF@i") != 0 ||
        generator_emit_add(generator, "GF@i", "GF@i", "int@1") != 0 ||
        generator_emit_while_end(generator, start_label, end_label) != 0 ||
        generator_emit_exit(generator, "int@0") != 0) {
        generator_test_fail("generovani while programu selhalo");
    }
}

int main(void)
{
    static const char factorial_expected[] =
        ".IFJcode26\nDEFVAR GF@result\nCREATEFRAME\nDEFVAR TF@n\n"
        "MOVE TF@n int@5\nCALL factorial\nPOPS GF@result\nWRITE GF@result\n"
        "EXIT int@0\nLABEL factorial\nPUSHFRAME\nDEFVAR LF@result\n"
        "DEFVAR LF@next_n\nDEFVAR LF@recursive_result\n"
        "JUMPIFEQ factorial_base LF@n int@0\nSUB LF@next_n LF@n int@1\n"
        "CREATEFRAME\nDEFVAR TF@n\nMOVE TF@n LF@next_n\nCALL factorial\n"
        "POPS LF@recursive_result\nMUL LF@result LF@n LF@recursive_result\n"
        "JUMP factorial_end\nLABEL factorial_base\nMOVE LF@result int@1\n"
        "LABEL factorial_end\nPUSHS LF@result\nPOPFRAME\nRETURN\n";

    static const char if_expected[] =
        "JUMPIFEQ %label0 bool@true bool@false\nWRITE string@then\n"
        "JUMP %label1\nLABEL %label0\nWRITE string@else\nLABEL %label1\n";

    static const char while_expected[] =
        "LABEL %label0\nJUMPIFEQ %label1 bool@true bool@false\n"
        "JUMP %label0\nLABEL %label1\n";

    static const char while_program_expected[] =
        ".IFJcode26\nDEFVAR GF@i\nDEFVAR GF@condition\nMOVE GF@i int@0\n"
        "LABEL %label0\nLT GF@condition GF@i int@3\n"
        "JUMPIFEQ %label1 GF@condition bool@false\nWRITE GF@i\n"
        "ADD GF@i GF@i int@1\nJUMP %label0\nLABEL %label1\nEXIT int@0\n";

    static const char stack_program_expected[] =
        ".IFJcode26\nDEFVAR GF@result\nCREATEFRAME\nDEFVAR TF@arg0\n"
        "MOVE TF@arg0 int@41\nCALL increment\nPOPS GF@result\nWRITE GF@result\n"
        "EXIT int@0\nLABEL increment\nPUSHFRAME\nDEFVAR LF@result\n"
        "ADD LF@result LF@arg0 int@1\nPUSHS LF@result\nPOPFRAME\nRETURN\n";

    static const char frame_call_expected[] =
        "CREATEFRAME\nCALL function_body\nPUSHFRAME\nPOPFRAME\nRETURN\n";

    static const char jump_expected[] =
        "LABEL branch_start\nJUMP branch_end\n"
        "JUMPIFEQ branch_equal int@1 int@1\n"
        "JUMPIFNEQ branch_start bool@true bool@false\n"
        "LABEL branch_equal\nLABEL branch_end\n";

    Generator generator;
    FILE *file;
    char temporary[32];
    char label[32];

    /* Ověří práci s rámci, aritmetikou a generování jedinečných názvů. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0) {
        generator_test_fail("tmpfile nebo inicializace selhaly");
    }

    if (generator_emit_createframe(&generator) != 0 ||
        generator_emit_pushframe(&generator) != 0 ||
        generator_emit_defvar(&generator, "LF", "value") != 0 ||
        generator_emit_add(&generator, "LF@value", "int@1", "int@2") != 0 ||
        generator_emit_popframe(&generator) != 0 ||
        generator_make_temporary(&generator, temporary, sizeof(temporary)) !=
            0 ||
        generator_make_label(&generator, label, sizeof(label)) != 0) {
        generator_test_fail("frame nebo ridici instrukce selhaly");
    }

    generator_test_expect_text(file, "CREATEFRAME\nPUSHFRAME\nDEFVAR LF@value\n"
                                     "ADD LF@value int@1 int@2\nPOPFRAME\n");

    if (strcmp(temporary, "%tmp0") != 0 || strcmp(label, "%label0") != 0) {
        generator_test_fail("generovani pomocnych jmen selhalo");
    }

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří přesnou podobu programu pro rekurzivní výpočet faktoriálu. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0) {
        generator_test_fail("tmpfile nebo inicializace selhaly");
    }

    emit_factorial(&generator);
    generator_test_expect_text(file, factorial_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří generování větví if/else a příslušných návěští. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_if_begin(&generator, "bool@true", temporary,
                                sizeof(temporary), label, sizeof(label)) != 0 ||
        generator_emit_write_string(&generator, "then", 4) != 0 ||
        generator_emit_if_else(&generator, temporary, label) != 0 ||
        generator_emit_write_string(&generator, "else", 4) != 0 ||
        generator_emit_if_end(&generator, label) != 0) {
        generator_test_fail("generovani if/else selhalo");
    }

    generator_test_expect_text(file, if_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří generování začátku, podmínky a konce cyklu while. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_while_begin(&generator, temporary, sizeof(temporary),
                                   label, sizeof(label)) != 0 ||
        generator_emit_while_condition(&generator, "bool@true", label) != 0 ||
        generator_emit_while_end(&generator, temporary, label) != 0) {
        generator_test_fail("generovani while selhalo");
    }

    generator_test_expect_text(file, while_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří celý program s cyklem while a jeho skoky. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0) {
        generator_test_fail("tmpfile nebo inicializace selhaly");
    }

    emit_while_program(&generator);
    generator_test_expect_text(file, while_program_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří předání argumentu, návratovou hodnotu a zásobníkové instrukce. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_header(&generator) != 0 ||
        generator_emit_defvar(&generator, "GF", "result") != 0 ||
        generator_emit_createframe(&generator) != 0 ||
        generator_emit_defvar(&generator, "TF", "arg0") != 0 ||
        generator_emit_move(&generator, "TF@arg0", "int@41") != 0 ||
        generator_emit_call(&generator, "increment") != 0 ||
        generator_emit_pops(&generator, "GF@result") != 0 ||
        generator_emit_write(&generator, "GF@result") != 0 ||
        generator_emit_exit(&generator, "int@0") != 0 ||
        generator_emit_label(&generator, "increment") != 0 ||
        generator_emit_pushframe(&generator) != 0 ||
        generator_emit_defvar(&generator, "LF", "result") != 0 ||
        generator_emit_add(&generator, "LF@result", "LF@arg0", "int@1") != 0 ||
        generator_emit_pushs(&generator, "LF@result") != 0 ||
        generator_emit_popframe(&generator) != 0 ||
        generator_emit_return(&generator) != 0) {
        generator_test_fail("synteticky program se zasobnikem selhal");
    }

    generator_test_expect_text(file, stack_program_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří volání funkce a instrukce pro práci s rámci. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_createframe(&generator) != 0 ||
        generator_emit_call(&generator, "function_body") != 0 ||
        generator_emit_pushframe(&generator) != 0 ||
        generator_emit_popframe(&generator) != 0 ||
        generator_emit_return(&generator) != 0) {
        generator_test_fail("generovani ramcu a volani funkce selhalo");
    }

    generator_test_expect_text(file, frame_call_expected);

    /* Ověří odmítnutí neplatných cílů volání funkce. */
    generator_test_expect_failure(
        generator_emit_call(&generator, "GF@function"),
        "dynamicky cil CALL byl prijat");

    generator_test_expect_failure(
        generator_emit_call(&generator, "invalid.label"),
        "neplatne navesti CALL bylo prijato");

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří návěští a podmíněné i nepodmíněné skoky. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_label(&generator, "branch_start") != 0 ||
        generator_emit_jump(&generator, "branch_end") != 0 ||
        generator_emit_jumpifeq(&generator, "branch_equal", "int@1", "int@1") !=
            0 ||
        generator_emit_jumpifneq(&generator, "branch_start", "bool@true",
                                 "bool@false") != 0 ||
        generator_emit_label(&generator, "branch_equal") != 0 ||
        generator_emit_label(&generator, "branch_end") != 0) {
        generator_test_fail("generovani skokovych instrukci selhalo");
    }

    generator_test_expect_text(file, jump_expected);

    /* Ověří odmítnutí neplatných návěští a operandů skoků. */
    generator_test_expect_failure(generator_emit_label(&generator, "1invalid"),
                                  "neplatne LABEL bylo prijato");

    generator_test_expect_failure(generator_emit_jump(&generator, "GF@target"),
                                  "dynamicky cil JUMP byl prijat");

    generator_test_expect_failure(
        generator_emit_jumpifeq(&generator, "branch_start", "unknown@value",
                                "int@1"),
        "neplatny symbol JUMPIFEQ byl prijat");

    generator_test_expect_failure(
        generator_emit_jumpifneq(&generator, "bad.label", "int@1", "int@2"),
        "neplatne navesti JUMPIFNEQ bylo prijato");

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří odmítnutí neplatných podmínek v if a while. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0) {
        generator_test_fail("tmpfile nebo inicializace selhaly");
    }

    generator_test_expect_failure(
        generator_emit_if_begin(&generator, "unknown@value", temporary,
                                sizeof(temporary), label, sizeof(label)),
        "neplatna podminka if byla prijata");

    if (generator_emit_while_begin(&generator, temporary, sizeof(temporary),
                                   label, sizeof(label)) != 0) {
        generator_test_fail("platny zacatek while byl odmitnut");
    }

    generator_test_expect_failure(
        generator_emit_while_condition(&generator, "unknown@value", label),
        "neplatna podminka while byla prijata");

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří jedinečnost návěští napříč konstrukcemi if a while. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0) {
        generator_test_fail("tmpfile nebo inicializace selhaly");
    }

    {
        char first_else[32];
        char first_end[32];
        char second_start[32];
        char second_end[32];
        char third_else[32];
        char third_end[32];

        if (generator_emit_if_begin(&generator, "bool@true", first_else,
                                    sizeof(first_else), first_end,
                                    sizeof(first_end)) != 0 ||
            generator_emit_if_end(&generator, first_end) != 0 ||
            generator_emit_while_begin(&generator, second_start,
                                       sizeof(second_start), second_end,
                                       sizeof(second_end)) != 0 ||
            generator_emit_while_end(&generator, second_start, second_end) !=
                0 ||
            generator_emit_if_begin(&generator, "bool@false", third_else,
                                    sizeof(third_else), third_end,
                                    sizeof(third_end)) != 0 ||
            strcmp(first_else, first_end) == 0 ||
            strcmp(first_else, second_start) == 0 ||
            strcmp(first_else, second_end) == 0 ||
            strcmp(first_else, third_else) == 0 ||
            strcmp(first_else, third_end) == 0 ||
            strcmp(first_end, second_start) == 0 ||
            strcmp(first_end, second_end) == 0 ||
            strcmp(first_end, third_else) == 0 ||
            strcmp(first_end, third_end) == 0 ||
            strcmp(second_start, second_end) == 0 ||
            strcmp(second_start, third_else) == 0 ||
            strcmp(second_start, third_end) == 0 ||
            strcmp(second_end, third_else) == 0 ||
            strcmp(second_end, third_end) == 0 ||
            strcmp(third_else, third_end) == 0) {
            generator_test_fail("navesti if/else a while nejsou unikatni");
        }
    }

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    puts("test_generator_frames: OK");
    return 0;
}
