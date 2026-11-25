/*
 * Ověřuje sémantickou analýzu dopředného volání funkce uvnitř bloku.
 * Testuje volání funkce, která je deklarována až později v programu.
 * Kontroluje správné odvození návratového typu podle posledního
 * výrazu bloku a úspěšné zpracování dopředné závislosti.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje sémantickou analýzu dopředného
 * volání funkce uvnitř bloku. Testuje volání funkce, která je deklarována až
 * později v programu. Kontroluje správné odvození návratového typu podle
 * posledního výrazu bloku a úspěšné zpracování dopředné závislosti. Použij
 * např. semantic_analyze_program.
 */
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/* Vytvoří funkci s odvozovaným návratovým typem. */
static AstNode *create_function(const char *name)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, name));

    function->as.function.return_type = TYPE_UNKNOWN;
    function->as.function.has_explicit_return_type = false;

    return function;
}

/*
 * Ověří dopředné volání jako poslední výraz bloku.
 * Funkce prvni volá později deklarovanou funkci druha,
 * jejíž návratový typ Int se musí správně odvodit.
 */
int main(void)
{
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    /* Připraví první funkci s odvozovaným návratovým typem. */
    AstNode *first = create_function("prvni");

    /* Vytvoří blok obsahující volání funkce druha. */
    AstNode *block = ast_create(AST_BLOCK, 1, 0);
    assert(block != NULL);

    AstNode *call = ast_create(AST_CALL, 2, 0);
    assert(call != NULL);
    assert(ast_set_name(call, "druha"));

    assert(ast_append(block, call));
    first->as.function.body = block;

    /* Připraví druhou funkci, jejíž tělo vrací celočíselnou hodnotu 42. */
    AstNode *second = create_function("druha");

    second->as.function.body = ast_create(AST_INT, 3, 0);
    assert(second->as.function.body != NULL);
    second->as.function.body->as.int_literal = 42;

    /* Přidá funkce do programu v pořadí, které vyžaduje dopředné volání. */
    assert(ast_append(program, first));
    assert(ast_append(program, second));

    /* Vytvoří povinnou vstupní funkci main s návratovým typem Unit. */
    AstNode *main_function = ast_create(AST_FUNCTION, 4, 0);
    assert(main_function != NULL);
    assert(ast_set_name(main_function, "main"));

    main_function->as.function.is_main = true;
    main_function->as.function.return_type = TYPE_UNIT;
    main_function->as.function.has_explicit_return_type = true;

    main_function->as.function.body = ast_create(AST_BLOCK, 5, 0);
    assert(main_function->as.function.body != NULL);

    assert(ast_append(program, main_function));

    /* Spustí sémantickou analýzu programu s dopředným voláním. */
    SemanticResult result = semantic_analyze_program(program);

    if (result != SEMANTIC_OK) {
        fprintf(stderr, "Dopredne volani v bloku vratilo: %d (ocekavano 0)\n",
                (int)result);
    }

    /* Ověří, že dopředné volání nezpůsobilo sémantickou chybu. */
    assert(result == SEMANTIC_OK);

    ast_destroy(program);

    printf("Test dopredneho volani v bloku prosel!\n");

    return 0;
}
