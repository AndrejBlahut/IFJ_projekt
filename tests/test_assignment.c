/*
 * Ověřuje sémantickou kontrolu přiřazování hodnot do proměnných.
 * Testuje správné přiřazení do měnné proměnné typu Int.
 * Kontroluje odmítnutí nekompatibilních datových typů,
 * přiřazování do neměnných proměnných a použití
 * nedefinované proměnné.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * přiřazování hodnot do proměnných. Testuje správné přiřazení do měnné
 * proměnné typu Int. Kontroluje odmítnutí nekompatibilních datových typů,
 * přiřazování do neměnných proměnných a použití nedefinované proměnné.
 * použij třeba scope_create, scope_insert, semantic_check_assignment.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    /* Připraví měnnou proměnnou typu Int. */
    Symbol variable = {
        .kind = SYMBOL_VARIABLE, .type = TYPE_INT, .is_mutable = true};

    /* Připraví neměnnou proměnnou typu String. */
    Symbol constant = {
        .kind = SYMBOL_VARIABLE, .type = TYPE_STRING, .is_mutable = false};

    /* Vloží obě proměnné do tabulky symbolů. */
    assert(scope_insert(scope, "pocet", &variable) == SYMTABLE_OK);

    assert(scope_insert(scope, "jmeno", &constant) == SYMTABLE_OK);

    /* Ověří správné přiřazení hodnoty Int do měnné proměnné. */
    assert(semantic_check_assignment(scope, "pocet", TYPE_INT) == SEMANTIC_OK);

    /* Ověří odmítnutí přiřazení nekompatibilního typu String. */
    assert(semantic_check_assignment(scope, "pocet", TYPE_STRING) ==
           SEMANTIC_TYPE_ERROR);

    /* Ověří odmítnutí přiřazení do neměnné proměnné. */
    assert(semantic_check_assignment(scope, "jmeno", TYPE_STRING) ==
           SEMANTIC_IMMUTABLE);

    /* Ověří očekávaný chybový kód při přiřazení do nedefinované proměnné. */
    assert(semantic_check_assignment(scope, "neexistuje", TYPE_INT) ==
           SEMANTIC_IMMUTABLE);

    scope_free(scope);

    printf("Vsechny testy prirazeni prosly!\n");
    return 0;
}
