#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvori ciselny literal. */
static AstNode *make_int(int value)
{
    AstNode *node = ast_create(AST_INT, 1, 0);
    assert(node != NULL);

    node->as.int_literal = value;
    return node;
}

/* Vytvori blok zakoncen y prikazem return. */
static AstNode *make_return_block(int value)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    AstNode *ret = ast_create(AST_RETURN, 1, 0);

    assert(block != NULL);
    assert(ret != NULL);

    ret->as.return_stmt.value = make_int(value);
    assert(ast_append(block, ret));

    return block;
}

/* Vytvori podminku 1 < 2. */
static AstNode *make_condition(void)
{
    AstNode *node = ast_create(AST_BINARY, 1, 0);
    assert(node != NULL);

    node->as.binary.op = AST_OP_LESS;
    node->as.binary.left = make_int(1);
    node->as.binary.right = make_int(2);

    return node;
}

/* Vytvori funkci s navratem z obou vetvi if. */
static AstNode *make_function(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "rozhodni"));

    function->as.function.has_explicit_return_type = true;
    function->as.function.return_type = TYPE_INT;

    AstNode *body = ast_create(AST_BLOCK, 1, 0);
    AstNode *if_node = ast_create(AST_IF, 1, 0);

    assert(body != NULL);
    assert(if_node != NULL);

    if_node->as.if_stmt.condition = make_condition();
    if_node->as.if_stmt.then_block = make_return_block(1);
    if_node->as.if_stmt.else_block = make_return_block(2);

    assert(ast_append(body, if_node));
    function->as.function.body = body;

    return function;
}

/* Vytvori povinnou vstupni funkci. */
static AstNode *make_main(void)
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

/* Overi navratove hodnoty obou vetvi if. */
int main(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    assert(ast_append(program, make_function()));
    assert(ast_append(program, make_main()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_OK) {
        fprintf(
            stderr,
            "If s return vratil %d, ocekavano 0\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test if s return prosel!\n");
    return 0;
}
