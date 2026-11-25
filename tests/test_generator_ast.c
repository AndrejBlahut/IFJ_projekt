/*
 * Ověřuje generování instrukcí IFJcode26 z uzlů AST.
 * Testuje deklarace, přiřazení, aritmetické výrazy
 * a porovnávání celočíselných i desetinných hodnot.
 * Kontroluje vnořené výrazy, typové převody,
 * resolver identifikátorů a odmítání neplatných vstupů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování instrukcí IFJcode26 z uzlů
 * AST. Testuje deklarace, přiřazení, aritmetické výrazy a porovnávání
 * celočíselných i desetinných hodnot. Kontroluje vnořené výrazy, typové
 * převody, resolver identifikátorů a odmítání neplatných vstupů. Použij
 * např. generator_init, generator_emit_header, generator_emit_createframe.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *suffix;
    DataType a_type;
    DataType b_type;
    int invalid_operand;
} TestResolverContext;

static int resolve_test_identifier(void *context, const char *name,
                                   DataType *type, char *operand,
                                   size_t operand_size)
{
    TestResolverContext *resolver_context = context;
    const char *base_name;
    int written;

    if (resolver_context == NULL || name == NULL || type == NULL ||
        operand == NULL || operand_size == 0 ||
        resolver_context->suffix == NULL) {
        return -1;
    }
    if (strcmp(name, "a") == 0) {
        base_name = "a";
        *type = resolver_context->a_type;
    } else if (strcmp(name, "b") == 0) {
        base_name = "b";
        *type = resolver_context->b_type;
    } else {
        return -1;
    }
    if (resolver_context->invalid_operand) {
        written = snprintf(operand, operand_size, "invalid operand");
    } else {
        written = snprintf(operand, operand_size, "LF@%s_%s", base_name,
                           resolver_context->suffix);
    }
    return written < 0 || (size_t)written >= operand_size ? -1 : 0;
}

int main(void)
{
    Generator generator;
    FILE *file;

    /* Ověří deklaraci celočíselné proměnné z AST a neplatné vstupy. */
    {
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@counter\nMOVE LF@counter int@42\nEXIT int@0\n";
        AstNode declaration = {0};
        AstNode initializer = {0};

        declaration.kind = AST_VAR_DECL;
        declaration.as.var_decl.name = "counter";
        declaration.as.var_decl.declared_type = TYPE_INT;
        declaration.as.var_decl.initializer = &initializer;
        initializer.kind = AST_INT;
        initializer.as.int_literal = 42;
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_ast_int_var_decl(&generator, &declaration) != 0 ||
            generator_emit_exit(&generator, "int@0") != 0) {
            generator_test_fail("generovani AST deklarace selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_test_expect_failure(
            generator_emit_ast_int_var_decl(NULL, NULL),
            "NULL AST deklarace byla prijata");
        initializer.kind = AST_DOUBLE;
        generator_test_expect_failure(
            generator_emit_ast_int_var_decl(&generator, &declaration),
            "deklarace s neciselnym inicializatorem byla prijata");
        initializer.kind = AST_INT;
        declaration.as.var_decl.declared_type = TYPE_DOUBLE;
        generator_test_expect_failure(
            generator_emit_ast_int_var_decl(&generator, &declaration),
            "deklarace s neplatnym typem byla prijata");
        declaration.as.var_decl.declared_type = TYPE_INT;
        declaration.as.var_decl.name = "bad.name";
        generator_test_expect_failure(
            generator_emit_ast_int_var_decl(&generator, &declaration),
            "deklarace s neplatnym jmenem byla prijata");
    }

    /* Ověří deklarace Double a String včetně escapování znaků. */
    {
        static const char string_value[] = "A B#\\\n";
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@ratio\nMOVE LF@ratio float@0x1.4p+1\n"
            "DEFVAR LF@text\nMOVE LF@text string@A\\032B\\035\\092\\010\n"
            "EXIT int@0\n";
        AstNode double_declaration = {0};
        AstNode double_initializer = {0};
        AstNode string_declaration = {0};
        AstNode string_initializer = {0};
        char long_name[256];

        double_declaration.kind = AST_VAR_DECL;
        double_declaration.as.var_decl.name = "ratio";
        double_declaration.as.var_decl.declared_type = TYPE_DOUBLE;
        double_declaration.as.var_decl.initializer = &double_initializer;
        double_initializer.kind = AST_DOUBLE;
        double_initializer.as.double_literal = 2.5;
        string_declaration.kind = AST_VAR_DECL;
        string_declaration.as.var_decl.name = "text";
        string_declaration.as.var_decl.declared_type = TYPE_STRING;
        string_declaration.as.var_decl.initializer = &string_initializer;
        string_initializer.kind = AST_STRING;
        string_initializer.as.string_literal.data = (char *)string_value;
        string_initializer.as.string_literal.length = sizeof(string_value) - 1;
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_ast_var_decl(&generator, &double_declaration) != 0 ||
            generator_emit_ast_var_decl(&generator, &string_declaration) != 0 ||
            generator_emit_exit(&generator, "int@0") != 0) {
            generator_test_fail("generovani Double a String deklarace selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_test_expect_failure(
            generator_emit_ast_var_decl(NULL, &double_declaration),
            "NULL generator AST deklarace byl prijat");
        double_initializer.kind = AST_INT;
        generator_test_expect_failure(
            generator_emit_ast_var_decl(&generator, &double_declaration),
            "neplatna kombinace Double a Int byla prijata");
        double_initializer.kind = AST_DOUBLE;
        string_initializer.as.string_literal.data = NULL;
        generator_test_expect_failure(
            generator_emit_ast_var_decl(&generator, &string_declaration),
            "String bez dat byl prijat");
        string_initializer.as.string_literal.data = (char *)string_value;
        double_declaration.as.var_decl.declared_type = TYPE_BOOLEAN;
        generator_test_expect_failure(
            generator_emit_ast_var_decl(&generator, &double_declaration),
            "nepodporovany typ deklarace byl prijat");
        memset(long_name, 'a', sizeof(long_name) - 1);
        long_name[sizeof(long_name) - 1] = '\0';
        double_declaration.as.var_decl.declared_type = TYPE_DOUBLE;
        double_declaration.as.var_decl.name = long_name;
        generator_test_expect_failure(
            generator_emit_ast_var_decl(&generator, &double_declaration),
            "prilis dlouhe jmeno deklarace bylo prijato");
    }

    /* Ověří přiřazení hodnot Int, Double a String z AST. */
    {
        static const char string_value[] = "A B#\\\n";
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@counter\nDEFVAR LF@ratio\nDEFVAR LF@text\n"
            "MOVE LF@counter int@42\nMOVE LF@ratio float@0x1.4p+1\n"
            "MOVE LF@text string@A\\032B\\035\\092\\010\nEXIT int@0\n";
        AstNode int_assignment = {0};
        AstNode int_value = {0};
        AstNode double_assignment = {0};
        AstNode double_value = {0};
        AstNode string_assignment = {0};
        AstNode string_value_node = {0};
        AstNode invalid_assignment = {0};
        char long_name[256];

        int_assignment.kind = AST_ASSIGNMENT;
        int_assignment.as.assignment.name = "counter";
        int_assignment.as.assignment.value = &int_value;
        int_value.kind = AST_INT;
        int_value.as.int_literal = 42;
        double_assignment.kind = AST_ASSIGNMENT;
        double_assignment.as.assignment.name = "ratio";
        double_assignment.as.assignment.value = &double_value;
        double_value.kind = AST_DOUBLE;
        double_value.as.double_literal = 2.5;
        string_assignment.kind = AST_ASSIGNMENT;
        string_assignment.as.assignment.name = "text";
        string_assignment.as.assignment.value = &string_value_node;
        string_value_node.kind = AST_STRING;
        string_value_node.as.string_literal.data = (char *)string_value;
        string_value_node.as.string_literal.length = sizeof(string_value) - 1;
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "counter") != 0 ||
            generator_emit_defvar(&generator, "LF", "ratio") != 0 ||
            generator_emit_defvar(&generator, "LF", "text") != 0 ||
            generator_emit_ast_assignment(&generator, &int_assignment) != 0 ||
            generator_emit_ast_assignment(&generator, &double_assignment) !=
                0 ||
            generator_emit_ast_assignment(&generator, &string_assignment) !=
                0 ||
            generator_emit_exit(&generator, "int@0") != 0) {
            generator_test_fail("generovani AST prirazeni selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_test_expect_failure(
            generator_emit_ast_assignment(NULL, &int_assignment),
            "NULL generator AST prirazeni byl prijat");
        invalid_assignment.kind = AST_VAR_DECL;
        generator_test_expect_failure(
            generator_emit_ast_assignment(&generator, &invalid_assignment),
            "neplatny druh AST uzlu byl prijat");
        invalid_assignment.kind = AST_ASSIGNMENT;
        invalid_assignment.as.assignment.name = "counter";
        invalid_assignment.as.assignment.value = NULL;
        generator_test_expect_failure(
            generator_emit_ast_assignment(&generator, &invalid_assignment),
            "NULL hodnota prirazeni byla prijata");
        invalid_assignment.as.assignment.value = &string_value_node;
        string_value_node.kind = AST_BINARY;
        generator_test_expect_failure(
            generator_emit_ast_assignment(&generator, &invalid_assignment),
            "neplatna hodnota prirazeni byla prijata");
        string_value_node.kind = AST_STRING;
        string_value_node.as.string_literal.data = NULL;
        generator_test_expect_failure(
            generator_emit_ast_assignment(&generator, &string_assignment),
            "String bez dat byl prijat");
        string_value_node.as.string_literal.data = (char *)string_value;
        memset(long_name, 'a', sizeof(long_name) - 1);
        long_name[sizeof(long_name) - 1] = '\0';
        int_assignment.as.assignment.name = long_name;
        generator_test_expect_failure(
            generator_emit_ast_assignment(&generator, &int_assignment),
            "prilis dlouhe jmeno prirazeni bylo prijato");
    }

    /* Ověří celočíselné operace s literály a identifikátory. */
    {
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@result\nDEFVAR LF@left\nDEFVAR LF@right\n"
            "ADD LF@result int@2 int@3\n"
            "SUB LF@result int@2 int@3\nMUL LF@result int@2 int@3\n"
            "ADD LF@result LF@left int@2\n"
            "SUB LF@result int@2 LF@left\n"
            "MUL LF@result LF@left LF@right\n"
            "EXIT int@0\n";
        AstNode add = {0};
        AstNode subtract = {0};
        AstNode multiply = {0};
        AstNode left = {0};
        AstNode right = {0};
        AstNode left_identifier = {0};
        AstNode right_identifier = {0};
        AstNode invalid = {0};
        AstNode wrong_operand = {0};
        AstNode identifier_add = {0};
        AstNode identifier_subtract = {0};
        AstNode identifier_multiply = {0};
        char long_destination[256];

        left.kind = AST_INT;
        left.as.int_literal = 2;
        right.kind = AST_INT;
        right.as.int_literal = 3;
        add.kind = AST_BINARY;
        add.as.binary.op = AST_OP_ADD;
        add.as.binary.left = &left;
        add.as.binary.right = &right;
        subtract.kind = AST_BINARY;
        subtract.as.binary.op = AST_OP_SUBTRACT;
        subtract.as.binary.left = &left;
        subtract.as.binary.right = &right;
        multiply.kind = AST_BINARY;
        multiply.as.binary.op = AST_OP_MULTIPLY;
        multiply.as.binary.left = &left;
        multiply.as.binary.right = &right;
        left_identifier.kind = AST_IDENTIFIER;
        left_identifier.as.identifier = "left";
        right_identifier.kind = AST_IDENTIFIER;
        right_identifier.as.identifier = "right";
        identifier_add.kind = AST_BINARY;
        identifier_add.as.binary.op = AST_OP_ADD;
        identifier_add.as.binary.left = &left_identifier;
        identifier_add.as.binary.right = &left;
        identifier_subtract.kind = AST_BINARY;
        identifier_subtract.as.binary.op = AST_OP_SUBTRACT;
        identifier_subtract.as.binary.left = &left;
        identifier_subtract.as.binary.right = &left_identifier;
        identifier_multiply.kind = AST_BINARY;
        identifier_multiply.as.binary.op = AST_OP_MULTIPLY;
        identifier_multiply.as.binary.left = &left_identifier;
        identifier_multiply.as.binary.right = &right_identifier;
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_emit_defvar(&generator, "LF", "left") != 0 ||
            generator_emit_defvar(&generator, "LF", "right") != 0 ||
            generator_emit_ast_int_binary_expr(&generator, &add, "LF@result") !=
                0 ||
            generator_emit_ast_int_binary_expr(&generator, &subtract,
                                               "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(&generator, &multiply,
                                               "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(&generator, &identifier_add,
                                               "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(&generator, &identifier_subtract,
                                               "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(&generator, &identifier_multiply,
                                               "LF@result") != 0 ||
            generator_emit_exit(&generator, "int@0") != 0) {
            generator_test_fail("generovani AST binarnich vyrazu selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_test_expect_failure(
            generator_emit_ast_int_binary_expr(NULL, &add, "LF@result"),
            "NULL generator binarniho vyrazu byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_int_binary_expr(&generator, NULL, "LF@result"),
            "NULL binarni vyraz byl prijat");
        invalid.kind = AST_VAR_DECL;
        generator_test_expect_failure(
            generator_emit_ast_int_binary_expr(&generator, &invalid,
                                               "LF@result"),
            "neplatny druh uzlu binarniho vyrazu byl prijat");
        invalid.kind = AST_BINARY;
        invalid.as.binary.op = AST_OP_ADD;
        invalid.as.binary.left = NULL;
        invalid.as.binary.right = &right;
        generator_test_expect_failure(generator_emit_ast_int_binary_expr(
                                          &generator, &invalid, "LF@result"),
                                      "NULL levy operand byl prijat");
        invalid.as.binary.left = &left;
        invalid.as.binary.op = AST_OP_EQUAL;
        generator_test_expect_failure(generator_emit_ast_int_binary_expr(
                                          &generator, &invalid, "LF@result"),
                                      "nepodporovany operator byl prijat");
        invalid.as.binary.op = AST_OP_ADD;
        wrong_operand.kind = AST_DOUBLE;
        wrong_operand.as.double_literal = 3.0;
        invalid.as.binary.right = &wrong_operand;
        generator_test_expect_failure(generator_emit_ast_int_binary_expr(
                                          &generator, &invalid, "LF@result"),
                                      "neciselny operand byl prijat");
        invalid.as.binary.right = &right;
        invalid.as.binary.left = &left_identifier;
        left_identifier.as.identifier = NULL;
        generator_test_expect_failure(generator_emit_ast_int_binary_expr(
                                          &generator, &invalid, "LF@result"),
                                      "identifikator bez jmena byl prijat");
        left_identifier.as.identifier = "left";
        invalid.as.binary.left = &left;
        generator_test_expect_failure(
            generator_emit_ast_int_binary_expr(&generator, &invalid,
                                               "bad.name"),
            "neplatny cil binarniho vyrazu byl prijat");
        memset(long_destination, 'a', sizeof(long_destination) - 1);
        long_destination[sizeof(long_destination) - 1] = '\0';
        generator_test_expect_failure(
            generator_emit_ast_int_binary_expr(&generator, &invalid,
                                               long_destination),
            "prilis dlouhy cil binarniho vyrazu byl prijat");
    }

    /* Ověří vnořené celočíselné výrazy a pomocné proměnné. */
    {
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@result\nDEFVAR LF@a\nDEFVAR LF@b\n"
            "DEFVAR LF@%tmp0\nDEFVAR LF@%tmp1\n"
            "MUL LF@%tmp0 int@3 int@4\n"
            "ADD LF@result int@2 LF@%tmp0\n"
            "MUL LF@%tmp0 int@3 int@4\n"
            "ADD LF@result LF@a LF@%tmp0\n"
            "ADD LF@%tmp1 LF@a int@2\n"
            "MUL LF@result LF@%tmp1 LF@b\n"
            "EXIT int@0\n";
        AstNode two = {0};
        AstNode three = {0};
        AstNode four = {0};
        AstNode a = {0};
        AstNode b = {0};
        AstNode three_times_four = {0};
        AstNode two_plus_nested = {0};
        AstNode a_plus_nested = {0};
        AstNode a_plus_two = {0};
        AstNode nested_times_b = {0};
        FILE *nested_file = tmpfile();
        Generator nested_generator;

        two.kind = AST_INT;
        two.as.int_literal = 2;
        three.kind = AST_INT;
        three.as.int_literal = 3;
        four.kind = AST_INT;
        four.as.int_literal = 4;
        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";
        b.kind = AST_IDENTIFIER;
        b.as.identifier = "b";
        three_times_four.kind = AST_BINARY;
        three_times_four.as.binary.op = AST_OP_MULTIPLY;
        three_times_four.as.binary.left = &three;
        three_times_four.as.binary.right = &four;
        two_plus_nested.kind = AST_BINARY;
        two_plus_nested.as.binary.op = AST_OP_ADD;
        two_plus_nested.as.binary.left = &two;
        two_plus_nested.as.binary.right = &three_times_four;
        a_plus_nested.kind = AST_BINARY;
        a_plus_nested.as.binary.op = AST_OP_ADD;
        a_plus_nested.as.binary.left = &a;
        a_plus_nested.as.binary.right = &three_times_four;
        a_plus_two.kind = AST_BINARY;
        a_plus_two.as.binary.op = AST_OP_ADD;
        a_plus_two.as.binary.left = &a;
        a_plus_two.as.binary.right = &two;
        nested_times_b.kind = AST_BINARY;
        nested_times_b.as.binary.op = AST_OP_MULTIPLY;
        nested_times_b.as.binary.left = &a_plus_two;
        nested_times_b.as.binary.right = &b;

        if (nested_file == NULL ||
            generator_init(&nested_generator, nested_file) != 0 ||
            generator_emit_header(&nested_generator) != 0 ||
            generator_emit_createframe(&nested_generator) != 0 ||
            generator_emit_pushframe(&nested_generator) != 0 ||
            generator_emit_defvar(&nested_generator, "LF", "result") != 0 ||
            generator_emit_defvar(&nested_generator, "LF", "a") != 0 ||
            generator_emit_defvar(&nested_generator, "LF", "b") != 0 ||
            generator_prepare_ast_int_binary_expr(&nested_generator,
                                                  &two_plus_nested) != 0 ||
            generator_prepare_ast_int_binary_expr(&nested_generator,
                                                  &a_plus_nested) != 0 ||
            generator_prepare_ast_int_binary_expr(&nested_generator,
                                                  &two_plus_nested) != 0 ||
            generator_prepare_ast_int_binary_expr(&nested_generator,
                                                  &nested_times_b) != 0 ||
            generator_emit_ast_int_binary_expr(
                &nested_generator, &two_plus_nested, "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(
                &nested_generator, &a_plus_nested, "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(
                &nested_generator, &nested_times_b, "LF@result") != 0 ||
            generator_emit_exit(&nested_generator, "int@0") != 0) {
            generator_test_fail("generovani vnoreneho vyrazu selhalo");
        }
        generator_test_expect_text(nested_file, expected);
        if (fclose(nested_file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&nested_generator);
        if (nested_generator.ast_temp_bindings != NULL ||
            nested_generator.ast_temp_binding_count != 0 ||
            nested_generator.ast_temp_binding_capacity != 0) {
            generator_test_fail("destroy neuvolnil tabulku AST temporaru");
        }
    }

    /* Ověří víceúrovňové vnoření, opakované použití generátoru a chybové stavy. */
    {
        AstNode one = {0};
        AstNode two = {0};
        AstNode four = {0};
        AstNode identifier = {0};
        AstNode inner = {0};
        AstNode middle = {0};
        AstNode root = {0};
        AstNode invalid = {0};
        AstNode invalid_operand = {0};
        FILE *nested_file = tmpfile();
        Generator nested_generator;

        one.kind = AST_INT;
        one.as.int_literal = 1;
        two.kind = AST_INT;
        two.as.int_literal = 2;
        four.kind = AST_INT;
        four.as.int_literal = 4;
        identifier.kind = AST_IDENTIFIER;
        identifier.as.identifier = "a";
        inner.kind = AST_BINARY;
        inner.as.binary.op = AST_OP_ADD;
        inner.as.binary.left = &one;
        inner.as.binary.right = &two;
        middle.kind = AST_BINARY;
        middle.as.binary.op = AST_OP_MULTIPLY;
        middle.as.binary.left = &inner;
        middle.as.binary.right = &identifier;
        root.kind = AST_BINARY;
        root.as.binary.op = AST_OP_ADD;
        root.as.binary.left = &middle;
        root.as.binary.right = &four;

        if (nested_file == NULL ||
            generator_init(&nested_generator, nested_file) != 0 ||
            generator_emit_header(&nested_generator) != 0 ||
            generator_emit_createframe(&nested_generator) != 0 ||
            generator_emit_pushframe(&nested_generator) != 0 ||
            generator_emit_defvar(&nested_generator, "LF", "result") != 0 ||
            generator_emit_defvar(&nested_generator, "LF", "a") != 0 ||
            generator_prepare_ast_int_binary_expr(&nested_generator, &root) !=
                0 ||
            generator_emit_ast_int_binary_expr(&nested_generator, &root,
                                               "LF@result") != 0) {
            generator_test_fail("viceurovnove vnorenie vyrazu selhalo");
        }
        generator_test_expect_text(nested_file,
                                   ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
                                   "DEFVAR LF@result\nDEFVAR LF@a\n"
                                   "DEFVAR LF@%tmp0\nDEFVAR LF@%tmp1\n"
                                   "ADD LF@%tmp0 int@1 int@2\n"
                                   "MUL LF@%tmp1 LF@%tmp0 LF@a\n"
                                   "ADD LF@result LF@%tmp1 int@4\n");
        generator_destroy(&nested_generator);
        if (fclose(nested_file) != 0) {
            generator_test_fail("fclose selhal");
        }
        if (nested_generator.ast_temp_bindings != NULL ||
            nested_generator.ast_temp_binding_count != 0 ||
            nested_generator.ast_temp_binding_capacity != 0) {
            generator_test_fail("destroy neuvolnil tabulku AST temporaru");
        }

        nested_file = tmpfile();
        if (nested_file == NULL ||
            generator_init(&nested_generator, nested_file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        if (generator_prepare_ast_int_binary_expr(&nested_generator, &root) !=
                0 ||
            generator_emit_ast_int_binary_expr(&nested_generator, &root,
                                               "LF@result") != 0) {
            generator_test_fail("opakovane pouziti Generator selhalo");
        }
        if (fclose(nested_file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&nested_generator);

        nested_file = tmpfile();
        if (nested_file == NULL ||
            generator_init(&nested_generator, nested_file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        generator_test_expect_failure(
            generator_emit_ast_int_binary_expr(&nested_generator, &root,
                                               "LF@result"),
            "nepripraveny vnorene vyraz byl prijat");
        if (fclose(nested_file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&nested_generator);

        invalid.kind = AST_BINARY;
        invalid.as.binary.op = AST_OP_ADD;
        invalid.as.binary.left = &one;
        invalid.as.binary.right = &invalid_operand;
        invalid_operand.kind = AST_DOUBLE;
        invalid_operand.as.double_literal = 3.0;
        nested_file = tmpfile();
        if (nested_file == NULL ||
            generator_init(&nested_generator, nested_file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        generator_test_expect_failure(
            generator_prepare_ast_int_binary_expr(&nested_generator, &invalid),
            "neplatny AST vnoreneho vyrazu byl prijat");
        if (fclose(nested_file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&nested_generator);
    }

    /* Ověří celočíselné dělení a odmítnutí neplatných operandů. */
    {
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@result\nDEFVAR LF@a\nDEFVAR LF@b\n"
            "DEFVAR LF@%tmp0\n"
            "IDIV LF@result int@7 int@2\n"
            "IDIV LF@result LF@a int@2\n"
            "IDIV LF@result int@8 LF@b\n"
            "ADD LF@%tmp0 int@2 int@2\n"
            "IDIV LF@result int@8 LF@%tmp0\n";
        AstNode seven = {0};
        AstNode eight = {0};
        AstNode two = {0};
        AstNode a = {0};
        AstNode b = {0};
        AstNode nested_add = {0};
        AstNode divide_literal = {0};
        AstNode divide_identifier_left = {0};
        AstNode divide_identifier_right = {0};
        AstNode divide_nested = {0};
        AstNode invalid = {0};
        AstNode invalid_operand = {0};
        FILE *file = tmpfile();
        Generator generator;

        seven.kind = AST_INT;
        seven.as.int_literal = 7;
        eight.kind = AST_INT;
        eight.as.int_literal = 8;
        two.kind = AST_INT;
        two.as.int_literal = 2;
        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";
        b.kind = AST_IDENTIFIER;
        b.as.identifier = "b";
        nested_add.kind = AST_BINARY;
        nested_add.as.binary.op = AST_OP_ADD;
        nested_add.as.binary.left = &two;
        nested_add.as.binary.right = &two;
        divide_literal.kind = AST_BINARY;
        divide_literal.as.binary.op = AST_OP_DIVIDE;
        divide_literal.as.binary.left = &seven;
        divide_literal.as.binary.right = &two;
        divide_identifier_left.kind = AST_BINARY;
        divide_identifier_left.as.binary.op = AST_OP_DIVIDE;
        divide_identifier_left.as.binary.left = &a;
        divide_identifier_left.as.binary.right = &two;
        divide_identifier_right.kind = AST_BINARY;
        divide_identifier_right.as.binary.op = AST_OP_DIVIDE;
        divide_identifier_right.as.binary.left = &eight;
        divide_identifier_right.as.binary.right = &b;
        divide_nested.kind = AST_BINARY;
        divide_nested.as.binary.op = AST_OP_DIVIDE;
        divide_nested.as.binary.left = &eight;
        divide_nested.as.binary.right = &nested_add;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_emit_defvar(&generator, "LF", "a") != 0 ||
            generator_emit_defvar(&generator, "LF", "b") != 0 ||
            generator_prepare_ast_int_binary_expr(&generator, &divide_nested) !=
                0 ||
            generator_emit_ast_int_binary_expr(&generator, &divide_literal,
                                               "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(
                &generator, &divide_identifier_left, "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(
                &generator, &divide_identifier_right, "LF@result") != 0 ||
            generator_emit_ast_int_binary_expr(&generator, &divide_nested,
                                               "LF@result") != 0) {
            generator_test_fail("generovani celo-ciselneho deleni selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);

        invalid.kind = AST_BINARY;
        invalid.as.binary.op = AST_OP_DIVIDE;
        invalid.as.binary.left = &eight;
        invalid.as.binary.right = &invalid_operand;
        invalid_operand.kind = AST_DOUBLE;
        invalid_operand.as.double_literal = 2.0;
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        generator_test_expect_failure(
            generator_prepare_ast_int_binary_expr(&generator, &invalid),
            "Double operand celo-ciselneho deleni byl prijat");
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);

        invalid.as.binary.op = AST_OP_EQUAL;
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        generator_test_expect_failure(
            generator_prepare_ast_int_binary_expr(&generator, &invalid),
            "nepodporovany operator byl prijat");
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);

        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        generator_test_expect_failure(
            generator_emit_ast_int_binary_expr(&generator, &divide_nested,
                                               "LF@result"),
            "nepripraveny delici vyraz byl prijat");
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří základní aritmetické operace s hodnotami Double. */
    {
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@result\n"
            "ADD LF@result float@0x1.8p+0 float@0x1p-1\n"
            "SUB LF@result float@0x1p+2 float@0x1.8p+0\n"
            "MUL LF@result float@0x1p+1 float@0x1p-1\n"
            "DIV LF@result float@0x1p+2 float@0x1p+1\n";
        AstNode left = {0};
        AstNode right = {0};
        AstNode add = {0};
        AstNode subtract = {0};
        AstNode multiply = {0};
        AstNode divide = {0};
        AstNode int_operand = {0};
        AstNode identifier_operand = {0};
        AstNode nested_operand = {0};
        FILE *file = tmpfile();
        Generator generator;

        left.kind = AST_DOUBLE;
        right.kind = AST_DOUBLE;
        add.kind = AST_BINARY;
        add.as.binary.op = AST_OP_ADD;
        add.as.binary.left = &left;
        add.as.binary.right = &right;
        left.as.double_literal = 1.5;
        right.as.double_literal = 0.5;
        subtract = add;
        subtract.as.binary.op = AST_OP_SUBTRACT;
        multiply = add;
        multiply.as.binary.op = AST_OP_MULTIPLY;
        divide = add;
        divide.as.binary.op = AST_OP_DIVIDE;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0) {
            generator_test_fail("generovani Double vyrazu selhalo");
        }
        if (generator_emit_ast_double_binary_expr(&generator, &add,
                                                  "LF@result") != 0) {
            generator_test_fail("generovani Double scitani selhalo");
        }
        left.as.double_literal = 4.0;
        right.as.double_literal = 1.5;
        if (generator_emit_ast_double_binary_expr(&generator, &subtract,
                                                  "LF@result") != 0) {
            generator_test_fail("generovani Double odcitani selhalo");
        }
        left.as.double_literal = 2.0;
        right.as.double_literal = 0.5;
        if (generator_emit_ast_double_binary_expr(&generator, &multiply,
                                                  "LF@result") != 0) {
            generator_test_fail("generovani Double nasobeni selhalo");
        }
        left.as.double_literal = 4.0;
        right.as.double_literal = 2.0;
        if (generator_emit_ast_double_binary_expr(&generator, &divide,
                                                  "LF@result") != 0) {
            generator_test_fail("generovani Double deleni selhalo");
        }
        generator_test_expect_text(file, expected);

        int_operand.kind = AST_INT;
        int_operand.as.int_literal = 2;
        add.as.binary.left = &int_operand;
        generator_test_expect_failure(generator_emit_ast_double_binary_expr(
                                          &generator, &add, "LF@result"),
                                      "Int operand Double vyrazu byl prijat");
        add.as.binary.left = &left;
        identifier_operand.kind = AST_IDENTIFIER;
        identifier_operand.as.identifier = "ratio";
        add.as.binary.right = &identifier_operand;
        generator_test_expect_failure(generator_emit_ast_double_binary_expr(
                                          &generator, &add, "LF@result"),
                                      "identifier Double vyrazu byl prijat");
        add.as.binary.right = &right;
        nested_operand.kind = AST_BINARY;
        nested_operand.as.binary.op = AST_OP_ADD;
        nested_operand.as.binary.left = &left;
        nested_operand.as.binary.right = &right;
        add.as.binary.right = &nested_operand;
        generator_test_expect_failure(generator_emit_ast_double_binary_expr(
                                          &generator, &add, "LF@result"),
                                      "vnoreny Double vyraz byl prijat");
        add.as.binary.right = &right;
        add.as.binary.op = AST_OP_EQUAL;
        generator_test_expect_failure(
            generator_emit_ast_double_binary_expr(&generator, &add,
                                                  "LF@result"),
            "nepodporovany operator Double vyrazu byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_double_binary_expr(NULL, &add, "LF@result"),
            "NULL generator Double vyrazu byl prijat");
        generator_test_expect_failure(generator_emit_ast_double_binary_expr(
                                          &generator, NULL, "LF@result"),
                                      "NULL Double vyraz byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_double_binary_expr(&generator, &add, "bad.name"),
            "neplatny cil Double vyrazu byl prijat");
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří smíšené číselné výrazy a převody Int na Double. */
    {
        static const char expected[] = ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "DEFVAR LF@%tmp0\n"
                                       "DEFVAR LF@%tmp1\n"
                                       "DEFVAR LF@%tmp2\n"
                                       "DEFVAR LF@%tmp3\n"
                                       "DEFVAR LF@%tmp4\n"
                                       "INT2FLOAT LF@%tmp0 int@2\n"
                                       "ADD LF@result LF@%tmp0 float@0x1.cp+1\n"
                                       "INT2FLOAT LF@%tmp1 int@2\n"
                                       "SUB LF@result float@0x1.cp+1 LF@%tmp1\n"
                                       "INT2FLOAT LF@%tmp2 int@2\n"
                                       "MUL LF@result LF@%tmp2 float@0x1.cp+1\n"
                                       "IDIV LF@result int@7 int@2\n"
                                       "INT2FLOAT LF@%tmp3 int@2\n"
                                       "DIV LF@result float@0x1.cp+2 LF@%tmp3\n"
                                       "INT2FLOAT LF@%tmp4 int@7\n"
                                       "DIV LF@result LF@%tmp4 float@0x1p+1\n";
        AstNode int_two = {0};
        AstNode int_seven = {0};
        AstNode double_two = {0};
        AstNode double_three_half = {0};
        AstNode double_seven = {0};
        AstNode expression_add = {0};
        AstNode expression_sub = {0};
        AstNode expression_mul = {0};
        AstNode expression_int_div = {0};
        AstNode expression_double_div = {0};
        AstNode expression_reverse_div = {0};
        FILE *file = tmpfile();
        Generator generator;

        int_two.kind = AST_INT;
        int_two.as.int_literal = 2;
        int_seven.kind = AST_INT;
        int_seven.as.int_literal = 7;
        double_two.kind = AST_DOUBLE;
        double_two.as.double_literal = 2.0;
        double_three_half.kind = AST_DOUBLE;
        double_three_half.as.double_literal = 3.5;
        double_seven.kind = AST_DOUBLE;
        double_seven.as.double_literal = 7.0;

        expression_add.kind = AST_BINARY;
        expression_add.as.binary.op = AST_OP_ADD;
        expression_add.as.binary.left = &int_two;
        expression_add.as.binary.right = &double_three_half;
        expression_sub = expression_add;
        expression_sub.as.binary.op = AST_OP_SUBTRACT;
        expression_sub.as.binary.left = &double_three_half;
        expression_sub.as.binary.right = &int_two;
        expression_mul = expression_add;
        expression_mul.as.binary.op = AST_OP_MULTIPLY;
        expression_int_div = expression_add;
        expression_int_div.as.binary.op = AST_OP_DIVIDE;
        expression_int_div.as.binary.left = &int_seven;
        expression_int_div.as.binary.right = &int_two;
        expression_double_div = expression_add;
        expression_double_div.as.binary.op = AST_OP_DIVIDE;
        expression_double_div.as.binary.left = &double_seven;
        expression_double_div.as.binary.right = &int_two;
        expression_reverse_div = expression_add;
        expression_reverse_div.as.binary.op = AST_OP_DIVIDE;
        expression_reverse_div.as.binary.left = &int_seven;
        expression_reverse_div.as.binary.right = &double_two;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_numeric_expr(&generator, &expression_add) !=
                0 ||
            generator_prepare_ast_numeric_expr(&generator, &expression_sub) !=
                0 ||
            generator_prepare_ast_numeric_expr(&generator, &expression_mul) !=
                0 ||
            generator_prepare_ast_numeric_expr(&generator,
                                               &expression_int_div) != 0 ||
            generator_prepare_ast_numeric_expr(&generator,
                                               &expression_double_div) != 0 ||
            generator_prepare_ast_numeric_expr(&generator,
                                               &expression_reverse_div) != 0 ||
            generator_prepare_ast_numeric_expr(&generator, &expression_add) !=
                0 ||
            generator_emit_ast_numeric_expr(&generator, &expression_add,
                                            "LF@result") != 0 ||
            generator_emit_ast_numeric_expr(&generator, &expression_sub,
                                            "LF@result") != 0 ||
            generator_emit_ast_numeric_expr(&generator, &expression_mul,
                                            "LF@result") != 0 ||
            generator_emit_ast_numeric_expr(&generator, &expression_int_div,
                                            "LF@result") != 0 ||
            generator_emit_ast_numeric_expr(&generator, &expression_double_div,
                                            "LF@result") != 0 ||
            generator_emit_ast_numeric_expr(&generator, &expression_reverse_div,
                                            "LF@result") != 0) {
            generator_test_fail(
                "generovani plochych numerickych vyrazu selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří odmítnutí nepřipravených a nepodporovaných číselných výrazů. */
    {
        AstNode integer = {0};
        AstNode decimal = {0};
        AstNode identifier = {0};
        AstNode nested = {0};
        AstNode invalid = {0};
        FILE *file = tmpfile();
        Generator generator;

        integer.kind = AST_INT;
        integer.as.int_literal = 2;
        decimal.kind = AST_DOUBLE;
        decimal.as.double_literal = 3.5;
        identifier.kind = AST_IDENTIFIER;
        identifier.as.identifier = "value";
        nested.kind = AST_BINARY;
        nested.as.binary.op = AST_OP_ADD;
        nested.as.binary.left = &integer;
        nested.as.binary.right = &decimal;
        invalid.kind = AST_BINARY;
        invalid.as.binary.op = AST_OP_EQUAL;
        invalid.as.binary.left = &integer;
        invalid.as.binary.right = &decimal;

        if (file == NULL || generator_init(&generator, file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        {
            AstNode mixed = {0};
            mixed.kind = AST_BINARY;
            mixed.as.binary.op = AST_OP_ADD;
            mixed.as.binary.left = &integer;
            mixed.as.binary.right = &decimal;
            generator_test_expect_failure(
                generator_emit_ast_numeric_expr(&generator, &mixed,
                                                "LF@result"),
                "nepripraveny smiseny vyraz byl prijat");
        }
        AstNode outer = {0};
        outer.kind = AST_BINARY;
        outer.as.binary.op = AST_OP_MULTIPLY;
        outer.as.binary.left = &nested;
        outer.as.binary.right = &integer;

        generator_test_expect_failure(
            generator_prepare_ast_numeric_expr(&generator, &outer),
            "vnoreny numericky vyraz byl prijat");
        nested.as.binary.left = &identifier;
        generator_test_expect_failure(
            generator_prepare_ast_numeric_expr(&generator, &nested),
            "identifier numerickeho vyrazu byl prijat");
        generator_test_expect_failure(
            generator_prepare_ast_numeric_expr(&generator, &invalid),
            "nepodporovany operator numerickeho vyrazu byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr(&generator, &nested, "LF@result"),
            "neplatny numericky AST uzel byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr(&generator, &invalid, "LF@result"),
            "neplatny operator numerickeho vyrazu byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr(&generator, &nested, "bad.name"),
            "neplatny cil numerickeho vyrazu byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr(NULL, &nested, "LF@result"),
            "NULL generator numerickeho vyrazu byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr(&generator, NULL, "LF@result"),
            "NULL numericky vyraz byl prijat");
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří výrazy s identifikátory pomocí typového resolveru. */
    {
        static const char expected[] =
            ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
            "DEFVAR LF@result\n"
            "DEFVAR LF@%tmp0\n"
            "DEFVAR LF@%tmp1\n"
            "DEFVAR LF@%tmp2\n"
            "ADD LF@result LF@a_inner int@2\n"
            "ADD LF@result int@2 LF@a_inner\n"
            "IDIV LF@result LF@a_inner LF@b_inner\n"
            "INT2FLOAT LF@%tmp0 LF@a_inner\n"
            "ADD LF@result LF@%tmp0 float@0x1.4p+1\n"
            "INT2FLOAT LF@%tmp1 LF@a_inner\n"
            "ADD LF@result float@0x1.4p+1 LF@%tmp1\n"
            "INT2FLOAT LF@%tmp2 LF@a_outer\n"
            "ADD LF@result LF@%tmp2 float@0x1.4p+1\n";
        TestResolverContext inner_context = {"inner", TYPE_INT, TYPE_INT, 0};
        TestResolverContext outer_context = {"outer", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver inner_resolver = {resolve_test_identifier,
                                                &inner_context};
        GeneratorTypeResolver outer_resolver = {resolve_test_identifier,
                                                &outer_context};
        AstNode integer_two = {0};
        AstNode decimal_two_half = {0};
        AstNode identifier_a = {0};
        AstNode identifier_b = {0};
        AstNode add_identifier_int = {0};
        AstNode add_int_identifier = {0};
        AstNode add_identifiers = {0};
        AstNode add_identifier_double = {0};
        AstNode add_double_identifier = {0};
        AstNode divide_identifiers = {0};
        FILE *file = tmpfile();
        Generator generator;

        integer_two.kind = AST_INT;
        integer_two.as.int_literal = 2;
        decimal_two_half.kind = AST_DOUBLE;
        decimal_two_half.as.double_literal = 2.5;
        identifier_a.kind = AST_IDENTIFIER;
        identifier_a.as.identifier = "a";
        identifier_b.kind = AST_IDENTIFIER;
        identifier_b.as.identifier = "b";

        add_identifier_int.kind = AST_BINARY;
        add_identifier_int.as.binary.op = AST_OP_ADD;
        add_identifier_int.as.binary.left = &identifier_a;
        add_identifier_int.as.binary.right = &integer_two;
        add_int_identifier = add_identifier_int;
        add_int_identifier.as.binary.left = &integer_two;
        add_int_identifier.as.binary.right = &identifier_a;
        add_identifiers = add_identifier_int;
        add_identifiers.as.binary.right = &identifier_b;
        add_identifier_double = add_identifier_int;
        add_identifier_double.as.binary.right = &decimal_two_half;
        add_double_identifier = add_identifier_double;
        add_double_identifier.as.binary.left = &decimal_two_half;
        add_double_identifier.as.binary.right = &identifier_a;
        divide_identifiers = add_identifiers;
        divide_identifiers.as.binary.op = AST_OP_DIVIDE;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &add_identifier_double, &inner_resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &add_double_identifier, &inner_resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &add_identifier_double, &inner_resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &add_identifier_double, &outer_resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &add_identifier_int, "LF@result",
                &inner_resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &add_int_identifier, "LF@result",
                &inner_resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &divide_identifiers, "LF@result",
                &inner_resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &add_identifier_double, "LF@result",
                &inner_resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &add_double_identifier, "LF@result",
                &inner_resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &add_identifier_double, "LF@result",
                &outer_resolver) != 0) {
            generator_test_fail("generovani resolverovych vyrazu selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří chybové stavy při vyhodnocování identifikátorů. */
    {
        TestResolverContext invalid_type_context = {"invalid", TYPE_STRING,
                                                    TYPE_INT, 0};
        TestResolverContext invalid_operand_context = {"invalid", TYPE_INT,
                                                       TYPE_INT, 1};
        GeneratorTypeResolver invalid_type_resolver = {resolve_test_identifier,
                                                       &invalid_type_context};
        GeneratorTypeResolver invalid_operand_resolver = {
            resolve_test_identifier, &invalid_operand_context};
        AstNode integer = {0};
        AstNode decimal = {0};
        AstNode identifier = {0};
        AstNode mixed = {0};
        FILE *file = tmpfile();
        Generator generator;

        integer.kind = AST_INT;
        integer.as.int_literal = 2;
        decimal.kind = AST_DOUBLE;
        decimal.as.double_literal = 2.5;
        identifier.kind = AST_IDENTIFIER;
        identifier.as.identifier = "a";
        mixed.kind = AST_BINARY;
        mixed.as.binary.op = AST_OP_ADD;
        mixed.as.binary.left = &identifier;
        mixed.as.binary.right = &decimal;

        if (file == NULL || generator_init(&generator, file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        generator_test_expect_failure(
            generator_prepare_ast_numeric_expr_with_resolver(&generator, &mixed,
                                                             NULL),
            "vyraz bez resolveru byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr_with_resolver(&generator, &mixed,
                                                          "LF@result", NULL),
            "emise bez resolveru byla prijata");
        generator_test_expect_failure(
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &mixed, &invalid_type_resolver),
            "neplatny typ identifikatoru byl prijat");
        generator_test_expect_failure(
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &mixed, &invalid_operand_resolver),
            "neplatny operand identifikatoru byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &mixed, "LF@result", &invalid_operand_resolver),
            "neplatny operand pri emisi byl prijat");
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &mixed, "invalid", &invalid_operand_resolver),
            "neplatny cil resolveroveho vyrazu byl prijat");
        if (generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &integer, &invalid_operand_resolver) != 0) {
            generator_test_fail("samostatny ciselny literal byl odmitnut");
        }
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří složitější vnořené výrazy s resolverem a typovými převody. */
    {
        static const char expected[] = ".IFJcode26\nCREATEFRAME\nPUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "DEFVAR LF@%tmp0\n"
                                       "DEFVAR LF@%tmp1\n"
                                       "DEFVAR LF@%tmp2\n"
                                       "DEFVAR LF@%tmp3\n"
                                       "DEFVAR LF@%tmp4\n"
                                       "DEFVAR LF@%tmp5\n"
                                       "DEFVAR LF@%tmp6\n"
                                       "DEFVAR LF@%tmp7\n"
                                       "DEFVAR LF@%tmp8\n"
                                       "ADD LF@%tmp0 LF@a_inner int@2\n"
                                       "INT2FLOAT LF@%tmp1 LF@%tmp0\n"
                                       "MUL LF@result LF@%tmp1 float@0x1.cp+1\n"
                                       "MUL LF@%tmp2 int@3 int@4\n"
                                       "ADD LF@result LF@a_inner LF@%tmp2\n"
                                       "INT2FLOAT LF@%tmp4 LF@a_inner\n"
                                       "ADD LF@%tmp3 float@0x1.4p+1 LF@%tmp4\n"
                                       "INT2FLOAT LF@%tmp5 LF@b_inner\n"
                                       "DIV LF@result LF@%tmp3 LF@%tmp5\n"
                                       "ADD LF@%tmp0 LF@a_inner int@2\n"
                                       "INT2FLOAT LF@%tmp1 LF@%tmp0\n"
                                       "MUL LF@%tmp6 LF@%tmp1 float@0x1.cp+1\n"
                                       "MUL LF@%tmp2 int@3 int@4\n"
                                       "ADD LF@%tmp7 LF@a_inner LF@%tmp2\n"
                                       "INT2FLOAT LF@%tmp8 LF@%tmp7\n"
                                       "ADD LF@result LF@%tmp6 LF@%tmp8\n";
        TestResolverContext context = {"inner", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};
        AstNode int_two = {0};
        AstNode int_three = {0};
        AstNode int_four = {0};
        AstNode double_two_half = {0};
        AstNode double_three_half = {0};
        AstNode identifier_a = {0};
        AstNode identifier_b = {0};
        AstNode add_a_two = {0};
        AstNode multiply_left = {0};
        AstNode multiply_three_four = {0};
        AstNode add_right = {0};
        AstNode add_two_half_a = {0};
        AstNode divide_root = {0};
        AstNode multi_root = {0};
        FILE *file = tmpfile();
        Generator generator;

        int_two.kind = AST_INT;
        int_two.as.int_literal = 2;
        int_three.kind = AST_INT;
        int_three.as.int_literal = 3;
        int_four.kind = AST_INT;
        int_four.as.int_literal = 4;
        double_two_half.kind = AST_DOUBLE;
        double_two_half.as.double_literal = 2.5;
        double_three_half.kind = AST_DOUBLE;
        double_three_half.as.double_literal = 3.5;
        identifier_a.kind = AST_IDENTIFIER;
        identifier_a.as.identifier = "a";
        identifier_b.kind = AST_IDENTIFIER;
        identifier_b.as.identifier = "b";

        add_a_two.kind = AST_BINARY;
        add_a_two.as.binary.op = AST_OP_ADD;
        add_a_two.as.binary.left = &identifier_a;
        add_a_two.as.binary.right = &int_two;
        multiply_left.kind = AST_BINARY;
        multiply_left.as.binary.op = AST_OP_MULTIPLY;
        multiply_left.as.binary.left = &add_a_two;
        multiply_left.as.binary.right = &double_three_half;

        multiply_three_four.kind = AST_BINARY;
        multiply_three_four.as.binary.op = AST_OP_MULTIPLY;
        multiply_three_four.as.binary.left = &int_three;
        multiply_three_four.as.binary.right = &int_four;
        add_right.kind = AST_BINARY;
        add_right.as.binary.op = AST_OP_ADD;
        add_right.as.binary.left = &identifier_a;
        add_right.as.binary.right = &multiply_three_four;

        add_two_half_a.kind = AST_BINARY;
        add_two_half_a.as.binary.op = AST_OP_ADD;
        add_two_half_a.as.binary.left = &double_two_half;
        add_two_half_a.as.binary.right = &identifier_a;
        divide_root.kind = AST_BINARY;
        divide_root.as.binary.op = AST_OP_DIVIDE;
        divide_root.as.binary.left = &add_two_half_a;
        divide_root.as.binary.right = &identifier_b;

        multi_root.kind = AST_BINARY;
        multi_root.as.binary.op = AST_OP_ADD;
        multi_root.as.binary.left = &multiply_left;
        multi_root.as.binary.right = &add_right;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &multiply_left, &resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &add_right, &resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &divide_root, &resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &multiply_left, &resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &multi_root, &resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &multiply_left, "LF@result", &resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &add_right, "LF@result", &resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &divide_root, "LF@result", &resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &multi_root, "LF@result", &resolver) != 0) {

            generator_test_fail(
                "generovani vnorenych resolverovych vyrazu selhalo");
        }
        generator_test_expect_text(file, expected);
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří odmítnutí nepřipraveného vnořeného výrazu. */
    {
        TestResolverContext context = {"nested", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};
        AstNode one = {0};
        AstNode two = {0};
        AstNode three = {0};
        AstNode nested = {0};
        AstNode root = {0};
        AstNode invalid = {0};
        FILE *file = tmpfile();
        Generator generator;

        one.kind = AST_INT;
        one.as.int_literal = 1;
        two.kind = AST_INT;
        two.as.int_literal = 2;
        three.kind = AST_INT;
        three.as.int_literal = 3;
        nested.kind = AST_BINARY;
        nested.as.binary.op = AST_OP_ADD;
        nested.as.binary.left = &one;
        nested.as.binary.right = &two;
        root.kind = AST_BINARY;
        root.as.binary.op = AST_OP_MULTIPLY;
        root.as.binary.left = &nested;
        root.as.binary.right = &three;
        invalid = root;
        invalid.as.binary.op = AST_OP_EQUAL;

        if (file == NULL || generator_init(&generator, file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }
        generator_test_expect_failure(
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &root, "LF@result", &resolver),
            "nepripraveny vnoreny vyraz byl prijat");
        generator_test_expect_failure(
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &invalid, &resolver),
            "neplatny vnoreny AST byl prijat");
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
        generator_destroy(&generator);
    }

    /* Ověří generování samostatných číselných literálů a identifikátorů. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "MOVE LF@result int@42\n"
                                       "MOVE LF@result float@0x1.4p+1\n"
                                       "MOVE LF@result LF@a_single\n";

        TestResolverContext context = {"single", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};
        AstNode integer = {0};
        AstNode decimal = {0};
        AstNode identifier = {0};
        FILE *file = tmpfile();
        Generator generator;

        integer.kind = AST_INT;
        integer.as.int_literal = 42;

        decimal.kind = AST_DOUBLE;
        decimal.as.double_literal = 2.5;

        identifier.kind = AST_IDENTIFIER;
        identifier.as.identifier = "a";

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &integer, &resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &decimal, &resolver) != 0 ||
            generator_prepare_ast_numeric_expr_with_resolver(
                &generator, &identifier, &resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &integer, "LF@result", &resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &decimal, "LF@result", &resolver) != 0 ||
            generator_emit_ast_numeric_expr_with_resolver(
                &generator, &identifier, "LF@result", &resolver) != 0) {
            generator_test_fail(
                "generovani samostatnych numerickych vyrazu selhalo");
        }

        generator_test_expect_text(file, expected);

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }

        generator_destroy(&generator);
    }

    /* Ověří generování relačních operátorů a jejich negací. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "EQ LF@result int@2 int@3\n"
                                       "EQ LF@result int@2 int@3\n"
                                       "NOT LF@result LF@result\n"
                                       "LT LF@result int@2 int@3\n"
                                       "GT LF@result int@2 int@3\n"
                                       "NOT LF@result LF@result\n"
                                       "GT LF@result int@2 int@3\n"
                                       "LT LF@result int@2 int@3\n"
                                       "NOT LF@result LF@result\n";

        FILE *file = tmpfile();
        Generator generator;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_emit_comparison(&generator, AST_OP_EQUAL, "LF@result",
                                      "int@2", "int@3") != 0 ||
            generator_emit_comparison(&generator, AST_OP_NOT_EQUAL, "LF@result",
                                      "int@2", "int@3") != 0 ||
            generator_emit_comparison(&generator, AST_OP_LESS, "LF@result",
                                      "int@2", "int@3") != 0 ||
            generator_emit_comparison(&generator, AST_OP_LESS_EQUAL,
                                      "LF@result", "int@2", "int@3") != 0 ||
            generator_emit_comparison(&generator, AST_OP_GREATER, "LF@result",
                                      "int@2", "int@3") != 0 ||
            generator_emit_comparison(&generator, AST_OP_GREATER_EQUAL,
                                      "LF@result", "int@2", "int@3") != 0) {
            generator_test_fail("generovani porovnavacich operatoru selhalo");
        }

        generator_test_expect_text(file, expected);

        generator_test_expect_failure(
            generator_emit_comparison(&generator, AST_OP_ADD, "LF@result",
                                      "int@2", "int@3"),
            "neplatny porovnavaci operator byl prijat");

        generator_test_expect_failure(
            generator_emit_comparison(&generator, AST_OP_EQUAL, "bad.name",
                                      "int@2", "int@3"),
            "neplatny cil porovnani byl prijat");

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }

        generator_destroy(&generator);
    }

    /* Ověří porovnávání celočíselných identifikátorů pomocí resolveru. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "LT LF@result LF@a_cmp int@10\n"
                                       "EQ LF@result LF@a_cmp LF@b_cmp\n"
                                       "NOT LF@result LF@result\n"
                                       "GT LF@result int@10 LF@b_cmp\n"
                                       "NOT LF@result LF@result\n";

        TestResolverContext context = {"cmp", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};

        AstNode a = {0};
        AstNode b = {0};
        AstNode ten = {0};
        AstNode less = {0};
        AstNode not_equal = {0};
        AstNode less_equal = {0};
        AstNode invalid = {0};

        FILE *file = tmpfile();
        Generator generator;

        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";

        b.kind = AST_IDENTIFIER;
        b.as.identifier = "b";

        ten.kind = AST_INT;
        ten.as.int_literal = 10;

        less.kind = AST_BINARY;
        less.as.binary.op = AST_OP_LESS;
        less.as.binary.left = &a;
        less.as.binary.right = &ten;

        not_equal.kind = AST_BINARY;
        not_equal.as.binary.op = AST_OP_NOT_EQUAL;
        not_equal.as.binary.left = &a;
        not_equal.as.binary.right = &b;

        less_equal.kind = AST_BINARY;
        less_equal.as.binary.op = AST_OP_LESS_EQUAL;
        less_equal.as.binary.left = &ten;
        less_equal.as.binary.right = &b;

        invalid = less;
        invalid.as.binary.op = AST_OP_ADD;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &less, "LF@result", &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &not_equal, "LF@result", &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &less_equal, "LF@result", &resolver) != 0) {
            generator_test_fail("generovani AST porovnani selhalo");
        }

        generator_test_expect_text(file, expected);

        generator_test_expect_failure(
            generator_emit_ast_comparison_with_resolver(&generator, &invalid,
                                                        "LF@result", &resolver),
            "neplatny AST porovnavaci operator byl prijat");

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }

        generator_destroy(&generator);
    }

    /* Ověří smíšená porovnání Int a Double s automatickým převodem. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "DEFVAR LF@%tmp0\n"
                                       "DEFVAR LF@%tmp1\n"
                                       "INT2FLOAT LF@%tmp0 LF@a_mixed\n"
                                       "LT LF@result LF@%tmp0 float@0x1.4p+1\n"
                                       "INT2FLOAT LF@%tmp1 int@3\n"
                                       "GT LF@result float@0x1.4p+1 LF@%tmp1\n";

        TestResolverContext context = {"mixed", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};
        AstNode a = {0};
        AstNode three = {0};
        AstNode decimal = {0};
        AstNode less = {0};
        AstNode greater = {0};
        FILE *file = tmpfile();
        Generator generator;

        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";

        three.kind = AST_INT;
        three.as.int_literal = 3;

        decimal.kind = AST_DOUBLE;
        decimal.as.double_literal = 2.5;

        less.kind = AST_BINARY;
        less.as.binary.op = AST_OP_LESS;
        less.as.binary.left = &a;
        less.as.binary.right = &decimal;

        greater.kind = AST_BINARY;
        greater.as.binary.op = AST_OP_GREATER;
        greater.as.binary.left = &decimal;
        greater.as.binary.right = &three;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_comparison_with_resolver(&generator, &less,
                                                           &resolver) != 0 ||
            generator_prepare_ast_comparison_with_resolver(&generator, &greater,
                                                           &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &less, "LF@result", &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &greater, "LF@result", &resolver) != 0) {
            generator_test_fail("generovani smisenych AST porovnani selhalo");
        }

        generator_test_expect_text(file, expected);

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }

        generator_destroy(&generator);
    }

    /* Ověří odmítnutí smíšeného porovnání bez přípravy. */
    {
        TestResolverContext context = {"mixed", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};
        AstNode integer = {0};
        AstNode decimal = {0};
        AstNode comparison = {0};
        FILE *file = tmpfile();
        Generator generator;

        integer.kind = AST_INT;
        integer.as.int_literal = 2;

        decimal.kind = AST_DOUBLE;
        decimal.as.double_literal = 2.5;

        comparison.kind = AST_BINARY;
        comparison.as.binary.op = AST_OP_LESS;
        comparison.as.binary.left = &integer;
        comparison.as.binary.right = &decimal;

        if (file == NULL || generator_init(&generator, file) != 0) {
            generator_test_fail("tmpfile nebo inicializace selhaly");
        }

        generator_test_expect_failure(
            generator_emit_ast_comparison_with_resolver(&generator, &comparison,
                                                        "LF@result", &resolver),
            "smisene porovnani bez pripravy bylo prijato");

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }

        generator_destroy(&generator);
    }

    /* Ověří porovnávání řetězcových identifikátorů. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "LT LF@result LF@a_str LF@b_str\n"
                                       "EQ LF@result LF@a_str LF@b_str\n"
                                       "NOT LF@result LF@result\n"
                                       "GT LF@result LF@a_str LF@b_str\n"
                                       "NOT LF@result LF@result\n";

        TestResolverContext context = {"str", TYPE_STRING, TYPE_STRING, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};

        AstNode a = {0};
        AstNode b = {0};
        AstNode less = {0};
        AstNode not_equal = {0};
        AstNode less_equal = {0};

        FILE *file = tmpfile();
        Generator generator;

        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";

        b.kind = AST_IDENTIFIER;
        b.as.identifier = "b";

        less.kind = AST_BINARY;
        less.as.binary.op = AST_OP_LESS;
        less.as.binary.left = &a;
        less.as.binary.right = &b;

        not_equal = less;
        not_equal.as.binary.op = AST_OP_NOT_EQUAL;

        less_equal = less;
        less_equal.as.binary.op = AST_OP_LESS_EQUAL;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &less, "LF@result", &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &not_equal, "LF@result", &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &less_equal, "LF@result", &resolver) != 0) {
            generator_test_fail("porovnavani String identifikatoru selhalo");
        }

        generator_test_expect_text(file, expected);

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }

        generator_destroy(&generator);
    }

    /* Ověří porovnávání řetězcových literálů a escapování znaků. */
    {
        static const char expected[] =
            ".IFJcode26\n"
            "CREATEFRAME\n"
            "PUSHFRAME\n"
            "DEFVAR LF@result\n"
            "LT LF@result string@abc string@xyz\n"
            "EQ LF@result LF@a_str string@A\\032B\\035\n"
            "EQ LF@result string@A\\092B LF@b_str\n"
            "NOT LF@result LF@result\n";

        TestResolverContext context = {"str", TYPE_STRING, TYPE_STRING, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};

        AstNode abc = {0};
        AstNode xyz = {0};
        AstNode special = {0};
        AstNode backslash = {0};
        AstNode a = {0};
        AstNode b = {0};
        AstNode less = {0};
        AstNode equal = {0};
        AstNode not_equal = {0};
        FILE *file = tmpfile();
        Generator generator;

        abc.kind = AST_STRING;
        abc.as.string_literal.data = "abc";
        abc.as.string_literal.length = 3;

        xyz.kind = AST_STRING;
        xyz.as.string_literal.data = "xyz";
        xyz.as.string_literal.length = 3;

        special.kind = AST_STRING;
        special.as.string_literal.data = "A B#";
        special.as.string_literal.length = 4;

        backslash.kind = AST_STRING;
        backslash.as.string_literal.data = "A\\B";
        backslash.as.string_literal.length = 3;

        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";

        b.kind = AST_IDENTIFIER;
        b.as.identifier = "b";

        less.kind = AST_BINARY;
        less.as.binary.op = AST_OP_LESS;
        less.as.binary.left = &abc;
        less.as.binary.right = &xyz;

        equal.kind = AST_BINARY;
        equal.as.binary.op = AST_OP_EQUAL;
        equal.as.binary.left = &a;
        equal.as.binary.right = &special;

        not_equal.kind = AST_BINARY;
        not_equal.as.binary.op = AST_OP_NOT_EQUAL;
        not_equal.as.binary.left = &backslash;
        not_equal.as.binary.right = &b;

        if (file == NULL || generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_comparison_with_resolver(&generator, &less,
                                                           &resolver) != 0 ||
            generator_prepare_ast_comparison_with_resolver(&generator, &equal,
                                                           &resolver) != 0 ||
            generator_prepare_ast_comparison_with_resolver(
                &generator, &not_equal, &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &less, "LF@result", &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &equal, "LF@result", &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &not_equal, "LF@result", &resolver) != 0) {
            generator_test_fail("porovnavani String literalu selhalo");
        }

        generator_test_expect_text(file, expected);

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }

        generator_destroy(&generator);
    }

    /* Ověří porovnání obsahující vnořený celočíselný výraz. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "DEFVAR LF@%tmp0\n"
                                       "ADD LF@%tmp0 LF@a_nested int@2\n"
                                       "LT LF@result LF@%tmp0 int@10\n";

        TestResolverContext context = {"nested", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};

        AstNode a = {0};
        AstNode two = {0};
        AstNode ten = {0};
        AstNode addition = {0};
        AstNode comparison = {0};

        FILE *file = tmpfile();
        Generator generator;

        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";

        two.kind = AST_INT;
        two.as.int_literal = 2;

        ten.kind = AST_INT;
        ten.as.int_literal = 10;

        addition.kind = AST_BINARY;
        addition.as.binary.op = AST_OP_ADD;
        addition.as.binary.left = &a;
        addition.as.binary.right = &two;

        comparison.kind = AST_BINARY;
        comparison.as.binary.op = AST_OP_LESS;
        comparison.as.binary.left = &addition;
        comparison.as.binary.right = &ten;

        if (file == NULL) {
            generator_test_fail("tmpfile selhal");
        }

        if (generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_comparison_with_resolver(
                &generator, &comparison, &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &comparison, "LF@result", &resolver) != 0) {
            generator_test_fail("vnorene numericke porovnani selhalo");
        }

        generator_test_expect_text(file, expected);

        generator_destroy(&generator);

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
    }

    /* Ověří vnořené smíšené porovnání s převodem Int na Double. */
    {
        static const char expected[] = ".IFJcode26\n"
                                       "CREATEFRAME\n"
                                       "PUSHFRAME\n"
                                       "DEFVAR LF@result\n"
                                       "DEFVAR LF@%tmp0\n"
                                       "DEFVAR LF@%tmp1\n"
                                       "ADD LF@%tmp0 LF@a_mixed_nested int@2\n"
                                       "INT2FLOAT LF@%tmp1 LF@%tmp0\n"
                                       "LT LF@result LF@%tmp1 float@0x1.5p+3\n";

        TestResolverContext context = {"mixed_nested", TYPE_INT, TYPE_INT, 0};
        GeneratorTypeResolver resolver = {resolve_test_identifier, &context};

        AstNode a = {0};
        AstNode two = {0};
        AstNode limit = {0};
        AstNode addition = {0};
        AstNode comparison = {0};

        FILE *file = tmpfile();
        Generator generator;

        a.kind = AST_IDENTIFIER;
        a.as.identifier = "a";

        two.kind = AST_INT;
        two.as.int_literal = 2;

        limit.kind = AST_DOUBLE;
        limit.as.double_literal = 10.5;

        addition.kind = AST_BINARY;
        addition.as.binary.op = AST_OP_ADD;
        addition.as.binary.left = &a;
        addition.as.binary.right = &two;

        comparison.kind = AST_BINARY;
        comparison.as.binary.op = AST_OP_LESS;
        comparison.as.binary.left = &addition;
        comparison.as.binary.right = &limit;

        if (file == NULL) {
            generator_test_fail("tmpfile selhal");
        }

        if (generator_init(&generator, file) != 0 ||
            generator_emit_header(&generator) != 0 ||
            generator_emit_createframe(&generator) != 0 ||
            generator_emit_pushframe(&generator) != 0 ||
            generator_emit_defvar(&generator, "LF", "result") != 0 ||
            generator_prepare_ast_comparison_with_resolver(
                &generator, &comparison, &resolver) != 0 ||
            generator_prepare_ast_comparison_with_resolver(
                &generator, &comparison, &resolver) != 0 ||
            generator_emit_ast_comparison_with_resolver(
                &generator, &comparison, "LF@result", &resolver) != 0) {
            generator_test_fail("vnorene smesene porovnani selhalo");
        }

        generator_test_expect_text(file, expected);

        generator_destroy(&generator);

        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
    }

    puts("test_generator_ast: OK");
    return 0;
}
