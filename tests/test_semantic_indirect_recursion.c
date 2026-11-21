#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvori funkci volajici jinou funkci. */
static AstNode *create_function(
    const char *name,
    const char *called_name,
    bool explicit_type)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, name));

    function->as.function.has_explicit_return_type =
        explicit_type;

    function->as.function.return_type =
        explicit_type ? TYPE_INT : TYPE_UNKNOWN;

    AstNode *call = ast_create(AST_CALL, 1, 0);
    assert(call != NULL);
    assert(ast_set_name(call, called_name));

    function->as.function.body = call;

    return function;
}

/* Vytvori vstupni funkci main. */
static AstNode *create_main(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "main"));

    function->as.function.is_main = true;
    function->as.function.has_explicit_return_type = true;
    function->as.function.return_type = TYPE_UNIT;

    AstNode *body = ast_create(AST_BLOCK, 1, 0);
    assert(body != NULL);

    AstNode *unit = ast_create(AST_UNIT, 1, 0);
    assert(unit != NULL);
    assert(ast_append(body, unit));

    function->as.function.body = body;

    return function;
}

/* Overi nepr imou rekurzi bez explicitniho typu. */
int main(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *first = create_function(
        "prvni",
        "druha",
        false
    );

    AstNode *second = create_function(
        "druha",
        "prvni",
        true
    );

    assert(ast_append(program, first));
    assert(ast_append(program, second));
    assert(ast_append(program, create_main()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(
            stderr,
            "Neprima rekurze vratila kod: %d (ocekavano 6)\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test neprime rekurze prosel!\n");

    return 0;
}
