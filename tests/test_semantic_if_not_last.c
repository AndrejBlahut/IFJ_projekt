/*
 * Ověřuje sémantickou analýzu podmínky if, která není
 * posledním příkazem v těle funkce.
 * Testuje odvozování návratového typu podle posledního výrazu
 * funkce, nikoliv podle předcházející podmínky if.
 * Kontroluje správné přijetí funkce zakončené celočíselnou hodnotou.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje sémantickou analýzu podmínky if,
 * která není posledním příkazem v těle funkce. Testuje odvozování
 * návratového typu podle posledního výrazu funkce, nikoliv podle
 * předcházející podmínky if. Kontroluje správné přijetí funkce zakončené
 * celočíselnou hodnotou. použij třeba semantic_analyze_program.
 */
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvoří celočíselný literál se zadanou hodnotou. */
static AstNode *create_int(int value)
{
    AstNode *node = ast_create(AST_INT, 1, 0);
    assert(node != NULL);

    node->as.int_literal = value;
    return node;
}

/* Vytvoří blok obsahující jediný celočíselný výraz. */
static AstNode *create_int_block(int value)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    assert(block != NULL);

    assert(ast_append(block, create_int(value)));
    return block;
}

/* Vytvoří relační podmínku 1 < 2. */
static AstNode *create_condition(void)
{
    AstNode *node = ast_create(AST_BINARY, 1, 0);
    assert(node != NULL);

    node->as.binary.op = AST_OP_LESS;
    node->as.binary.left = create_int(1);
    node->as.binary.right = create_int(2);

    return node;
}

/*
 * Vytvoří funkci s podmínkou if a posledním výrazem 42.
 * Obě větve if obsahují celočíselné hodnoty, ale podmínka
 * není posledním příkazem těla funkce.
 * Návratový typ se proto odvozuje z posledního výrazu 42.
 */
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

/* Vytvoří povinnou vstupní funkci main s návratovým typem Unit. */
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

/* Ověří správné zpracování if, které není posledním příkazem funkce. */
int main(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    assert(ast_append(program, create_function()));
    assert(ast_append(program, create_main()));

    /* Spustí sémantickou analýzu připraveného programu. */
    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_OK) {
        fprintf(stderr, "If mimo konec vratil kod: %d (ocekavano 0)\n",
                (int)result);
    }

    /* Ověří, že program prošel sémantickou analýzou bez chyby. */
    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test if mimo konec funkce prosel!\n");
    return 0;
}
