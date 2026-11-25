/*
 * Ověřuje generování konkatenace při opakovaném použití cílové proměnné.
 * Testuje přiřazení řetězce a konkatenaci uvnitř cyklu.
 * Kontroluje ochranu zdrojových operandů a deklaraci dočasných proměnných.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování konkatenace při opakovaném
 * použití cílové proměnné. Testuje přiřazení řetězce a konkatenaci uvnitř
 * cyklu. Kontroluje ochranu zdrojových operandů a deklaraci dočasných
 * proměnných. použij třeba generator_init, generator_emit_program,
 * generator_destroy.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    AstNode initial = {0}, declaration = {0};
    AstNode a = {0}, b = {0}, left = {0}, right = {0};
    AstNode concat1 = {0}, concat2 = {0}, concat3 = {0};
    AstNode assignment1 = {0}, assignment2 = {0};
    AstNode condition_left = {0}, condition_right = {0};
    AstNode condition = {0}, loop = {0}, loop_body = {0};
    AstNode body = {0}, function = {0}, program = {0};
    AstNode *loop_statements[] = {&assignment2};
    AstNode *statements[] = {&declaration, &assignment1, &loop};
    AstNode *functions[] = {&function};
    Generator generator;
    FILE *output = tmpfile();
    char *generated;
    long length = -1;
    size_t read_count;
    char *loop_label;
    char *first_temp;

    if (output == NULL) {
        generator_test_fail("tmpfile selhal");
    }

    /* Připraví deklaraci a přiřazení řetězcové proměnné. */
    initial.kind = AST_STRING;
    initial.as.string_literal.data = "B";
    initial.as.string_literal.length = 1;
    declaration.kind = AST_VAR_DECL;
    declaration.as.var_decl.name = "text";
    declaration.as.var_decl.declared_type = TYPE_STRING;
    declaration.as.var_decl.is_mutable = true;
    declaration.as.var_decl.initializer = &initial;

    a.kind = AST_STRING;
    a.as.string_literal.data = "A";
    a.as.string_literal.length = 1;
    b.kind = AST_STRING;
    b.as.string_literal.data = "C";
    b.as.string_literal.length = 1;
    left.kind = AST_IDENTIFIER;
    left.as.identifier = "text";
    right.kind = AST_IDENTIFIER;
    right.as.identifier = "text";

    concat1.kind = AST_BINARY;
    concat1.as.binary.op = AST_OP_ADD;
    concat1.as.binary.left = &a;
    concat1.as.binary.right = &left;
    assignment1.kind = AST_ASSIGNMENT;
    assignment1.as.assignment.name = "text";
    assignment1.as.assignment.value = &concat1;

    /* Připraví vnořenou konkatenaci s opakovaným použitím proměnné. */
    concat2.kind = AST_BINARY;
    concat2.as.binary.op = AST_OP_ADD;
    concat2.as.binary.left = &left;
    concat2.as.binary.right = &b;
    concat3.kind = AST_BINARY;
    concat3.as.binary.op = AST_OP_ADD;
    concat3.as.binary.left = &concat2;
    concat3.as.binary.right = &right;
    assignment2.kind = AST_ASSIGNMENT;
    assignment2.as.assignment.name = "text";
    assignment2.as.assignment.value = &concat3;

    /* Sestaví cyklus obsahující konkatenaci. */
    condition_left.kind = AST_INT;
    condition_left.as.int_literal = 1;
    condition_right.kind = AST_INT;
    condition_right.as.int_literal = 2;
    condition.kind = AST_BINARY;
    condition.as.binary.op = AST_OP_LESS;
    condition.as.binary.left = &condition_left;
    condition.as.binary.right = &condition_right;
    loop_body.kind = AST_BLOCK;
    loop_body.as.block.statements = loop_statements;
    loop_body.as.block.count = 1;
    loop.kind = AST_WHILE;
    loop.as.while_stmt.condition = &condition;
    loop.as.while_stmt.body = &loop_body;

    body.kind = AST_BLOCK;
    body.as.block.statements = statements;
    body.as.block.count = 3;
    function.kind = AST_FUNCTION;
    function.as.function.name = "main";
    function.as.function.is_main = true;
    function.as.function.return_type = TYPE_UNIT;
    function.as.function.body = &body;
    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 1;

    if (generator_init(&generator, output) != 0 ||
        generator_emit_program(&generator, &program) != 0 ||
        fflush(output) != 0 || fseek(output, 0, SEEK_END) != 0 ||
        (length = ftell(output)) < 0 || fseek(output, 0, SEEK_SET) != 0) {
        generator_test_fail("generovani konkatenace selhalo");
    }

    generated = malloc((size_t)length + 1);
    if (generated == NULL) {
        generator_test_fail("alokace pro kontrolu kodu selhala");
    }
    read_count = fread(generated, 1, (size_t)length, output);
    if (read_count != (size_t)length) {
        generator_test_fail("cteni vygenerovaneho kodu selhalo");
    }
    generated[length] = '\0';

    /* Ověří použití dočasných proměnných a jejich deklaraci před cyklem. */
    first_temp = strstr(generated, "DEFVAR LF@%tmp");
    loop_label = strstr(generated, "LABEL %label");
    if (first_temp == NULL || loop_label == NULL || first_temp >= loop_label ||
        strstr(generated, "CONCAT LF@text ") != NULL ||
        strstr(generated, "MOVE LF@text string@A") != NULL ||
        strstr(generated, "MOVE LF@text LF@%tmp") == NULL ||
        strstr(generated, "CONCAT LF@%tmp") == NULL) {
        generator_test_fail(
            "konkatenace prepisuje zdroj nebo deklaruje promennou pozde");
    }

    free(generated);
    generator_destroy(&generator);
    if (fclose(output) != 0) {
        generator_test_fail("fclose selhal");
    }
    puts("test_generator_concat_alias: OK");
    return 0;
}
