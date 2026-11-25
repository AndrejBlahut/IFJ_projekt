/*
 * Ověřuje generování základních instrukcí jazyka IFJcode26.
 * Testuje typové a konverzní instrukce, práci s řetězci,
 * aritmetické a logické operace i zásobník.
 * Kontroluje správný výstup a odmítání neplatných operandů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování základních instrukcí
 * jazyka IFJcode26. Testuje typové a konverzní instrukce, práci s řetězci,
 * aritmetické a logické operace i zásobník. Kontroluje správný výstup a
 * odmítání neplatných operandů. použij třeba generator_init,
 * generator_emit_header, generator_emit_defvar.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <string.h>

/* Ověří generování jednoduchého programu s deklarací a výpisem hodnoty. */
static void check_basic(void)
{
    static const char expected[] =
        ".IFJcode26\nDEFVAR GF@result\nMOVE GF@result int@2\nWRITE "
        "GF@result\nWRITE string@\\010\nEXIT int@0\n";
    Generator generator;
    FILE *file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_header(&generator) != 0 ||
        generator_emit_defvar(&generator, "GF", "result") != 0 ||
        generator_emit_move(&generator, "GF@result", "int@2") != 0 ||
        generator_emit_write(&generator, "GF@result") != 0 ||
        generator_emit_write_string(&generator, "\n", 1) != 0 ||
        generator_emit_exit(&generator, "int@0") != 0) {
        generator_test_fail("generovani zakladniho programu selhalo");
    }

    generator_test_expect_text(file, expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");
}

/* Ověří typové instrukce TYPE, ISINT a změnu znaku pomocí SETCHAR. */
static void check_type_and_character(void)
{
    static const char expected[] =
        "TYPE GF@type int@42\nISINT LF@is_int float@0x1.0p+0\n"
        "SETCHAR TF@text int@1 string@X\nTYPE GF@type LF@value\n"
        "ISINT LF@is_int GF@number\nSETCHAR TF@text GF@index LF@replacement\n";

    Generator generator;
    FILE *file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0)
        generator_test_fail("tmpfile nebo inicializace selhaly");

    /* Ověří odmítnutí NULL hodnot a neplatných operandů. */
    generator_test_expect_failure(
        generator_emit_type(&generator, NULL, "int@42"),
        "NULL cil TYPE byl prijat");
    generator_test_expect_failure(
        generator_emit_type(&generator, "GF@type", NULL),
        "NULL symbol TYPE byl prijat");
    generator_test_expect_failure(
        generator_emit_isint(&generator, NULL, "int@42"),
        "NULL cil ISINT byl prijat");
    generator_test_expect_failure(
        generator_emit_isint(&generator, "LF@is_int", NULL),
        "NULL symbol ISINT byl prijat");
    generator_test_expect_failure(
        generator_emit_setchar(&generator, NULL, "int@1", "string@X"),
        "NULL cil SETCHAR byl prijat");
    generator_test_expect_failure(
        generator_emit_setchar(&generator, "TF@text", NULL, "string@X"),
        "NULL index SETCHAR byl prijat");
    generator_test_expect_failure(
        generator_emit_setchar(&generator, "TF@text", "int@1", NULL),
        "NULL nahrada SETCHAR byla prijata");
    generator_test_expect_failure(
        generator_emit_type(&generator, "invalid", "int@42"),
        "neplatny cil TYPE byl prijat");
    generator_test_expect_failure(
        generator_emit_isint(&generator, "LF@is_int", "unknown@value"),
        "neplatny symbol ISINT byl prijat");
    generator_test_expect_failure(
        generator_emit_setchar(&generator, "TF@text", "bad", "string@X"),
        "neplatny index SETCHAR byl prijat");

    generator_test_expect_text(file, "");

    /* Ověří generování instrukcí s platnými literály a proměnnými. */
    if (generator_emit_type(&generator, "GF@type", "int@42") != 0 ||
        generator_emit_isint(&generator, "LF@is_int", "float@0x1.0p+0") != 0 ||
        generator_emit_setchar(&generator, "TF@text", "int@1", "string@X") !=
            0 ||
        generator_emit_type(&generator, "GF@type", "LF@value") != 0 ||
        generator_emit_isint(&generator, "LF@is_int", "GF@number") != 0 ||
        generator_emit_setchar(&generator, "TF@text", "GF@index",
                               "LF@replacement") != 0)
        generator_test_fail("generovani typovych instrukci selhalo");

    generator_test_expect_text(file, expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");
}

/* Ověří generování instrukcí pro převody mezi číselnými a řetězcovými typy. */
static void check_conversions(void)
{
    static const char expected[] =
        "FLOAT2INT GF@number float@0x1.8p+1\nINT2CHAR LF@character int@65\n"
        "STRI2INT GF@code string@abc int@1\nFLOAT2STR TF@text float@0x1.4p+1\n"
        "INT2STR GF@text int@123\nFLOAT2INT LF@number LF@source\n"
        "INT2CHAR TF@character TF@code\nSTRI2INT GF@code LF@text GF@index\n"
        "FLOAT2STR TF@text GF@number\nINT2STR GF@text LF@number\n";

    Generator generator;
    FILE *file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0)
        generator_test_fail("tmpfile nebo inicializace selhaly");

    /* Ověří odmítnutí neplatných cílů, symbolů a indexů konverzí. */
    generator_test_expect_failure(
        generator_emit_float2int(&generator, NULL, "float@1.0"),
        "NULL cil FLOAT2INT byl prijat");
    generator_test_expect_failure(
        generator_emit_float2int(&generator, "GF@number", NULL),
        "NULL symbol FLOAT2INT byl prijat");
    generator_test_expect_failure(
        generator_emit_int2char(&generator, "bad", "int@65"),
        "neplatny cil INT2CHAR byl prijat");
    generator_test_expect_failure(
        generator_emit_int2char(&generator, "LF@character", "unknown@value"),
        "neplatny symbol INT2CHAR byl prijat");
    generator_test_expect_failure(
        generator_emit_stri2int(&generator, NULL, "string@abc", "int@1"),
        "NULL cil STRI2INT byl prijat");
    generator_test_expect_failure(
        generator_emit_stri2int(&generator, "GF@code", NULL, "int@1"),
        "NULL retezec STRI2INT byl prijat");
    generator_test_expect_failure(
        generator_emit_stri2int(&generator, "GF@code", "string@abc", NULL),
        "NULL index STRI2INT byl prijat");
    generator_test_expect_failure(
        generator_emit_float2str(&generator, "TF@text", "invalid"),
        "neplatny symbol FLOAT2STR byl prijat");
    generator_test_expect_failure(
        generator_emit_int2str(&generator, "invalid", "int@123"),
        "neplatny cil INT2STR byl prijat");

    generator_test_expect_text(file, "");

    /* Ověří převody literálů i hodnot uložených v proměnných. */
    if (generator_emit_float2int(&generator, "GF@number", "float@0x1.8p+1") !=
            0 ||
        generator_emit_int2char(&generator, "LF@character", "int@65") != 0 ||
        generator_emit_stri2int(&generator, "GF@code", "string@abc", "int@1") !=
            0 ||
        generator_emit_float2str(&generator, "TF@text", "float@0x1.4p+1") !=
            0 ||
        generator_emit_int2str(&generator, "GF@text", "int@123") != 0 ||
        generator_emit_float2int(&generator, "LF@number", "LF@source") != 0 ||
        generator_emit_int2char(&generator, "TF@character", "TF@code") != 0 ||
        generator_emit_stri2int(&generator, "GF@code", "LF@text", "GF@index") !=
            0 ||
        generator_emit_float2str(&generator, "TF@text", "GF@number") != 0 ||
        generator_emit_int2str(&generator, "GF@text", "LF@number") != 0)
        generator_test_fail("generovani konverznich instrukci selhalo");

    generator_test_expect_text(file, expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");
}

/* Ověří řetězcové instrukce a čtení různých datových typů. */
static void check_strings_and_read(void)
{
    static const char string_expected[] =
        "STRLEN GF@length string@hello\nCONCAT LF@result string@hello "
        "string@world\n"
        "GETCHAR TF@character string@abc int@1\nSTRLEN GF@length LF@text\n"
        "CONCAT LF@result LF@left TF@right\nGETCHAR TF@character LF@text "
        "GF@index\n";

    static const char read_expected[] =
        "READ GF@a int\nREAD LF@b float\nREAD TF@c string\nREAD GF@flag bool\n";

    Generator generator;
    FILE *file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0)
        generator_test_fail("tmpfile nebo inicializace selhaly");

    /* Ověří odmítnutí neplatných operandů řetězcových instrukcí. */
    generator_test_expect_failure(
        generator_emit_strlen(&generator, NULL, "string@hello"),
        "NULL cil STRLEN byl prijat");
    generator_test_expect_failure(
        generator_emit_strlen(&generator, "GF@length", NULL),
        "NULL symbol STRLEN byl prijat");
    generator_test_expect_failure(
        generator_emit_concat(&generator, NULL, "string@a", "string@b"),
        "NULL cil CONCAT byl prijat");
    generator_test_expect_failure(
        generator_emit_concat(&generator, "LF@result", NULL, "string@b"),
        "NULL levy symbol CONCAT byl prijat");
    generator_test_expect_failure(
        generator_emit_concat(&generator, "LF@result", "string@a", NULL),
        "NULL pravy symbol CONCAT byl prijat");
    generator_test_expect_failure(
        generator_emit_getchar(&generator, NULL, "string@abc", "int@1"),
        "NULL cil GETCHAR byl prijat");
    generator_test_expect_failure(
        generator_emit_getchar(&generator, "TF@character", NULL, "int@1"),
        "NULL retezec GETCHAR byl prijat");
    generator_test_expect_failure(
        generator_emit_getchar(&generator, "TF@character", "string@abc", NULL),
        "NULL index GETCHAR byl prijat");
    generator_test_expect_failure(
        generator_emit_strlen(&generator, "invalid", "string@a"),
        "neplatny cil STRLEN byl prijat");
    generator_test_expect_failure(
        generator_emit_concat(&generator, "LF@result", "bad", "string@b"),
        "neplatny levy symbol CONCAT byl prijat");
    generator_test_expect_failure(
        generator_emit_getchar(&generator, "TF@character", "string@abc",
                               "unknown@value"),
        "neplatny index GETCHAR byl prijat");

    generator_test_expect_text(file, "");

    /* Ověří generování STRLEN, CONCAT a GETCHAR s platnými operandy. */
    if (generator_emit_strlen(&generator, "GF@length", "string@hello") != 0 ||
        generator_emit_concat(&generator, "LF@result", "string@hello",
                              "string@world") != 0 ||
        generator_emit_getchar(&generator, "TF@character", "string@abc",
                               "int@1") != 0 ||
        generator_emit_strlen(&generator, "GF@length", "LF@text") != 0 ||
        generator_emit_concat(&generator, "LF@result", "LF@left", "TF@right") !=
            0 ||
        generator_emit_getchar(&generator, "TF@character", "LF@text",
                               "GF@index") != 0)
        generator_test_fail("generovani retezcovych instrukci selhalo");

    generator_test_expect_text(file, string_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří platné typy instrukce READ a odmítnutí neplatných typů. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0)
        generator_test_fail("tmpfile nebo inicializace selhaly");

    generator_test_expect_failure(generator_emit_read(&generator, NULL, "int"),
                                  "NULL cil READ byl prijat");
    generator_test_expect_failure(generator_emit_read(&generator, "GF@a", NULL),
                                  "NULL typ READ byl prijat");
    generator_test_expect_failure(generator_emit_read(&generator, "bad", "int"),
                                  "neplatny cil READ byl prijat");
    generator_test_expect_failure(generator_emit_read(&generator, "GF@a", ""),
                                  "prazdny typ READ byl prijat");
    generator_test_expect_failure(
        generator_emit_read(&generator, "GF@a", "Int"), "typ Int byl prijat");
    generator_test_expect_failure(
        generator_emit_read(&generator, "GF@a", "Double"),
        "typ Double byl prijat");
    generator_test_expect_failure(
        generator_emit_read(&generator, "GF@a", "integer"),
        "typ integer byl prijat");
    generator_test_expect_failure(
        generator_emit_read(&generator, "GF@a", "nil"), "typ nil byl prijat");

    generator_test_expect_text(file, "");

    if (generator_emit_read(&generator, "GF@a", "int") != 0 ||
        generator_emit_read(&generator, "LF@b", "float") != 0 ||
        generator_emit_read(&generator, "TF@c", "string") != 0 ||
        generator_emit_read(&generator, "GF@flag", "bool") != 0)
        generator_test_fail("generovani READ selhalo");

    generator_test_expect_text(file, read_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");
}

/* Ověří aritmetické, relační, logické a zásobníkové instrukce. */
static void check_arithmetic_logic_and_stack(void)
{
    static const char arithmetic_expected[] =
        "DEFVAR LF@result\nADD LF@result int@1 int@-2\nSUB LF@result int@1 "
        "int@-2\nMUL LF@result int@1 int@-2\nIDIV LF@result int@1 int@-2\nDIV "
        "LF@result float@0x1.4p+1 float@0x1.0p+0\nINT2FLOAT LF@result int@-5\n";
    static const char logical_expected[] =
        "DEFVAR LF@result\nLT LF@result int@1 int@2\nGT LF@result string@b "
        "string@a\nEQ LF@result bool@true bool@false\nNOT LF@result "
        "bool@true\nAND LF@result bool@true bool@false\nOR LF@result "
        "bool@false bool@true\n";
    static const char stack_expected[] =
        "PUSHS int@42\nPOPS LF@result\nPUSHS float@0x1.4p+1\nPUSHS "
        "string@hello\nPUSHS nil@nil\nPOPS GF@global\nPOPS LF@local\nPOPS "
        "TF@temporary\n";

    Generator generator;
    FILE *file = tmpfile();

    /* Ověří generování aritmetických operací a převodu Int na Double. */
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_defvar(&generator, "LF", "result") != 0 ||
        generator_emit_add(&generator, "LF@result", "int@1", "int@-2") != 0 ||
        generator_emit_sub(&generator, "LF@result", "int@1", "int@-2") != 0 ||
        generator_emit_mul(&generator, "LF@result", "int@1", "int@-2") != 0 ||
        generator_emit_idiv(&generator, "LF@result", "int@1", "int@-2") != 0 ||
        generator_emit_div(&generator, "LF@result", "float@0x1.4p+1",
                           "float@0x1.0p+0") != 0 ||
        generator_emit_int2float(&generator, "LF@result", "int@-5") != 0)
        generator_test_fail("generovani aritmetickych instrukci selhalo");

    generator_test_expect_text(file, arithmetic_expected);

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří relační a logické instrukce včetně neplatných operandů. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_defvar(&generator, "LF", "result") != 0 ||
        generator_emit_lt(&generator, "LF@result", "int@1", "int@2") != 0 ||
        generator_emit_gt(&generator, "LF@result", "string@b", "string@a") !=
            0 ||
        generator_emit_eq(&generator, "LF@result", "bool@true", "bool@false") !=
            0 ||
        generator_emit_not(&generator, "LF@result", "bool@true") != 0 ||
        generator_emit_and(&generator, "LF@result", "bool@true",
                           "bool@false") != 0 ||
        generator_emit_or(&generator, "LF@result", "bool@false", "bool@true") !=
            0)
        generator_test_fail(
            "generovani relacnich a logickych instrukci selhalo");

    generator_test_expect_text(file, logical_expected);

    generator_test_expect_failure(
        generator_emit_lt(&generator, "invalid", "int@1", "int@2"),
        "neplatny cil LT byl prijat");
    generator_test_expect_failure(
        generator_emit_gt(&generator, "LF@result", "bool@maybe", "bool@true"),
        "neplatny operand GT byl prijat");
    generator_test_expect_failure(
        generator_emit_eq(&generator, "LF@result", "unknown@x", "int@1"),
        "neznamy operand EQ byl prijat");
    generator_test_expect_failure(
        generator_emit_not(&generator, "LF@result", "bool@maybe"),
        "neplatny operand NOT byl prijat");
    generator_test_expect_failure(
        generator_emit_and(&generator, "LF@result", "bool@true", "invalid"),
        "neplatny operand AND byl prijat");
    generator_test_expect_failure(
        generator_emit_or(&generator, "LF@result", "invalid", "bool@false"),
        "neplatny operand OR byl prijat");

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");

    /* Ověří ukládání hodnot na zásobník a jejich odebírání. */
    file = tmpfile();

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_pushs(&generator, "int@42") != 0 ||
        generator_emit_pops(&generator, "LF@result") != 0 ||
        generator_emit_pushs(&generator, "float@0x1.4p+1") != 0 ||
        generator_emit_pushs(&generator, "string@hello") != 0 ||
        generator_emit_pushs(&generator, "nil@nil") != 0 ||
        generator_emit_pops(&generator, "GF@global") != 0 ||
        generator_emit_pops(&generator, "LF@local") != 0 ||
        generator_emit_pops(&generator, "TF@temporary") != 0)
        generator_test_fail("generovani zasobnikovych instrukci selhalo");

    generator_test_expect_text(file, stack_expected);

    /* Ověří odmítnutí neplatných operandů instrukcí PUSHS a POPS. */
    generator_test_expect_failure(
        generator_emit_pushs(&generator, "unknown@value"),
        "neplatny operand PUSHS byl prijat");
    generator_test_expect_failure(generator_emit_pops(&generator, "int@42"),
                                  "neplatny cil POPS byl prijat");
    generator_test_expect_failure(
        generator_emit_pops(&generator, "LF@bad.name"),
        "neplatne jmeno POPS bylo prijato");

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");
}

/* Ověří formátování literálů a validaci názvů, rámců a operandů. */
static void check_operand_validation(void)
{
    char int_literal[64];
    char float_literal[64];

    static const char expected[] =
        "DEFVAR LF@local_2\nDEFVAR TF@%temporary\nMOVE LF@local_2 "
        "int@100\nMOVE LF@local_2 int@-5\nWRITE int@100\n";

    Generator generator;
    FILE *file = tmpfile();

    /* Ověří správné formátování celočíselných a desetinných hodnot. */
    if (generator_format_int_literal(int_literal, sizeof(int_literal), 0) !=
            0 ||
        strcmp(int_literal, "int@0") != 0 ||
        generator_format_int_literal(int_literal, sizeof(int_literal), -5) !=
            0 ||
        strcmp(int_literal, "int@-5") != 0 ||
        generator_format_int_literal(int_literal, sizeof(int_literal), 100) !=
            0 ||
        strcmp(int_literal, "int@100") != 0 ||
        generator_format_float_literal(float_literal, sizeof(float_literal),
                                       0.0) != 0 ||
        strcmp(float_literal, "float@0x0p+0") != 0 ||
        generator_format_float_literal(float_literal, sizeof(float_literal),
                                       -2.5) != 0 ||
        strcmp(float_literal, "float@-0x1.4p+1") != 0)
        generator_test_fail("formatovani ciselnych literalu selhalo");

    /* Ověří generování instrukcí s platnými názvy a operandy. */
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_defvar(&generator, "LF", "local_2") != 0 ||
        generator_emit_defvar(&generator, "TF", "%temporary") != 0 ||
        generator_emit_move(&generator, "LF@local_2", "int@100") != 0 ||
        generator_emit_move(&generator, "LF@local_2", "int@-5") != 0 ||
        generator_emit_write(&generator, "int@100") != 0)
        generator_test_fail("platne operandy byly odmitnuty");

    generator_test_expect_text(file, expected);

    /* Ověří odmítnutí neplatných rámců, identifikátorů a konstant. */
    generator_test_expect_failure(
        generator_emit_defvar(&generator, "XX", "valid"),
        "neplatny ramec byl prijat");
    generator_test_expect_failure(
        generator_emit_defvar(&generator, "GF", "1startsWithDigit"),
        "neplatne prvni pismeno bylo prijato");
    generator_test_expect_failure(
        generator_emit_defvar(&generator, "GF", "has.dot"),
        "neplatny znak ve jmenu byl prijat");
    generator_test_expect_failure(
        generator_emit_defvar(&generator, "GF", "has@separator"),
        "druhy zavinac byl prijat");
    generator_test_expect_failure(
        generator_emit_move(&generator, "LF@local_2", "int@abc"),
        "neplatna cela konstanta byla prijata");
    generator_test_expect_failure(
        generator_emit_write(&generator, "unknown@value"),
        "neznamy typ symbolu byl prijat");
    generator_test_expect_failure(
        generator_emit_write(&generator, "bool@maybe"),
        "neplatna bool konstanta byla prijata");
    generator_test_expect_failure(generator_emit_exit(&generator, "int@50"),
                                  "neplatny kod EXIT byl prijat");

    if (fclose(file) != 0)
        generator_test_fail("fclose selhal");
}

/* Postupně spustí všechny testy základních instrukcí generátoru. */
int main(void)
{
    check_basic();
    check_type_and_character();
    check_conversions();
    check_strings_and_read();
    check_arithmetic_logic_and_stack();
    check_operand_validation();

    puts("test_generator_basic: OK");
    return 0;
}
