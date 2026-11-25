/*
 * Ověřuje správné zastínění proměnných při sémantické analýze AST.
 * Testuje lokální deklaraci proměnné se stejným názvem uvnitř větve if.
 * Kontroluje, že lokální proměnná může mít jiný datový typ
 * a že po opuštění bloku zůstane původní proměnná nezměněná.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje správné zastínění proměnných při
 * sémantické analýze AST. Testuje lokální deklaraci proměnné se stejným
 * názvem uvnitř větve if. Kontroluje, že lokální proměnná může mít jiný
 * datový typ a že po opuštění bloku zůstane původní proměnná nezměněná.
 * použij třeba semantic_analyze_program.
 */
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvoří celočíselný literál s požadovanou hodnotou. */
static AstNode *make_int(int value)
{
    AstNode *node = ast_create(AST_INT, 1, 0);
    assert(node != NULL);

    node->as.int_literal = value;
    return node;
}

/* Vytvoří uzel AST představující odkaz na proměnnou. */
static AstNode *make_identifier(const char *name)
{
    AstNode *node = ast_create(AST_IDENTIFIER, 1, 0);
    assert(node != NULL);
    assert(ast_set_name(node, name));

    return node;
}

/* Vytvoří deklaraci neměnné proměnné s odvozeným datovým typem. */
static AstNode *make_declaration(const char *name, AstNode *initializer)
{
    AstNode *node = ast_create(AST_VAR_DECL, 1, 0);
    assert(node != NULL);
    assert(ast_set_name(node, name));

    node->as.var_decl.declared_type = TYPE_UNKNOWN;
    node->as.var_decl.is_mutable = false;
    node->as.var_decl.initializer = initializer;

    return node;
}

/* Vytvoří blok obsahující hodnotu Unit. */
static AstNode *make_unit_block(void)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    AstNode *unit = ast_create(AST_UNIT, 1, 0);

    assert(block != NULL);
    assert(unit != NULL);
    assert(ast_append(block, unit));

    return block;
}

/* Vytvoří podmínku x > 5 pro testované větvení if. */
static AstNode *make_condition(void)
{
    AstNode *node = ast_create(AST_BINARY, 1, 0);
    assert(node != NULL);

    node->as.binary.op = AST_OP_GREATER;
    node->as.binary.left = make_identifier("x");
    node->as.binary.right = make_int(5);

    return node;
}

/*
 * Vytvoří větev if s lokální proměnnou x typu String.
 * Tato proměnná zastíní vnější proměnnou x typu Int.
 * Volání print ověřuje použití lokální proměnné uvnitř bloku.
 */
static AstNode *make_then_block(void)
{
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    assert(block != NULL);

    /* Připraví prázdný řetězcový literál pro lokální proměnnou. */
    AstNode *text = ast_create(AST_STRING, 1, 0);
    assert(text != NULL);

    text->as.string_literal.data = NULL;
    text->as.string_literal.length = 0;

    /* Deklaruje lokální proměnnou x se zastíněním vnější deklarace. */
    assert(ast_append(block, make_declaration("x", text)));

    /* Připraví volání vestavěné funkce print. */
    AstNode *call = ast_create(AST_CALL, 1, 0);
    assert(call != NULL);
    assert(ast_set_name(call, "print"));

    /* Předá funkci print lokální proměnnou x. */
    assert(ast_append(call, make_identifier("x")));

    assert(ast_append(block, call));

    return block;
}

/*
 * Vytvoří funkci kontrola s vnější proměnnou x typu Int.
 * Uvnitř větve if deklaruje nové x typu String.
 * Po skončení podmínky znovu použije původní x typu Int.
 */
static AstNode *make_function(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "kontrola"));

    function->as.function.has_explicit_return_type = true;
    function->as.function.return_type = TYPE_INT;

    AstNode *body = ast_create(AST_BLOCK, 1, 0);
    assert(body != NULL);

    /* Deklaruje vnější proměnnou x s hodnotou 10. */
    assert(ast_append(body, make_declaration("x", make_int(10))));

    /* Sestaví podmínku if s lokálním zastíněním proměnné x. */
    AstNode *if_node = ast_create(AST_IF, 1, 0);
    assert(if_node != NULL);

    if_node->as.if_stmt.condition = make_condition();
    if_node->as.if_stmt.then_block = make_then_block();
    if_node->as.if_stmt.else_block = make_unit_block();

    assert(ast_append(body, if_node));

    /*
     * Po skončení větve if musí být opět dostupné původní x.
     * Jeho datový typ musí zůstat Int.
     */
    assert(ast_append(body, make_identifier("x")));

    function->as.function.body = body;
    return function;
}

/* Vytvoří povinnou vstupní funkci main s návratovým typem Unit. */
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

/* Ověří správné zastínění proměnné při sémantické analýze programu. */
int main(void)
{
    /* Vytvoří program obsahující funkce kontrola a main. */
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    assert(ast_append(program, make_function()));
    assert(ast_append(program, make_main()));

    /* Spustí sémantickou analýzu připraveného AST. */
    SemanticResult result = semantic_analyze_program(program);

    /* Při neúspěchu vypíše skutečný návratový kód analýzy. */
    if (result != SEMANTIC_OK) {
        fprintf(stderr, "Shadowing vratil %d, ocekavano 0\n", (int)result);
    }

    /* Ověří, že zastínění proměnné nevyvolalo sémantickou chybu. */
    assert(result == SEMANTIC_OK);

    /* Uvolní paměť použitou pro celý abstraktní syntaktický strom. */
    ast_destroy(program);

    printf("Test stineni promenne prosel!\n");
    return 0;
}
