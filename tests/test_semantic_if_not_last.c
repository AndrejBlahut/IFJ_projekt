#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvori celo ciselny literal. */
static AstNode *create_int(int value)
{
    AstNode *node = ast_create(AST_INT, 1, 0);
    assert(node != NULL);

    node->as.int_literal = value;
    return node;
}

/* Vytvori blok s jednim celym cislem. */
static AstNode *create_int_block(int value)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    assert(block != NULL);

    assert(ast_append(block, create_int(value)));
    return block;
}

/* Vytvori podminku 1 < 2. */
static AstNode *create_condition(void)
{
    AstNode *node = ast_create(AST_BINARY, 1, 0);
    assert(node != NULL);

    node->as.binary.op = AST_OP_LESS;
    node->as.binary.left = create_int(1);
    node->as.binary.right = create_int(2);

    return node;
}

/* Vytvori funkci s if a poslednim vyrazem 42. */
static AstNode *create_function(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "vypocet"));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    AstNode *body = ast_create(AST_BLOCK, 1, 0);
    assert(body != NULL);

    AstNode *if_node = ast_create(AST_IF, 1, 0);
    assert(if_node != NULL);

    if_node->as.if_stmt.condition = create_condition();
    if_node->as.if_stmt.then_block = create_int_block(10);
    if_node->as.if_stmt.else_block = create_int_block(20);

    assert(ast_append(body, if_node));
    assert(ast_append(body, create_int(42)));

    function->as.function.body = body;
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

    AstNode *value = ast_create(AST_UNIT, 1, 0);
    assert(value != NULL);
    assert(ast_append(body, value));

    function->as.function.body = body;
    return function;
}

/* Overi if, ktery neni poslednim prikazem funkce. */
int main(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    assert(ast_append(program, create_function()));
    assert(ast_append(program, create_main()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_OK) {
        fprintf(
            stderr,
            "If mimo konec vratil kod: %d (ocekavano 0)\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test if mimo konec funkce prosel!\n");
    return 0;
}
