#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvori vstupni funkci @main s navratovym typem Unit. */
static AstNode *create_main_function(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "main"));

    function->as.function.is_main = true;
    function->as.function.return_type = TYPE_UNIT;
    function->as.function.has_explicit_return_type = true;

    function->as.function.body = ast_create(AST_UNIT, 1, 0);
    assert(function->as.function.body != NULL);

    return function;
}

/* Vytvori volani funkce bez argumentu. */
static AstNode *create_function_call(const char *name)
{
    AstNode *call = ast_create(AST_CALL, 1, 0);
    assert(call != NULL);
    assert(ast_set_name(call, name));

    return call;
}

/* Overi semantickou analyzu jednoducheho AST programu. */
static void test_basic_program(void)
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
}

/* Overi odvozeni navratoveho typu z jednoducheho vyrazu. */
static void test_inferred_return_type(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "cislo"));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    function->as.function.body = ast_create(AST_INT, 1, 0);
    assert(function->as.function.body != NULL);
    function->as.function.body->as.int_literal = 42;

    assert(ast_append(program, function));
    assert(ast_append(program, create_main_function()));

    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_OK);

    ast_destroy(program);
}

/* Overi odvozeni navratoveho typu z vice­radkoveho bloku. */
static void test_inferred_block_return_type(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "cislo"));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    AstNode *body = ast_create(AST_BLOCK, 2, 0);
    assert(body != NULL);

    AstNode *declaration = ast_create(AST_VAR_DECL, 3, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "x"));

    declaration->as.var_decl.declared_type = TYPE_UNKNOWN;
    declaration->as.var_decl.is_mutable = false;
    declaration->as.var_decl.initializer = ast_create(AST_INT, 3, 0);
    assert(declaration->as.var_decl.initializer != NULL);
    declaration->as.var_decl.initializer->as.int_literal = 42;

    assert(ast_append(body, declaration));

    AstNode *identifier = ast_create(AST_IDENTIFIER, 4, 0);
    assert(identifier != NULL);
    assert(ast_set_name(identifier, "x"));

    assert(ast_append(body, identifier));

    function->as.function.body = body;
    assert(ast_append(program, function));
    assert(ast_append(program, create_main_function()));

    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_OK);

    ast_destroy(program);
}

/* Overi, ze odvozeny typ lze pouzit pri dalsim volani funkce. */
static void test_inferred_type_in_call(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "cislo"));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    function->as.function.body = ast_create(AST_INT, 1, 0);
    assert(function->as.function.body != NULL);
    function->as.function.body->as.int_literal = 42;

    assert(ast_append(program, function));

    AstNode *main_function = ast_create(AST_FUNCTION, 2, 0);
    assert(main_function != NULL);
    assert(ast_set_name(main_function, "main"));

    main_function->as.function.is_main = true;
    main_function->as.function.return_type = TYPE_UNIT;
    main_function->as.function.has_explicit_return_type = true;

    AstNode *body = ast_create(AST_BLOCK, 3, 0);
    assert(body != NULL);

    AstNode *declaration = ast_create(AST_VAR_DECL, 4, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "vysledek"));

    declaration->as.var_decl.declared_type = TYPE_INT;
    declaration->as.var_decl.is_mutable = false;
    declaration->as.var_decl.initializer =
        create_function_call("cislo");

    assert(ast_append(body, declaration));

    main_function->as.function.body = body;
    assert(ast_append(program, main_function));

    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_OK);

    ast_destroy(program);
}

/* Overi chybu pri pouziti odvozeneho typu jako nekompatibilniho typu. */
static void test_inferred_type_mismatch(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "cislo"));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    function->as.function.body = ast_create(AST_INT, 1, 0);
    assert(function->as.function.body != NULL);
    function->as.function.body->as.int_literal = 42;

    assert(ast_append(program, function));

    AstNode *main_function = ast_create(AST_FUNCTION, 2, 0);
    assert(main_function != NULL);
    assert(ast_set_name(main_function, "main"));

    main_function->as.function.is_main = true;
    main_function->as.function.return_type = TYPE_UNIT;
    main_function->as.function.has_explicit_return_type = true;

    AstNode *body = ast_create(AST_BLOCK, 3, 0);
    assert(body != NULL);

    AstNode *declaration = ast_create(AST_VAR_DECL, 4, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "vysledek"));

    declaration->as.var_decl.declared_type = TYPE_STRING;
    declaration->as.var_decl.is_mutable = false;
    declaration->as.var_decl.initializer =
        create_function_call("cislo");

    assert(ast_append(body, declaration));

    main_function->as.function.body = body;
    assert(ast_append(program, main_function));

    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);
}

/* Spusti vsechny integracni testy semanticke analyzy AST. */
int main(void)
{
    test_basic_program();
    test_inferred_return_type();
    test_inferred_block_return_type();
    test_inferred_type_in_call();
    test_inferred_type_mismatch();

    printf("Vsechny integracni testy semanticke analyzy AST prosly!\n");

    return 0;
}
