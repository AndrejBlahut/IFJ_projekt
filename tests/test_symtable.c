/*
 * Ověřuje základní práci s tabulkou symbolů implementovanou pomocí AVL stromu.
 * Testuje vložení symbolu funkce se dvěma celočíselnými parametry.
 * Kontroluje vyhledání funkce, přístup k jejím parametrům
 * a správné uchování návratového datového typu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje základní práci s tabulkou
 * symbolů implementovanou pomocí AVL stromu. Testuje vložení symbolu funkce
 * se dvěma celočíselnými parametry. Kontroluje vyhledání funkce, přístup k
 * jejím parametrům a správné uchování návratového datového typu. Použij
 * např. symtable_insert, avl_search, avl_free.
 */
#include "symtable.h"
#include <stdio.h>

int main(void)
{
    /* Inicializuje prázdný AVL strom pro tabulku symbolů. */
    AVLNode *root = NULL;

    /* Připraví dva celočíselné parametry testované funkce. */
    FunctionParam params[] = {{.name = "a", .type = TYPE_INT},
                              {.name = "b", .type = TYPE_INT}};

    /* Vytvoří symbol funkce s návratovým typem Int. */
    Symbol function = {.kind = SYMBOL_FUNCTION,
                       .params = params,
                       .param_count = 2,
                       .return_type = TYPE_INT,
                       .is_main = false};

    /* Vloží funkci soucet do tabulky symbolů. */
    SymtableResult result = symtable_insert(&root, "soucet", &function);

    /* Ověří, že vložení funkce proběhlo úspěšně. */
    if (result != SYMTABLE_OK) {
        printf("CHYBA: Vlozeni funkce\n");
        return 1;
    }

    /* Vyhledá vloženou funkci podle jejího názvu. */
    AVLNode *found = avl_search(root, "soucet");

    /* Vypíše údaje o nalezené funkci a jejích parametrech. */
    if (found != NULL) {
        printf("Funkce: %s\n", found->key);
        printf("Pocet parametru: %zu\n", found->symbol.param_count);

        /* Postupně vypíše názvy všech parametrů funkce. */
        for (size_t i = 0; i < found->symbol.param_count; i++) {
            printf("Parametr: %s\n", found->symbol.params[i].name);
        }

        /* Ověří a vypíše, zda má funkce návratový typ Int. */
        printf("Navratovy typ Int: %s\n",
               found->symbol.return_type == TYPE_INT ? "Ano" : "Ne");
    }

    /* Uvolní AVL strom a všechny jeho uzly. */
    avl_free(root);
    return 0;
}
