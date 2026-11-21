#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvori funkci bez explicitniho navratoveho typu. */
static AstNode *create_inferred_function(
    const char *name,
    const char *called_function)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, name));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    AstNode *call = ast_create(AST_CALL, 1, 0);
    assert(call != NULL);
    assert(ast_set_name(call, called_function));

    function->as.function.body = call;

    return function;
}

/* Vytvori jednoduchou vstupni funkci main. */
static AstNode *create_main_function(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "main"));

    function->as.function.is_main = true;
    function->as.function.return_type = TYPE_UNIT;
    function->as.function.has_explicit_return_type = true;

    function->as.function.body = ast_create(AST_BLOCK, 1, 0);
    assert(function->as.function.body != NULL);

    return function;
}

/* Overi odvozeni typu pres nekolik doprednych volani. */
static void test_forward_inference(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *first =
        create_inferred_function("prvni", "druha");

    AstNode *second =
        create_inferred_function("druha", "treti");

    AstNode *third = ast_create(AST_FUNCTION, 3, 0);
    assert(third != NULL);
    assert(ast_set_name(third, "treti"));

    third->as.function.return_type = TYPE_UNKNOWN;
    third->as.function.has_explicit_return_type = false;

    third->as.function.body = ast_create(AST_INT, 3, 0);
    assert(third->as.function.body != NULL);
    third->as.function.body->as.int_literal = 42;

    assert(ast_append(program, first));
    assert(ast_append(program, second));
    assert(ast_append(program, third));

    AstNode *main_function = create_main_function();

    AstNode *declaration = ast_create(AST_VAR_DECL, 6, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "vysledek"));

    declaration->as.var_decl.declared_type = TYPE_INT;
    declaration->as.var_decl.is_mutable = false;

    AstNode *call = ast_create(AST_CALL, 6, 0);
    assert(call != NULL);
    assert(ast_set_name(call, "prvni"));

    declaration->as.var_decl.initializer = call;

    assert(ast_append(main_function->as.function.body, declaration));
    assert(ast_append(program, main_function));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_OK) {
        fprintf(
            stderr,
            "Dopredne odvozovani vratilo kod: %d (ocekavano 0)\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test dopredneho odvozovani prosel!\n");
}

/* Overi vzajemnou rekurzi bez explicitnich navratovych typu. */
static void test_recursive_inference(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *first =
        create_inferred_function("prvni", "druha");

    AstNode *second =
        create_inferred_function("druha", "prvni");

    assert(ast_append(program, first));
    assert(ast_append(program, second));
    assert(ast_append(program, create_main_function()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(
            stderr,
            "Vzajemna rekurze vratila kod: %d (ocekavano 6)\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test vzajemne rekurze prosel!\n");
}

/* Overi primou rekurzi bez explicitniho navratoveho typu. */
static void test_direct_recursion(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *recursive =
        create_inferred_function("cislo", "cislo");

    assert(ast_append(program, recursive));
    assert(ast_append(program, create_main_function()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(
            stderr,
            "Prima rekurze vratila kod: %d (ocekavano 6)\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test prime rekurze prosel!\n");
}

/* Overi skutecnou typovou chybu pri odvozovani. */
static void test_invalid_inference(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "vypocet"));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    AstNode *binary = ast_create(AST_BINARY, 1, 0);
    assert(binary != NULL);
    binary->as.binary.op = AST_OP_ADD;

    AstNode *left = ast_create(AST_INT, 1, 0);
    AstNode *right = ast_create(AST_STRING, 1, 0);
    assert(left != NULL);
    assert(right != NULL);

    left->as.int_literal = 10;

    binary->as.binary.left = left;
    binary->as.binary.right = right;

    function->as.function.body = binary;

    assert(ast_append(program, function));
    assert(ast_append(program, create_main_function()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(
            stderr,
            "Chybne odvozovani vratilo kod: %d (ocekavano 6)\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test chybneho odvozovani prosel!\n");
}

/* Spusti vsechny testy odvozovani navratovych typu. */
int main(void)
{
    test_forward_inference();
    test_recursive_inference();
    test_direct_recursion();
    test_invalid_inference();

    printf("Vsechny testy dopredneho odvozovani prosly!\n");

    return 0;
}
