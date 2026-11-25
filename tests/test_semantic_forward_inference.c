/*
 * Ověřuje odvozování návratových typů funkcí při sémantické analýze.
 * Testuje dopředná volání funkcí a postupné určení návratového typu.
 * Kontroluje také odmítnutí přímé a vzájemné rekurze bez explicitního
 * návratového typu a rozpoznání neplatných typových operací.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje odvozování návratových typů
 * funkcí při sémantické analýze. Testuje dopředná volání funkcí a postupné
 * určení návratového typu. Kontroluje také odmítnutí přímé a vzájemné
 * rekurze bez explicitního návratového typu a rozpoznání neplatných typových
 * operací. použij třeba semantic_analyze_program.
 */
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/*
 * Vytvoří funkci bez explicitního návratového typu.
 * Její tělo tvoří volání jiné funkce, ze které se má
 * návratový typ následně odvodit.
 */
static AstNode *create_inferred_function(const char *name,
                                         const char *called_function)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, name));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    AstNode *call = ast_create(AST_CALL, 1, 0);
    assert(call != NULL);
    assert(ast_set_name(call, called_function));

    function->as.function.body = call;

    return function;
}

/* Vytvoří povinnou vstupní funkci main s návratovým typem Unit. */
static AstNode *create_main_function(void)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "main"));

    function->as.function.is_main = true;
    function->as.function.return_type = TYPE_UNIT;
    function->as.function.has_explicit_return_type = true;

    function->as.function.body = ast_create(AST_BLOCK, 1, 0);
    assert(function->as.function.body != NULL);

    return function;
}

/*
 * Ověří odvozování návratového typu přes několik dopředných volání.
 * Funkce prvni volá druha, která volá treti.
 * Poslední funkce vrací hodnotu Int, proto musí být stejný
 * návratový typ správně odvozen i u předchozích funkcí.
 */
static void test_forward_inference(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    /* Připraví řetězec tří navzájem navazujících funkcí. */
    AstNode *first = create_inferred_function("prvni", "druha");

    AstNode *second = create_inferred_function("druha", "treti");

    AstNode *third = ast_create(AST_FUNCTION, 3, 0);
    assert(third != NULL);
    assert(ast_set_name(third, "treti"));

    third->as.function.return_type = TYPE_UNKNOWN;
    third->as.function.has_explicit_return_type = false;

    third->as.function.body = ast_create(AST_INT, 3, 0);
    assert(third->as.function.body != NULL);
    third->as.function.body->as.int_literal = 42;

    assert(ast_append(program, first));
    assert(ast_append(program, second));
    assert(ast_append(program, third));

    /* Vytvoří main, která ukládá výsledek volání prvni do proměnné Int. */
    AstNode *main_function = create_main_function();

    AstNode *declaration = ast_create(AST_VAR_DECL, 6, 0);
    assert(declaration != NULL);
    assert(ast_set_name(declaration, "vysledek"));

    declaration->as.var_decl.declared_type = TYPE_INT;
    declaration->as.var_decl.is_mutable = false;

    AstNode *call = ast_create(AST_CALL, 6, 0);
    assert(call != NULL);
    assert(ast_set_name(call, "prvni"));

    declaration->as.var_decl.initializer = call;

    assert(ast_append(main_function->as.function.body, declaration));
    assert(ast_append(program, main_function));

    /* Ověří, že dopředná volání umožní správné odvození typu Int. */
    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_OK) {
        fprintf(stderr, "Dopredne odvozovani vratilo kod: %d (ocekavano 0)\n",
                (int)result);
    }

    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test dopredneho odvozovani prosel!\n");
}

/*
 * Ověří odmítnutí vzájemné rekurze bez explicitních návratových typů.
 * Funkce prvni a druha se navzájem volají, takže jejich
 * návratové typy nelze jednoznačně odvodit.
 */
static void test_recursive_inference(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *first = create_inferred_function("prvni", "druha");

    AstNode *second = create_inferred_function("druha", "prvni");

    assert(ast_append(program, first));
    assert(ast_append(program, second));
    assert(ast_append(program, create_main_function()));

    /* Očekává typovou chybu způsobenou cyklickým odvozováním. */
    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(stderr, "Vzajemna rekurze vratila kod: %d (ocekavano 6)\n",
                (int)result);
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test vzajemne rekurze prosel!\n");
}

/*
 * Ověří odmítnutí přímé rekurze bez explicitního návratového typu.
 * Funkce cislo volá sama sebe, a proto nelze její typ odvodit.
 */
static void test_direct_recursion(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *recursive = create_inferred_function("cislo", "cislo");

    assert(ast_append(program, recursive));
    assert(ast_append(program, create_main_function()));

    /* Očekává typovou chybu při přímém rekurzivním volání. */
    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(stderr, "Prima rekurze vratila kod: %d (ocekavano 6)\n",
                (int)result);
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test prime rekurze prosel!\n");
}

/*
 * Ověří rozpoznání typové chyby při odvozování návratového typu.
 * Funkce vypocet obsahuje součet hodnot Int a String,
 * který není platnou aritmetickou operací.
 */
static void test_invalid_inference(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, "vypocet"));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    /* Připraví neplatný binární výraz Int + String. */
    AstNode *binary = ast_create(AST_BINARY, 1, 0);
    assert(binary != NULL);
    binary->as.binary.op = AST_OP_ADD;

    AstNode *left = ast_create(AST_INT, 1, 0);
    AstNode *right = ast_create(AST_STRING, 1, 0);
    assert(left != NULL);
    assert(right != NULL);

    left->as.int_literal = 10;

    binary->as.binary.left = left;
    binary->as.binary.right = right;

    function->as.function.body = binary;

    assert(ast_append(program, function));
    assert(ast_append(program, create_main_function()));

    /* Ověří, že nekompatibilní operandy způsobí typovou chybu. */
    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(stderr, "Chybne odvozovani vratilo kod: %d (ocekavano 6)\n",
                (int)result);
    }

    assert(result == SEMANTIC_TYPE_ERROR);

    ast_destroy(program);

    printf("Test chybneho odvozovani prosel!\n");
}

/* Postupně spustí všechny testy odvozování návratových typů. */
int main(void)
{
    test_forward_inference();
    test_recursive_inference();
    test_direct_recursion();
    test_invalid_inference();

    printf("Vsechny testy dopredneho odvozovani prosly!\n");

    return 0;
}
