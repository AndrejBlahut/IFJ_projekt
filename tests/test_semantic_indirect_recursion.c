/*
 * Ověřuje sémantickou kontrolu nepřímé rekurze mezi funkcemi.
 * Testuje vzájemné volání dvou funkcí, z nichž jedna nemá
 * explicitně uvedený návratový typ.
 * Kontroluje správné rozpoznání typové chyby při odvozování
 * návratového typu v rekurzivním volání.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Otestuj sémantickou analýzu v C: Ověřuje sémantickou kontrolu nepřímé
 * rekurze mezi funkcemi. Testuje vzájemné volání dvou funkcí, z nichž jedna
 * nemá explicitně uvedený návratový typ. Kontroluje správné rozpoznání
 * typové chyby při odvozování návratového typu v rekurzivním volání. Použij
 * např. semantic_analyze_program.
 */
#include "semantic.h"
#include "ast.h"

#include <assert.h>
#include <stdio.h>

/*
 * Vytvoří funkci volající jinou funkci.
 * Umožňuje nastavit explicitní nebo odvozovaný návratový typ.
 */
static AstNode *create_function(const char *name, const char *called_name,
                                bool explicit_type)
{
    AstNode *function = ast_create(AST_FUNCTION, 1, 0);
    assert(function != NULL);
    assert(ast_set_name(function, name));

    function->as.function.has_explicit_return_type = explicit_type;

    function->as.function.return_type = explicit_type ? TYPE_INT : TYPE_UNKNOWN;

    AstNode *call = ast_create(AST_CALL, 1, 0);
    assert(call != NULL);
    assert(ast_set_name(call, called_name));

    function->as.function.body = call;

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

    AstNode *unit = ast_create(AST_UNIT, 1, 0);
    assert(unit != NULL);
    assert(ast_append(body, unit));

    function->as.function.body = body;

    return function;
}

/*
 * Ověří odmítnutí nepřímé rekurze bez explicitního návratového typu.
 * Funkce prvni volá funkci druha a funkce druha zpětně volá prvni.
 * Návratový typ funkce prvni nelze bezpečně odvodit.
 */
int main(void)
{
    /* Vytvoří prázdný AST program pro testované funkce. */
    AstNode *program = ast_create(AST_PROGRAM, 1, 0);
    assert(program != NULL);

    /* Připraví první funkci bez explicitního návratového typu. */
    AstNode *first = create_function("prvni", "druha", false);

    /* Připraví druhou funkci s návratovým typem Int. */
    AstNode *second = create_function("druha", "prvni", true);

    /* Přidá obě rekurzivní funkce a povinnou funkci main. */
    assert(ast_append(program, first));
    assert(ast_append(program, second));
    assert(ast_append(program, create_main()));

    /* Spustí sémantickou analýzu vzájemně rekurzivních funkcí. */
    SemanticResult result = semantic_analyze_program(program);

    /* Při neočekávaném výsledku vypíše skutečný chybový kód. */
    if (result != SEMANTIC_TYPE_ERROR) {
        fprintf(stderr, "Neprima rekurze vratila kod: %d (ocekavano 6)\n",
                (int)result);
    }

    /* Ověří, že nepřímá rekurze vyvolala očekávanou typovou chybu. */
    assert(result == SEMANTIC_TYPE_ERROR);

    /* Uvolní paměť použitou pro abstraktní syntaktický strom. */
    ast_destroy(program);

    printf("Test neprime rekurze prosel!\n");

    return 0;
}
