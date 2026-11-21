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

/* Vytvori odkaz na promennou. */
static AstNode *make_identifier(const char *name)
{
    AstNode *node = ast_create(AST_IDENTIFIER, 1, 0);
    assert(node != NULL);
    assert(ast_set_name(node, name));

    return node;
}

/* Vytvori blok s hodnotou Unit. */
static AstNode *make_unit_block(void)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    AstNode *unit = ast_create(AST_UNIT, 1, 0);

    assert(block != NULL);
    assert(unit != NULL);
    assert(ast_append(block, unit));

    return block;
}

/* Vytvori deklaraci val cislo = 10. */
static AstNode *make_declaration(void)
{
    AstNode *node = ast_create(AST_VAR_DECL, 1, 0);
    assert(node != NULL);
    assert(ast_set_name(node, "cislo"));

    node->as.var_decl.declared_type = TYPE_UNKNOWN;
    node->as.var_decl.is_mutable = false;
    node->as.var_decl.initializer = make_int(10);

    return node;
}

/* Vytvori podminku cislo > 5. */
static AstNode *make_condition(void)
{
    AstNode *node = ast_create(AST_BINARY, 1, 0);
    assert(node != NULL);

    node->as.binary.op = AST_OP_GREATER;
    node->as.binary.left = make_identifier("cislo");
    node->as.binary.right = make_int(5);

    return node;
}

/* Vytvori funkci s lokalni promennou pred if. */
static AstNode *make_function(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "kontrola"));

    function->as.function.has_explicit_return_type = false;
    function->as.function.return_type = TYPE_UNKNOWN;

    AstNode *body = ast_create(AST_BLOCK, 1, 0);
    assert(body != NULL);

    assert(ast_append(body, make_declaration()));

    AstNode *if_node = ast_create(AST_IF, 1, 0);
    assert(if_node != NULL);

    if_node->as.if_stmt.condition = make_condition();
    if_node->as.if_stmt.then_block = make_unit_block();
    if_node->as.if_stmt.else_block = make_unit_block();

    assert(ast_append(body, if_node));

    function->as.function.body = body;
    return function;
}

/* Vytvori vstupni funkci main. */
static AstNode *make_main(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "main"));

    function->as.function.is_main = true;
    function->as.function.has_explicit_return_type = true;
    function->as.function.return_type = TYPE_UNIT;
    function->as.function.body = make_unit_block();

    return function;
}

/* Overi dostupnost promenne v podmince if. */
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
            "If scope vratil %d, ocekavano 0\n",
            (int)result
        );
    }

    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test rozsahu platnosti v if prosel!\n");
    return 0;
}
