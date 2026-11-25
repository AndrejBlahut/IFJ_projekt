/*
 * Ověřuje generování řídicích konstrukcí if a while z AST.
 * Testuje podmínku if vnořenou do cyklu while, porovnávání
 * celočíselných hodnot a přiřazení výsledku aritmetického výrazu.
 * Kontroluje správné pořadí návěští, skoků a pomocných proměnných.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování řídicích konstrukcí if a
 * while z AST. Testuje podmínku if vnořenou do cyklu while, porovnávání
 * celočíselných hodnot a přiřazení výsledku aritmetického výrazu. Kontroluje
 * správné pořadí návěští, skoků a pomocných proměnných. použij třeba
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
                                   "MOVE LF@a int@1\n"
                                   "DEFVAR LF@%tmp0\n"
                                   "DEFVAR LF@%tmp1\n"
                                   "LABEL %label0\n"
                                   "LT LF@%tmp0 LF@a int@5\n"
                                   "JUMPIFEQ %label1 LF@%tmp0 bool@false\n"
                                   "LT LF@%tmp1 LF@a int@3\n"
                                   "JUMPIFEQ %label2 LF@%tmp1 bool@false\n"
                                   "ADD LF@a LF@a int@1\n"
                                   "LABEL %label2\n"
                                   "JUMP %label0\n"
                                   "LABEL %label1\n"
                                   "POPFRAME\n"
                                   "RETURN\n";

    AstNode one = {0};
    AstNode a = {0};
    AstNode ai = {0};
    AstNode three = {0};
    AstNode five = {0};
    AstNode condwhile = {0};
    AstNode condif = {0};
    AstNode add = {0};
    AstNode assign = {0};
    AstNode thenblock = {0};
    AstNode ifnode = {0};
    AstNode whileblock = {0};
    AstNode whilenode = {0};
    AstNode block = {0};
    AstNode fn = {0};
    AstNode program = {0};

    AstNode *thenstmts[] = {&assign};
    AstNode *whilestmts[] = {&ifnode};
    AstNode *statements[] = {&a, &whilenode};
    AstNode *functions[] = {&fn};

    FILE *file = tmpfile();
    Generator g;

    /* Připraví počáteční hodnotu a deklaraci proměnné a. */
    one.kind = AST_INT;
    one.as.int_literal = 1;

    a.kind = AST_VAR_DECL;
    a.as.var_decl.name = "a";
    a.as.var_decl.declared_type = TYPE_INT;
    a.as.var_decl.is_mutable = true;
    a.as.var_decl.initializer = &one;

    /* Připraví identifikátor a číselné hodnoty pro podmínky. */
    ai.kind = AST_IDENTIFIER;
    ai.as.identifier = "a";

    three.kind = AST_INT;
    three.as.int_literal = 3;

    five.kind = AST_INT;
    five.as.int_literal = 5;

    /* Sestaví podmínku cyklu while: a < 5. */
    condwhile.kind = AST_BINARY;
    condwhile.as.binary.op = AST_OP_LESS;
    condwhile.as.binary.left = &ai;
    condwhile.as.binary.right = &five;

    /* Sestaví podmínku vnořeného if: a < 3. */
    condif.kind = AST_BINARY;
    condif.as.binary.op = AST_OP_LESS;
    condif.as.binary.left = &ai;
    condif.as.binary.right = &three;

    /* Připraví aritmetický výraz a + 1 a jeho přiřazení. */
    add.kind = AST_BINARY;
    add.as.binary.op = AST_OP_ADD;
    add.as.binary.left = &ai;
    add.as.binary.right = &one;

    assign.kind = AST_ASSIGNMENT;
    assign.as.assignment.name = "a";
    assign.as.assignment.value = &add;

    /* Sestaví větev if, která provede přiřazení do proměnné a. */
    thenblock.kind = AST_BLOCK;
    thenblock.as.block.statements = thenstmts;
    thenblock.as.block.count = 1;

    ifnode.kind = AST_IF;
    ifnode.as.if_stmt.condition = &condif;
    ifnode.as.if_stmt.then_block = &thenblock;

    /* Vloží podmínku if do těla cyklu while. */
    whileblock.kind = AST_BLOCK;
    whileblock.as.block.statements = whilestmts;
    whileblock.as.block.count = 1;

    whilenode.kind = AST_WHILE;
    whilenode.as.while_stmt.condition = &condwhile;
    whilenode.as.while_stmt.body = &whileblock;

    /* Sestaví funkci main a celý testovaný program. */
    block.kind = AST_BLOCK;
    block.as.block.statements = statements;
    block.as.block.count = 2;

    fn.kind = AST_FUNCTION;
    fn.as.function.is_main = true;
    fn.as.function.name = "main";
    fn.as.function.body = &block;

    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 1;

    /* Vygeneruje program s vnořenými řídicími konstrukcemi. */
    if (file == NULL || generator_init(&g, file) != 0 ||
        generator_emit_program(&g, &program) != 0) {
        generator_test_fail("if/while selhalo");
    }

    /* Porovná vygenerovaný IFJcode26 s očekávaným výstupem. */
    generator_test_expect_text(file, expected);

    generator_destroy(&g);

    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    puts("test_generator_control: OK");
    return 0;
}
