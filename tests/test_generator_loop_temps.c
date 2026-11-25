/*
 * Ověřuje správné generování pomocných proměnných v cyklu while.
 * Testuje vnořený aritmetický výraz a kontroluje, že deklarace
 * dočasných proměnných vznikají před začátkem cyklu.
 * Zároveň ověřuje přítomnost aritmetických instrukcí ADD a MUL.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje správné generování pomocných
 * proměnných v cyklu while. Testuje vnořený aritmetický výraz a kontroluje,
 * že deklarace dočasných proměnných vznikají před začátkem cyklu. Zároveň
 * ověřuje přítomnost aritmetických instrukcí ADD a MUL. použij třeba
 * generator_init, generator_emit_program, generator_destroy.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    AstNode one = {0}, two = {0}, limit = {0};
    AstNode id = {0}, decl = {0}, cond = {0};
    AstNode plus = {0}, times = {0}, assign = {0};
    AstNode loop_body = {0}, loop = {0};
    AstNode main_body = {0}, fn = {0}, program = {0};

    AstNode *loop_stmts[] = {&assign};
    AstNode *main_stmts[] = {&decl, &loop};
    AstNode *functions[] = {&fn};

    Generator generator;
    FILE *file = tmpfile();
    char output[8192];
    size_t length;
    char *loop_label;
    char *temporary;

    /* Připraví celočíselné literály a identifikátor proměnné a. */
    one.kind = AST_INT;
    one.as.int_literal = 1;

    two.kind = AST_INT;
    two.as.int_literal = 2;

    limit.kind = AST_INT;
    limit.as.int_literal = 10;

    id.kind = AST_IDENTIFIER;
    id.as.identifier = "a";

    /* Deklaruje proměnnou a s počáteční hodnotou 1. */
    decl.kind = AST_VAR_DECL;
    decl.as.var_decl.name = "a";
    decl.as.var_decl.declared_type = TYPE_INT;
    decl.as.var_decl.is_mutable = true;
    decl.as.var_decl.initializer = &one;

    /* Připraví podmínku cyklu while: a < 10. */
    cond.kind = AST_BINARY;
    cond.as.binary.op = AST_OP_LESS;
    cond.as.binary.left = &id;
    cond.as.binary.right = &limit;

    /* Sestaví vnořený aritmetický výraz (a + 1) * 2. */
    plus.kind = AST_BINARY;
    plus.as.binary.op = AST_OP_ADD;
    plus.as.binary.left = &id;
    plus.as.binary.right = &one;

    times.kind = AST_BINARY;
    times.as.binary.op = AST_OP_MULTIPLY;
    times.as.binary.left = &plus;
    times.as.binary.right = &two;

    /* Připraví přiřazení výsledku výrazu do proměnné a. */
    assign.kind = AST_ASSIGNMENT;
    assign.as.assignment.name = "a";
    assign.as.assignment.value = &times;

    /* Sestaví tělo cyklu a samotnou konstrukci while. */
    loop_body.kind = AST_BLOCK;
    loop_body.as.block.statements = loop_stmts;
    loop_body.as.block.count = 1;

    loop.kind = AST_WHILE;
    loop.as.while_stmt.condition = &cond;
    loop.as.while_stmt.body = &loop_body;

    /* Sestaví funkci main a celý testovaný program. */
    main_body.kind = AST_BLOCK;
    main_body.as.block.statements = main_stmts;
    main_body.as.block.count = 2;

    fn.kind = AST_FUNCTION;
    fn.as.function.name = "main";
    fn.as.function.is_main = true;
    fn.as.function.return_type = TYPE_UNIT;
    fn.as.function.body = &main_body;

    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 1;

    /* Vygeneruje výsledný program v jazyce IFJcode26. */
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_program(&generator, &program) != 0) {
        generator_test_fail("loop generation failed");
    }

    generator_destroy(&generator);

    /* Načte vygenerovaný kód pro kontrolu deklarací a instrukcí. */
    if (fflush(file) != 0 || fseek(file, 0, SEEK_SET) != 0) {
        generator_test_fail("file read failed");
    }

    length = fread(output, 1, sizeof(output) - 1, file);
    output[length] = '\0';
    fclose(file);

    /* Vyhledá začátek cyklu a deklaraci pomocné proměnné. */
    loop_label = strstr(output, "LABEL %label0\n");
    temporary = strstr(output, "DEFVAR LF@%tmp1\n");

    /*
     * Ověří, že pomocná proměnná byla deklarována před cyklem.
     * Uvnitř cyklu nesmí vzniknout další deklarace DEFVAR.
     * Výpočet musí obsahovat instrukce ADD a MUL.
     */
    if (temporary == NULL || loop_label == NULL || temporary > loop_label ||
        strstr(loop_label, "DEFVAR LF@") != NULL ||
        strstr(loop_label, "ADD LF@") == NULL ||
        strstr(loop_label, "MUL LF@") == NULL) {
        generator_test_fail("temporary variable declared inside loop");
    }

    puts("test_generator_loop_temps: OK");
    return 0;
}
