/*
 * Ověřuje generování proměnných a jejich rozsah platnosti ve vnořených blocích.
 * Testuje zastínění proměnných se stejným názvem v podmínkách if/else.
 * Kontroluje také práci s proměnnými v cyklu while a jejich přiřazování.
 * Vygenerovaný IFJcode26 porovnává s očekávaným výstupem.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování proměnných a jejich rozsah
 * platnosti ve vnořených blocích. Testuje zastínění proměnných se stejným
 * názvem v podmínkách if/else. Kontroluje také práci s proměnnými v cyklu
 * while a jejich přiřazování. Vygenerovaný IFJcode26 porovnává s očekávaným
 * výstupem. použij třeba generator_init, generator_emit_program,
 * generator_destroy.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>

int main(void)
{
    /* Očekávaný výstup generátoru pro program s vnořenými bloky. */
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
                                   "DEFVAR LF@%tmp2\n"
                                   "LT LF@%tmp0 LF@a int@5\n"
                                   "JUMPIFEQ %label0 LF@%tmp0 bool@false\n"
                                   "MOVE LF@%tmp1 int@20\n"
                                   "MOVE LF@%tmp1 int@21\n"
                                   "JUMP %label1\n"
                                   "LABEL %label0\n"
                                   "MOVE LF@%tmp2 int@30\n"
                                   "LABEL %label1\n"
                                   "MOVE LF@a int@9\n"
                                   "DEFVAR LF@%tmp3\n"
                                   "DEFVAR LF@%tmp4\n"
                                   "LABEL %label2\n"
                                   "LT LF@%tmp3 LF@a int@10\n"
                                   "JUMPIFEQ %label3 LF@%tmp3 bool@false\n"
                                   "MOVE LF@%tmp4 int@5\n"
                                   "ADD LF@a LF@a LF@%tmp4\n"
                                   "JUMP %label2\n"
                                   "LABEL %label3\n"
                                   "POPFRAME\n"
                                   "RETURN\n";

    /* Připraví uzly AST pro deklarace, podmínky a přiřazení. */
    AstNode initial = {0}, outer = {0};
    AstNode id = {0}, limit5 = {0}, condition = {0};
    AstNode inner_value = {0}, inner = {0};
    AstNode inner_new = {0}, inner_assign = {0};
    AstNode then_block = {0};
    AstNode other_value = {0}, other = {0};
    AstNode else_block = {0}, if_node = {0};
    AstNode last = {0}, outer_assign = {0};
    AstNode limit10 = {0}, while_condition = {0};
    AstNode b_value = {0}, b = {0}, b_id = {0};
    AstNode add = {0}, while_assign = {0};
    AstNode while_block = {0}, while_node = {0};
    AstNode body = {0}, function = {0}, program = {0};

    /* Sestaví seznamy příkazů pro jednotlivé bloky programu. */
    AstNode *then_statements[] = {&inner, &inner_assign};
    AstNode *else_statements[] = {&other};
    AstNode *while_statements[] = {&b, &while_assign};
    AstNode *statements[] = {&outer, &if_node, &outer_assign, &while_node};
    AstNode *functions[] = {&function};

    Generator generator;
    FILE *file = tmpfile();

    /* Deklaruje vnější proměnnou a s počáteční hodnotou 1. */
    initial.kind = AST_INT;
    initial.as.int_literal = 1;

    outer.kind = AST_VAR_DECL;
    outer.as.var_decl.name = "a";
    outer.as.var_decl.declared_type = TYPE_INT;
    outer.as.var_decl.is_mutable = true;
    outer.as.var_decl.initializer = &initial;

    /* Připraví podmínku a < 5 pro větvení if/else. */
    id.kind = AST_IDENTIFIER;
    id.as.identifier = "a";

    limit5.kind = AST_INT;
    limit5.as.int_literal = 5;

    condition.kind = AST_BINARY;
    condition.as.binary.op = AST_OP_LESS;
    condition.as.binary.left = &id;
    condition.as.binary.right = &limit5;

    /*
     * Ve větvi if deklaruje novou proměnnou a.
     * Ta zastíní vnější proměnnou se stejným názvem.
     * Následně jí přiřadí hodnotu 21.
     */
    inner_value.kind = AST_INT;
    inner_value.as.int_literal = 20;

    inner.kind = AST_VAR_DECL;
    inner.as.var_decl.name = "a";
    inner.as.var_decl.declared_type = TYPE_INT;
    inner.as.var_decl.is_mutable = true;
    inner.as.var_decl.initializer = &inner_value;

    inner_new.kind = AST_INT;
    inner_new.as.int_literal = 21;

    inner_assign.kind = AST_ASSIGNMENT;
    inner_assign.as.assignment.name = "a";
    inner_assign.as.assignment.value = &inner_new;

    then_block.kind = AST_BLOCK;
    then_block.as.block.statements = then_statements;
    then_block.as.block.count = 2;

    /*
     * Ve větvi else deklaruje další proměnnou a.
     * Její rozsah platnosti je omezen na blok else.
     */
    other_value.kind = AST_INT;
    other_value.as.int_literal = 30;

    other.kind = AST_VAR_DECL;
    other.as.var_decl.name = "a";
    other.as.var_decl.declared_type = TYPE_INT;
    other.as.var_decl.initializer = &other_value;

    else_block.kind = AST_BLOCK;
    else_block.as.block.statements = else_statements;
    else_block.as.block.count = 1;

    /* Propojí podmínku s větvemi if a else. */
    if_node.kind = AST_IF;
    if_node.as.if_stmt.condition = &condition;
    if_node.as.if_stmt.then_block = &then_block;
    if_node.as.if_stmt.else_block = &else_block;

    /*
     * Po skončení podmínky přiřadí hodnotu 9 vnější proměnné a.
     * Ověřuje tak obnovení správného rozsahu platnosti.
     */
    last.kind = AST_INT;
    last.as.int_literal = 9;

    outer_assign.kind = AST_ASSIGNMENT;
    outer_assign.as.assignment.name = "a";
    outer_assign.as.assignment.value = &last;

    /* Připraví podmínku cyklu while: a < 10. */
    limit10.kind = AST_INT;
    limit10.as.int_literal = 10;

    while_condition.kind = AST_BINARY;
    while_condition.as.binary.op = AST_OP_LESS;
    while_condition.as.binary.left = &id;
    while_condition.as.binary.right = &limit10;

    /*
     * Uvnitř cyklu while deklaruje lokální proměnnou b.
     * Její hodnota se použije při aktualizaci vnější proměnné a.
     */
    b_value.kind = AST_INT;
    b_value.as.int_literal = 5;

    b.kind = AST_VAR_DECL;
    b.as.var_decl.name = "b";
    b.as.var_decl.declared_type = TYPE_INT;
    b.as.var_decl.initializer = &b_value;

    b_id.kind = AST_IDENTIFIER;
    b_id.as.identifier = "b";

    /* Sestaví přiřazení a = a + b uvnitř cyklu. */
    add.kind = AST_BINARY;
    add.as.binary.op = AST_OP_ADD;
    add.as.binary.left = &id;
    add.as.binary.right = &b_id;

    while_assign.kind = AST_ASSIGNMENT;
    while_assign.as.assignment.name = "a";
    while_assign.as.assignment.value = &add;

    /* Sestaví tělo cyklu while a propojí ho s podmínkou. */
    while_block.kind = AST_BLOCK;
    while_block.as.block.statements = while_statements;
    while_block.as.block.count = 2;

    while_node.kind = AST_WHILE;
    while_node.as.while_stmt.condition = &while_condition;
    while_node.as.while_stmt.body = &while_block;

    /* Sestaví hlavní blok programu ze čtyř příkazů. */
    body.kind = AST_BLOCK;
    body.as.block.statements = statements;
    body.as.block.count = 4;

    /* Vytvoří funkci main a celý program v podobě AST. */
    function.kind = AST_FUNCTION;
    function.as.function.is_main = true;
    function.as.function.name = "main";
    function.as.function.body = &body;

    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 1;

    /* Vygeneruje IFJcode26 z připraveného AST. */
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_program(&generator, &program) != 0) {
        generator_test_fail("scope generation failed");
    }

    /* Porovná skutečně vygenerovaný kód s očekávaným výstupem. */
    generator_test_expect_text(file, expected);
    generator_destroy(&generator);

    /* Uzavře dočasný soubor a ověří úspěšné dokončení testu. */
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    puts("test_generator_scopes: OK");
    return 0;
}
