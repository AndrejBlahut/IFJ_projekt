/*
 * Ověřuje sémantickou kontrolu deklarací proměnných.
 * Testuje správnou deklaraci, duplicitní názvy a odvozování
 * datových typů z inicializačních výrazů.
 * Kontroluje povolený implicitní převod Int na Double
 * a odmítnutí nekompatibilních datových typů.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * deklarací proměnných. Testuje správnou deklaraci, duplicitní názvy a
 * odvozování datových typů z inicializačních výrazů. Kontroluje povolený
 * implicitní převod Int na Double a odmítnutí nekompatibilních datových
 * typů. použij třeba scope_create, semantic_declare_variable, scope_search.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    /* Ověří správnou deklaraci proměnné typu Int. */
    assert(semantic_declare_variable(scope, "pocet", TYPE_INT, TYPE_INT,
                                     true) == SEMANTIC_OK);

    /* Ověří odmítnutí duplicitní deklarace stejné proměnné. */
    assert(semantic_declare_variable(scope, "pocet", TYPE_INT, TYPE_INT,
                                     false) == SEMANTIC_REDEFINITION);

    /* Ověří odvození datového typu String z inicializačního výrazu. */
    assert(semantic_declare_variable(scope, "jmeno", TYPE_UNKNOWN, TYPE_STRING,
                                     false) == SEMANTIC_OK);

    /* Ověří povolený implicitní převod Int na Double. */
    assert(semantic_declare_variable(scope, "cislo", TYPE_DOUBLE, TYPE_INT,
                                     true) == SEMANTIC_OK);

    /* Ověří odmítnutí nekompatibilních typů Int a String. */
    assert(semantic_declare_variable(scope, "chyba", TYPE_INT, TYPE_STRING,
                                     true) == SEMANTIC_TYPE_ERROR);

    /* Ověří správné uložení odvozeného typu proměnné jmeno. */
    AVLNode *found = scope_search(scope, "jmeno");

    assert(found != NULL);
    assert(found->symbol.type == TYPE_STRING);

    scope_free(scope);

    printf("Vsechny testy deklaraci prosly!\n");
    return 0;
}
