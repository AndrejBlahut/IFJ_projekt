#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvori relacni podminku ze dvou cisel. */
static AstNode *create_condition(int left, int right)
{
    AstNode *condition = ast_create(AST_BINARY, 1, 0);
    assert(condition != NULL);

    condition->as.binary.op = AST_OP_LESS;

    AstNode *lhs = ast_create(AST_INT, 1, 0);
    AstNode *rhs = ast_create(AST_INT, 1, 0);

    assert(lhs != NULL);
    assert(rhs != NULL);

    lhs->as.int_literal = left;
    rhs->as.int_literal = right;

    condition->as.binary.left = lhs;
    condition->as.binary.right = rhs;

    return condition;
}

/* Vytvori blok s jedinou hodnotou. */
static AstNode *create_value_block(
    AstKind kind,
    int value)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    assert(block != NULL);

    AstNode *expression = ast_create(kind, 1, 0);
    assert(expression != NULL);

    if (kind == AST_INT) {
        expression->as.int_literal = value;
    }

    assert(ast_append(block, expression));

    return block;
}

/* Vytvori podminku if se zadanymi vetvemi. */
static AstNode *create_if(
    int left,
    int right,
    AstNode *then_block,
    AstNode *else_block)
{
    AstNode *node = ast_create(AST_IF, 1, 0);
    assert(node != NULL);

    node->as.if_stmt.condition =
        create_condition(left, right);

    node->as.if_stmt.then_block = then_block;
    node->as.if_stmt.else_block = else_block;

    return node;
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

    function->as.function.body =
        create_value_block(AST_UNIT, 0);

    return function;
}

/* Overi neplatny vnor eny if na konci funkce. */
static void test_nested_if(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "vyber"));

    function->as.function.has_explicit_return_type = false;
    function->as.function.return_type = TYPE_UNKNOWN;

    AstNode *inner_if = create_if(
        3,
        4,
        create_value_block(AST_INT, 10),
        create_value_block(AST_INT, 20)
    );

    AstNode *outer_then = ast_create(AST_BLOCK, 1, 0);
    assert(outer_then != NULL);
    assert(ast_append(outer_then, inner_if));

    AstNode *outer_if = create_if(
        1,
        2,
        outer_then,
        create_value_block(AST_UNIT, 0)
    );

    AstNode *body = ast_create(AST_BLOCK, 1, 0);
    assert(body != NULL);
    assert(ast_append(body, outer_if));

    function->as.function.body = body;

    assert(ast_append(program, function));
    assert(ast_append(program, create_main()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(
            stderr,
            "Vnor eny if vratil kod: %d (ocekavano 6)\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test vnoren eho if prosel!\n");
}

/* Spusti test vnorenych podminek. */
int main(void)
{
    test_nested_if();

    return 0;
}
