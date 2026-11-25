/*
 * Ověřuje integraci sémantické analýzy s abstraktním syntaktickým stromem.
 * Testuje zpracování jednoduchého programu a odvozování návratových typů
 * funkcí z výrazů i víceřádkových bloků.
 * Kontroluje použití odvozeného typu při volání funkce
 * a správné odmítnutí nekompatibilního datového typu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje integraci sémantické analýzy s
 * abstraktním syntaktickým stromem. Testuje zpracování jednoduchého programu
 * a odvozování návratových typů funkcí z výrazů i víceřádkových bloků.
 * Kontroluje použití odvozeného typu při volání funkce a správné odmítnutí
 * nekompatibilního datového typu. použij třeba semantic_analyze_program.
 */
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvoří vstupní funkci main s explicitním návratovým typem Unit. */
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

/* Vytvoří uzel AST představující volání funkce bez argumentů. */
static AstNode *create_function_call(const char *name)
{
    AstNode *call = ast_create(AST_CALL, 1, 0);
    assert(call != NULL);
    assert(ast_set_name(call, name));

    return call;
}

/*
 * Ověří sémantickou analýzu jednoduchého programu.
 * Program obsahuje pouze vstupní funkci main s blokem
 * zakončeným hodnotou Unit.
 */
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

    /* Ověří úspěšnou analýzu základního AST programu. */
    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_OK);

    ast_destroy(program);
}

/*
 * Ověří odvození návratového typu funkce z jednoduchého výrazu.
 * Funkce cislo nemá explicitní návratový typ a její tělo
 * obsahuje celočíselný literál 42.
 */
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

    /* Ověří, že se návratový typ Int správně odvodí. */
    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_OK);

    ast_destroy(program);
}

/*
 * Ověří odvození návratového typu z víceřádkového bloku.
 * Funkce nejprve deklaruje proměnnou x s hodnotou 42
 * a následně ji použije jako poslední výraz bloku.
 */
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

    /* Deklaruje neměnnou proměnnou x s odvozovaným typem Int. */
    AstNode *declaration = ast_create(AST_VAR_DECL, 3, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "x"));

    declaration->as.var_decl.declared_type = TYPE_UNKNOWN;
    declaration->as.var_decl.is_mutable = false;
    declaration->as.var_decl.initializer = ast_create(AST_INT, 3, 0);
    assert(declaration->as.var_decl.initializer != NULL);
    declaration->as.var_decl.initializer->as.int_literal = 42;

    assert(ast_append(body, declaration));

    /* Použije proměnnou x jako poslední výraz těla funkce. */
    AstNode *identifier = ast_create(AST_IDENTIFIER, 4, 0);
    assert(identifier != NULL);
    assert(ast_set_name(identifier, "x"));

    assert(ast_append(body, identifier));

    function->as.function.body = body;
    assert(ast_append(program, function));
    assert(ast_append(program, create_main_function()));

    /* Ověří správné odvození návratového typu z posledního výrazu. */
    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_OK);

    ast_destroy(program);
}

/*
 * Ověří použití odvozeného návratového typu při volání funkce.
 * Funkce cislo vrací Int a její výsledek se ukládá
 * do proměnné vysledek se stejným deklarovaným typem.
 */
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

    /* Připraví funkci main, která použije výsledek funkce cislo. */
    AstNode *main_function = ast_create(AST_FUNCTION, 2, 0);
    assert(main_function != NULL);
    assert(ast_set_name(main_function, "main"));

    main_function->as.function.is_main = true;
    main_function->as.function.return_type = TYPE_UNIT;
    main_function->as.function.has_explicit_return_type = true;

    AstNode *body = ast_create(AST_BLOCK, 3, 0);
    assert(body != NULL);

    /* Deklaruje proměnnou typu Int inicializovanou voláním funkce. */
    AstNode *declaration = ast_create(AST_VAR_DECL, 4, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "vysledek"));

    declaration->as.var_decl.declared_type = TYPE_INT;
    declaration->as.var_decl.is_mutable = false;
    declaration->as.var_decl.initializer = create_function_call("cislo");

    assert(ast_append(body, declaration));

    main_function->as.function.body = body;
    assert(ast_append(program, main_function));

    /* Ověří kompatibilitu odvozeného návratového typu s proměnnou Int. */
    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_OK);

    ast_destroy(program);
}

/*
 * Ověří odmítnutí nekompatibilního použití odvozeného typu.
 * Funkce cislo vrací Int, ale její výsledek se pokouší
 * uložit do proměnné typu String.
 */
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

    /* Připraví funkci main s nekompatibilní deklarací proměnné. */
    AstNode *main_function = ast_create(AST_FUNCTION, 2, 0);
    assert(main_function != NULL);
    assert(ast_set_name(main_function, "main"));

    main_function->as.function.is_main = true;
    main_function->as.function.return_type = TYPE_UNIT;
    main_function->as.function.has_explicit_return_type = true;

    AstNode *body = ast_create(AST_BLOCK, 3, 0);
    assert(body != NULL);

    /* Inicializuje proměnnou String návratovou hodnotou typu Int. */
    AstNode *declaration = ast_create(AST_VAR_DECL, 4, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "vysledek"));

    declaration->as.var_decl.declared_type = TYPE_STRING;
    declaration->as.var_decl.is_mutable = false;
    declaration->as.var_decl.initializer = create_function_call("cislo");

    assert(ast_append(body, declaration));

    main_function->as.function.body = body;
    assert(ast_append(program, main_function));

    /* Ověří, že nekompatibilní typy způsobí sémantickou chybu. */
    SemanticResult result = semantic_analyze_program(program);
    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);
}

/* Postupně spustí všechny integrační testy sémantické analýzy AST. */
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
