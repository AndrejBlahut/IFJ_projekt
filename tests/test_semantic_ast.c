
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Overi semantickou analyzu jednoducheho AST programu. */
int main(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);

    assert(ast_set_name(function, "main"));

    function->as.function.is_main = true;
    function->as.function.return_type = TYPE_UNIT;
    function->as.function.has_explicit_return_type = true;

    AstNode *body = ast_create(AST_BLOCK, 2, 0);
    assert(body != NULL);

    AstNode *expression = ast_create(AST_UNIT, 3, 0);
    assert(expression != NULL);

    assert(ast_append(body, expression));

    function->as.function.body = body;

    assert(ast_append(program, function));

    SemanticResult result = semantic_analyze_program(program);

    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test semanticke analyzy AST prosel!\n");

    return 0;
}
