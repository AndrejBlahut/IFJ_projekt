/*
 * Ověřuje práci s vnořenými rozsahy platnosti proměnných.
 * Testuje zastínění globální proměnné ve vnitřním rozsahu
 * a správné vyhledávání symbolů v hierarchii rozsahů.
 * Kontroluje také přiřazování do měnných a neměnných proměnných,
 * odmítnutí duplicitních deklarací a uvolnění vytvořených rozsahů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje práci s vnořenými rozsahy
 * platnosti proměnných. Testuje zastínění globální proměnné ve vnitřním
 * rozsahu a správné vyhledávání symbolů v hierarchii rozsahů. Kontroluje
 * také přiřazování do měnných a neměnných proměnných, odmítnutí duplicitních
 * deklarací a uvolnění vytvořených rozsahů. použij třeba scope_create,
 * scope_insert, scope_search.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Vytvoří tři navazující rozsahy platnosti. */
    Scope *global = scope_create(NULL);
    assert(global != NULL);

    Scope *inner = scope_create(global);
    assert(inner != NULL);

    Scope *deep = scope_create(inner);
    assert(deep != NULL);

    /* Připraví měnnou globální proměnnou x typu Int. */
    Symbol global_var = {
        .kind = SYMBOL_VARIABLE, .type = TYPE_INT, .is_mutable = true};

    /* Připraví neměnnou vnitřní proměnnou x typu String. */
    Symbol inner_var = {
        .kind = SYMBOL_VARIABLE, .type = TYPE_STRING, .is_mutable = false};

    /* Vloží proměnnou x do globálního rozsahu platnosti. */
    assert(scope_insert(global, "x", &global_var) == SYMTABLE_OK);

    /* Ověří možnost zastínění proměnné x ve vnitřním rozsahu. */
    assert(scope_insert(inner, "x", &inner_var) == SYMTABLE_OK);

    /*
     * Ověří správné vyhledávání proměnné x.
     * Globální rozsah obsahuje typ Int, zatímco vnitřní
     * a nejhlubší rozsah používají zastíněnou proměnnou typu String.
     */
    assert(scope_search(global, "x")->symbol.type == TYPE_INT);

    assert(scope_search(inner, "x")->symbol.type == TYPE_STRING);

    assert(scope_search(deep, "x")->symbol.type == TYPE_STRING);

    /* Ověří odmítnutí přiřazení do neměnné proměnné x. */
    assert(semantic_check_assignment(deep, "x", TYPE_STRING) ==
           SEMANTIC_IMMUTABLE);

    /* Ověří povolené přiřazení do měnné globální proměnné x. */
    assert(semantic_check_assignment(global, "x", TYPE_INT) == SEMANTIC_OK);

    /* Ověří odmítnutí duplicitní deklarace ve stejném rozsahu. */
    assert(scope_insert(inner, "x", &inner_var) == SYMTABLE_DUPLICATE);

    /* Uvolní rozsahy platnosti postupně od nejhlubšího. */
    scope_free(deep);
    scope_free(inner);
    scope_free(global);

    printf("Vsechny testy scope prosly!\n");
    return 0;
}
