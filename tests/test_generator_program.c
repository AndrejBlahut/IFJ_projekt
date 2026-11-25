/*
 * Ověřuje generování celého programu z AST.
 * Testuje odmítnutí neplatných vstupů, prázdnou funkci main,
 * deklaraci celočíselné proměnné a přiřazení nové hodnoty.
 * Vygenerovaný IFJcode26 porovnává s očekávaným výstupem.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování celého programu z AST.
 * Testuje odmítnutí neplatných vstupů, prázdnou funkci main, deklaraci
 * celočíselné proměnné a přiřazení nové hodnoty. Vygenerovaný IFJcode26
 * porovnává s očekávaným výstupem. použij třeba generator_init,
 * generator_emit_program, generator_destroy.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>

int main(void)
{
    Generator generator;
    AstNode program = {0};
    AstNode invalid = {0};
    FILE *file = tmpfile();

    /* Ověří inicializaci generátoru pro testování neplatných vstupů. */
    if (file == NULL) {
        generator_test_fail("tmpfile selhal");
    }

    if (generator_init(&generator, file) != 0) {
        generator_test_fail("inicializace generatoru selhala");
    }

    program.kind = AST_PROGRAM;
    invalid.kind = AST_BLOCK;

    /* Ověří odmítnutí neplatných vstupů a nesprávného kořene AST. */
    generator_test_expect_failure(generator_emit_program(NULL, &program),
                                  "NULL generator byl prijat");

    generator_test_expect_failure(generator_emit_program(&generator, NULL),
                                  "NULL AST bylo prijato");

    generator_test_expect_failure(generator_emit_program(&generator, &invalid),
                                  "neplatny koren AST byl prijat");

    program.as.program.count = 1;
    program.as.program.functions = NULL;

    generator_test_expect_failure(generator_emit_program(&generator, &program),
                                  "neplatny seznam funkci byl prijat");

    program.as.program.count = 0;

    generator_test_expect_failure(generator_emit_program(&generator, &program),
                                  "neimplementovane generovani bylo prijato");

    /* Neplatné vstupy nesmí způsobit zápis do výstupního souboru. */
    generator_test_expect_text(file, "");

    generator_destroy(&generator);

    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    /* Ověří generování programu s prázdnou funkcí main. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "CALL %main\n"
                                       "EXIT int@0\n"
                                       "LABEL %main\n"
                                       "PUSHFRAME\n"
                                       "POPFRAME\n"
                                       "RETURN\n";

        AstNode main_function = {0};
        AstNode main_body = {0};
        AstNode main_program = {0};
        AstNode *functions[] = {&main_function};

        Generator main_generator;
        FILE *main_file = tmpfile();

        main_body.kind = AST_BLOCK;
        main_body.as.block.count = 0;

        main_function.kind = AST_FUNCTION;
        main_function.as.function.name = "main";
        main_function.as.function.is_main = true;
        main_function.as.function.param_count = 0;
        main_function.as.function.body = &main_body;

        main_program.kind = AST_PROGRAM;
        main_program.as.program.functions = functions;
        main_program.as.program.count = 1;

        if (main_file == NULL) {
            generator_test_fail("tmpfile pro main selhal");
        }

        if (generator_init(&main_generator, main_file) != 0 ||
            generator_emit_program(&main_generator, &main_program) != 0) {
            generator_test_fail("generovani prazdneho main selhalo");
        }

        generator_test_expect_text(main_file, expected);

        generator_destroy(&main_generator);

        if (fclose(main_file) != 0) {
            generator_test_fail("fclose main selhal");
        }
    }

    /* Ověří deklaraci celočíselné proměnné s počáteční hodnotou. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "CALL %main\n"
                                       "EXIT int@0\n"
                                       "LABEL %main\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@a\n"
                                       "MOVE LF@a int@42\n"
                                       "POPFRAME\n"
                                       "RETURN\n";

        AstNode value = {0};
        AstNode declaration = {0};
        AstNode body = {0};
        AstNode function = {0};
        AstNode program_with_var = {0};

        AstNode *statements[] = {&declaration};
        AstNode *functions[] = {&function};

        Generator var_generator;
        FILE *var_file = tmpfile();

        value.kind = AST_INT;
        value.as.int_literal = 42;

        declaration.kind = AST_VAR_DECL;
        declaration.as.var_decl.name = "a";
        declaration.as.var_decl.declared_type = TYPE_INT;
        declaration.as.var_decl.initializer = &value;

        body.kind = AST_BLOCK;
        body.as.block.statements = statements;
        body.as.block.count = 1;

        function.kind = AST_FUNCTION;
        function.as.function.name = "main";
        function.as.function.is_main = true;
        function.as.function.body = &body;

        program_with_var.kind = AST_PROGRAM;
        program_with_var.as.program.functions = functions;
        program_with_var.as.program.count = 1;

        if (var_file == NULL) {
            generator_test_fail("tmpfile pro deklaraci selhal");
        }

        if (generator_init(&var_generator, var_file) != 0 ||
            generator_emit_program(&var_generator, &program_with_var) != 0) {
            generator_test_fail("generovani main s deklaraci selhalo");
        }

        generator_test_expect_text(var_file, expected);

        generator_destroy(&var_generator);

        if (fclose(var_file) != 0) {
            generator_test_fail("fclose deklarace selhal");
        }
    }

    /* Ověří změnu hodnoty již deklarované proměnné. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "CALL %main\n"
                                       "EXIT int@0\n"
                                       "LABEL %main\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@a\n"
                                       "MOVE LF@a int@42\n"
                                       "MOVE LF@a int@100\n"
                                       "POPFRAME\n"
                                       "RETURN\n";

        AstNode initial_value = {0};
        AstNode new_value = {0};
        AstNode declaration = {0};
        AstNode assignment = {0};
        AstNode body = {0};
        AstNode function = {0};
        AstNode program = {0};

        AstNode *statements[] = {&declaration, &assignment};
        AstNode *functions[] = {&function};

        Generator generator;
        FILE *file = tmpfile();

        initial_value.kind = AST_INT;
        initial_value.as.int_literal = 42;

        new_value.kind = AST_INT;
        new_value.as.int_literal = 100;

        declaration.kind = AST_VAR_DECL;
        declaration.as.var_decl.name = "a";
        declaration.as.var_decl.declared_type = TYPE_INT;
        declaration.as.var_decl.is_mutable = true;
        declaration.as.var_decl.initializer = &initial_value;

        assignment.kind = AST_ASSIGNMENT;
        assignment.as.assignment.name = "a";
        assignment.as.assignment.value = &new_value;

        body.kind = AST_BLOCK;
        body.as.block.statements = statements;
        body.as.block.count = 2;

        function.kind = AST_FUNCTION;
        function.as.function.name = "main";
        function.as.function.is_main = true;
        function.as.function.body = &body;

        program.kind = AST_PROGRAM;
        program.as.program.functions = functions;
        program.as.program.count = 1;

        if (file == NULL) {
            generator_test_fail("tmpfile pro prirazeni selhal");
        }

        if (generator_init(&generator, file) != 0 ||
            generator_emit_program(&generator, &program) != 0) {
            generator_test_fail("generovani main s prirazenim selhalo");
        }

        generator_test_expect_text(file, expected);

        generator_destroy(&generator);

        if (fclose(file) != 0) {
            generator_test_fail("fclose prirazeni selhal");
        }
    }

    puts("test_generator_program: OK");
    return 0;
}
