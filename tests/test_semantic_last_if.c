/*
 * Ověřuje sémantickou analýzu podmínky if na konci funkce.
 * Testuje odvozování návratového typu podle výsledků obou větví.
 * Kontroluje chování funkce s explicitním i odvozovaným
 * návratovým typem a správné rozpoznání typových chyb.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje sémantickou analýzu podmínky if
 * na konci funkce. Testuje odvozování návratového typu podle výsledků obou
 * větví. Kontroluje chování funkce s explicitním i odvozovaným návratovým
 * typem a správné rozpoznání typových chyb. použij třeba
 * semantic_analyze_program.
 */
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvoří relační podmínku 1 < 2. */
static AstNode *create_condition(void)
{
    AstNode *condition = ast_create(AST_BINARY, 1, 0);
    assert(condition != NULL);

    condition->as.binary.op = AST_OP_LESS;

    AstNode *left = ast_create(AST_INT, 1, 0);
    AstNode *right = ast_create(AST_INT, 1, 0);

    assert(left != NULL);
    assert(right != NULL);

    left->as.int_literal = 1;
    right->as.int_literal = 2;

    condition->as.binary.left = left;
    condition->as.binary.right = right;

    return condition;
}

/* Vytvoří blok obsahující jedinou hodnotu typu Int nebo Unit. */
static AstNode *create_value_block(DataType type)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    assert(block != NULL);

    AstNode *value = ast_create(type == TYPE_INT ? AST_INT : AST_UNIT, 1, 0);

    assert(value != NULL);

    if (type == TYPE_INT) {
        value->as.int_literal = 10;
    }

    assert(ast_append(block, value));

    return block;
}

/*
 * Vytvoří funkci zakončenou podmínkou if.
 * Umožňuje nastavit explicitní návratový typ
 * a výsledný datový typ obou větví podmínky.
 */
static AstNode *create_if_function(bool explicit_type, DataType branch_type)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "vyber"));

    function->as.function.has_explicit_return_type = explicit_type;

    function->as.function.return_type =
        explicit_type ? TYPE_UNIT : TYPE_UNKNOWN;

    AstNode *body = ast_create(AST_BLOCK, 1, 0);
    AstNode *if_node = ast_create(AST_IF, 1, 0);

    assert(body != NULL);
    assert(if_node != NULL);

    if_node->as.if_stmt.condition = create_condition();
    if_node->as.if_stmt.then_block = create_value_block(branch_type);
    if_node->as.if_stmt.else_block = create_value_block(branch_type);

    assert(ast_append(body, if_node));

    function->as.function.body = body;

    return function;
}

/* Vytvoří povinnou vstupní funkci main s návratovým typem Unit. */
static AstNode *create_main(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "main"));

    function->as.function.is_main = true;
    function->as.function.has_explicit_return_type = true;
    function->as.function.return_type = TYPE_UNIT;

    function->as.function.body = create_value_block(TYPE_UNIT);

    return function;
}

/* Ověří očekávaný výsledek sémantické analýzy posledního if. */
static void test_last_if(bool explicit_type, DataType branch_type,
                         SemanticResult expected)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    assert(ast_append(program, create_if_function(explicit_type, branch_type)));

    assert(ast_append(program, create_main()));

    SemanticResult result = semantic_analyze_program(program);

    if (result != expected) {
        fprintf(stderr, "Posledni if: vysledek %d, ocekavano %d\n", (int)result,
                (int)expected);
    }

    assert(result == expected);

    ast_destroy(program);
}

/* Spustí testy posledního if s různými návratovými typy. */
int main(void)
{
    /* Ověří odmítnutí odvozovaného návratového typu Int. */
    test_last_if(false, TYPE_INT, SEMANTIC_TYPE_ERROR);

    /* Ověří přijetí odvozovaného návratového typu Unit. */
    test_last_if(false, TYPE_UNIT, SEMANTIC_OK);

    /* Ověří přijetí funkce s explicitním návratovým typem Unit. */
    test_last_if(true, TYPE_INT, SEMANTIC_OK);

    printf("Vsechny testy posledniho if prosly!\n");

    return 0;
}
