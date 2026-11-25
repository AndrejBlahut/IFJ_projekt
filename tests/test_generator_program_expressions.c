/*
 * Ověřuje generování aritmetických výrazů v celém programu.
 * Testuje vnořené výrazy, práci s celočíselnými a desetinnými
 * proměnnými a automatický převod hodnot z Int na Double.
 * Vygenerovaný IFJcode26 porovnává s očekávaným výstupem.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování aritmetických výrazů v
 * celém programu. Testuje vnořené výrazy, práci s celočíselnými a
 * desetinnými proměnnými a automatický převod hodnot z Int na Double.
 * Vygenerovaný IFJcode26 porovnává s očekávaným výstupem. použij třeba
 * generator_init, generator_emit_program, generator_destroy.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>

int main(void)
{
    static const char expected[] = ".IFJcode26\n"
                                   "CREATEFRAME\n"
                                   "CALL %main\n"
                                   "EXIT int@0\n"
                                   "LABEL %main\n"
                                   "PUSHFRAME\n"
                                   "DEFVAR LF@a\n"
                                   "MOVE LF@a int@42\n"
                                   "DEFVAR LF@b\n"
                                   "DEFVAR LF@%tmp0\n"
                                   "ADD LF@%tmp0 LF@a int@2\n"
                                   "MUL LF@b LF@%tmp0 int@3\n"
                                   "ADD LF@a LF@b int@5\n"
                                   "DEFVAR LF@d\n"
                                   "MOVE LF@d float@0x1.8p+0\n"
                                   "DEFVAR LF@e\n"
                                   "DEFVAR LF@%tmp1\n"
                                   "INT2FLOAT LF@%tmp1 LF@a\n"
                                   "ADD LF@e LF@%tmp1 float@0x1.4p+1\n"
                                   "POPFRAME\n"
                                   "RETURN\n";

    AstNode a_val = {0}, a_decl = {0}, a_id = {0};
    AstNode two = {0}, three = {0}, five = {0};
    AstNode plus = {0}, multiplication = {0}, b_decl = {0};
    AstNode b_id = {0}, add_to_a = {0}, assignment = {0};
    AstNode d_val = {0}, d_decl = {0};
    AstNode e_val = {0}, e_add = {0}, e_decl = {0};
    AstNode body = {0}, function = {0}, program = {0};

    AstNode *statements[] = {&a_decl, &b_decl, &assignment, &d_decl, &e_decl};
    AstNode *functions[] = {&function};

    Generator generator;
    FILE *file = tmpfile();

    /* Připraví deklaraci celočíselné proměnné a s hodnotou 42. */
    a_val.kind = AST_INT;
    a_val.as.int_literal = 42;

    a_decl.kind = AST_VAR_DECL;
    a_decl.as.var_decl.name = "a";
    a_decl.as.var_decl.declared_type = TYPE_INT;
    a_decl.as.var_decl.is_mutable = true;
    a_decl.as.var_decl.initializer = &a_val;

    a_id.kind = AST_IDENTIFIER;
    a_id.as.identifier = "a";

    two.kind = AST_INT;
    two.as.int_literal = 2;

    three.kind = AST_INT;
    three.as.int_literal = 3;

    five.kind = AST_INT;
    five.as.int_literal = 5;

    /* Sestaví vnořený aritmetický výraz (a + 2) * 3. */
    plus.kind = AST_BINARY;
    plus.as.binary.op = AST_OP_ADD;
    plus.as.binary.left = &a_id;
    plus.as.binary.right = &two;

    multiplication.kind = AST_BINARY;
    multiplication.as.binary.op = AST_OP_MULTIPLY;
    multiplication.as.binary.left = &plus;
    multiplication.as.binary.right = &three;

    /* Výsledek výrazu uloží do proměnné b s odvozeným typem. */
    b_decl.kind = AST_VAR_DECL;
    b_decl.as.var_decl.name = "b";
    b_decl.as.var_decl.declared_type = TYPE_UNKNOWN;
    b_decl.as.var_decl.initializer = &multiplication;

    /* Připraví přiřazení a = b + 5. */
    b_id.kind = AST_IDENTIFIER;
    b_id.as.identifier = "b";

    add_to_a.kind = AST_BINARY;
    add_to_a.as.binary.op = AST_OP_ADD;
    add_to_a.as.binary.left = &b_id;
    add_to_a.as.binary.right = &five;

    assignment.kind = AST_ASSIGNMENT;
    assignment.as.assignment.name = "a";
    assignment.as.assignment.value = &add_to_a;

    /* Připraví desetinnou proměnnou d s hodnotou 1.5. */
    d_val.kind = AST_DOUBLE;
    d_val.as.double_literal = 1.5;

    d_decl.kind = AST_VAR_DECL;
    d_decl.as.var_decl.name = "d";
    d_decl.as.var_decl.declared_type = TYPE_DOUBLE;
    d_decl.as.var_decl.initializer = &d_val;

    /* Ověří smíšený výraz a + 2.5 s převodem Int na Double. */
    e_val.kind = AST_DOUBLE;
    e_val.as.double_literal = 2.5;

    e_add.kind = AST_BINARY;
    e_add.as.binary.op = AST_OP_ADD;
    e_add.as.binary.left = &a_id;
    e_add.as.binary.right = &e_val;

    e_decl.kind = AST_VAR_DECL;
    e_decl.as.var_decl.name = "e";
    e_decl.as.var_decl.declared_type = TYPE_DOUBLE;
    e_decl.as.var_decl.initializer = &e_add;

    /* Sestaví funkci main a celý testovaný program. */
    body.kind = AST_BLOCK;
    body.as.block.statements = statements;
    body.as.block.count = sizeof(statements) / sizeof(statements[0]);

    function.kind = AST_FUNCTION;
    function.as.function.name = "main";
    function.as.function.is_main = true;
    function.as.function.body = &body;

    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 1;

    /* Porovná vygenerované instrukce s očekávaným výstupem. */
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_program(&generator, &program) != 0) {
        generator_test_fail("numericky program nelze vygenerovat");
    }

    generator_test_expect_text(file, expected);
    generator_destroy(&generator);

    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    /*
     * Ověří automatický převod z Int na Double při inicializaci
     * proměnné a při následném přiřazení celočíselné hodnoty.
     */
    {
        static const char expected_widen[] = ".IFJcode26\n"
                                             "CREATEFRAME\n"
                                             "CALL %main\n"
                                             "EXIT int@0\n"
                                             "LABEL %main\n"
                                             "PUSHFRAME\n"
                                             "DEFVAR LF@number\n"
                                             "MOVE LF@number int@7\n"
                                             "INT2FLOAT LF@number LF@number\n"
                                             "DEFVAR LF@other\n"
                                             "MOVE LF@other int@3\n"
                                             "MOVE LF@number LF@other\n"
                                             "INT2FLOAT LF@number LF@number\n"
                                             "POPFRAME\n"
                                             "RETURN\n";

        AstNode seven = {0}, three = {0};
        AstNode number = {0}, other = {0};
        AstNode other_id = {0}, assignment = {0};
        AstNode body2 = {0}, function2 = {0}, program2 = {0};
        AstNode *statements2[] = {&number, &other, &assignment};
        AstNode *functions2[] = {&function2};

        Generator g;
        FILE *f = tmpfile();

        /* Deklaruje proměnnou Double s celočíselnou hodnotou 7. */
        seven.kind = AST_INT;
        seven.as.int_literal = 7;

        three.kind = AST_INT;
        three.as.int_literal = 3;

        number.kind = AST_VAR_DECL;
        number.as.var_decl.name = "number";
        number.as.var_decl.declared_type = TYPE_DOUBLE;
        number.as.var_decl.is_mutable = true;
        number.as.var_decl.initializer = &seven;

        /* Připraví celočíselnou proměnnou other s hodnotou 3. */
        other.kind = AST_VAR_DECL;
        other.as.var_decl.name = "other";
        other.as.var_decl.declared_type = TYPE_INT;
        other.as.var_decl.initializer = &three;

        /* Připraví přiřazení number = other s typovým převodem. */
        other_id.kind = AST_IDENTIFIER;
        other_id.as.identifier = "other";

        assignment.kind = AST_ASSIGNMENT;
        assignment.as.assignment.name = "number";
        assignment.as.assignment.value = &other_id;

        /* Sestaví druhý testovaný program. */
        body2.kind = AST_BLOCK;
        body2.as.block.statements = statements2;
        body2.as.block.count = 3;

        function2.kind = AST_FUNCTION;
        function2.as.function.is_main = true;
        function2.as.function.name = "main";
        function2.as.function.body = &body2;

        program2.kind = AST_PROGRAM;
        program2.as.program.functions = functions2;
        program2.as.program.count = 1;

        /* Ověří vygenerování obou převodů instrukcí INT2FLOAT. */
        if (f == NULL || generator_init(&g, f) != 0 ||
            generator_emit_program(&g, &program2) != 0) {
            generator_test_fail("Int na Double v programu selhalo");
        }

        generator_test_expect_text(f, expected_widen);
        generator_destroy(&g);

        if (fclose(f) != 0) {
            generator_test_fail("fclose selhal");
        }
    }

    puts("test_generator_program_expressions: OK");
    return 0;
}
