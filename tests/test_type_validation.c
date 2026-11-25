/*
 * Ověřuje sémantickou kontrolu datových typů při deklaracích.
 * Testuje povolené a zakázané typy proměnných a parametrů funkcí.
 * Kontroluje odmítnutí typu Any a nepovoleného typu Boolean
 * a správné přijetí platných deklarací proměnných a funkcí.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * datových typů při deklaracích. Testuje povolené a zakázané typy proměnných
 * a parametrů funkcí. Kontroluje odmítnutí typu Any a nepovoleného typu
 * Boolean a správné přijetí platných deklarací proměnných a funkcí. Použij
 * např. scope_create, semantic_declare_variable, semantic_declare_function.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Vytvoří rozsah platnosti pro testované deklarace. */
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    /* Ověří odmítnutí zakázaného typu Any u proměnné. */
    assert(semantic_declare_variable(scope, "x", TYPE_ANY, TYPE_INT, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí typu Boolean bez rozšíření BOOLTHEN. */
    assert(semantic_declare_variable(scope, "flag", TYPE_BOOLEAN, TYPE_BOOLEAN,
                                     false) == SEMANTIC_TYPE_ERROR);

    /* Ověří úspěšnou deklaraci proměnné typu Int. */
    assert(semantic_declare_variable(scope, "pocet", TYPE_INT, TYPE_INT,
                                     true) == SEMANTIC_OK);

    /* Připraví parametr s nepovoleným typem Any. */
    FunctionParam params[] = {{.name = "a", .type = TYPE_ANY}};

    /* Ověří odmítnutí funkce s neplatným typem parametru. */
    assert(semantic_declare_function(scope, "test", params, 1, TYPE_INT,
                                     false) == SEMANTIC_TYPE_ERROR);

    /* Připraví platný parametr funkce typu Double. */
    FunctionParam valid_params[] = {{.name = "a", .type = TYPE_DOUBLE}};

    /* Ověří úspěšnou deklaraci funkce s platným parametrem a návratovým typem. */
    assert(semantic_declare_function(scope, "foo", valid_params, 1, TYPE_DOUBLE,
                                     false) == SEMANTIC_OK);

    /* Uvolní vytvořený rozsah platnosti a jeho symboly. */
    scope_free(scope);

    printf("Vsechny testy validace typu prosly!\n");
    return 0;
}
