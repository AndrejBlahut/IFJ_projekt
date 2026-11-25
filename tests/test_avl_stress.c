/*
 * Ověřuje správnou funkčnost a vyvážení AVL stromu při větším zatížení.
 * Testuje vložení 1000 symbolů do tabulky symbolů a jejich následné vyhledání.
 * Kontroluje správné výšky uzlů, dodržení AVL vyvažovacích podmínek
 * a vyhledávání neexistujícího symbolu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje správnou funkčnost a
 * vyvážení AVL stromu při větším zatížení. Testuje vložení 1000 symbolů do
 * tabulky symbolů a jejich následné vyhledání. Kontroluje správné výšky
 * uzlů, dodržení AVL vyvažovacích podmínek a vyhledávání neexistujícího
 * symbolu. použij třeba symtable_insert, avl_search, avl_free.
 */
#include "symtable.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Rekurzivně ověří výšku a vyvážení všech uzlů AVL stromu.
 * Kontroluje, že rozdíl výšek podstromů nepřesahuje hodnotu 1
 * a uložená výška každého uzlu odpovídá skutečné výšce.
 */
static int check_avl(const AVLNode *node)
{
    if (node == NULL) {
        return 0;
    }

    int left = check_avl(node->left);
    int right = check_avl(node->right);

    int diff = left - right;

    assert(diff >= -1 && diff <= 1);

    int actual_height = 1 + (left > right ? left : right);

    assert(node->height == actual_height);

    return actual_height;
}

/* Spustí zátěžový test vkládání a vyhledávání symbolů v AVL stromu. */
int main(void)
{
    AVLNode *root = NULL;

    /* Připraví symbol měnné proměnné typu Int. */
    Symbol symbol = {
        .kind = SYMBOL_VARIABLE, .type = TYPE_INT, .is_mutable = true};

    /* Vloží 1000 symbolů s jedinečnými názvy do AVL stromu. */
    for (int i = 0; i < 1000; i++) {
        char key[32];
        snprintf(key, sizeof(key), "var_%04d", i);

        assert(symtable_insert(&root, key, &symbol) == SYMTABLE_OK);
    }

    /* Ověří správné vyvážení stromu a uložené výšky všech uzlů. */
    check_avl(root);

    /* Ověří, že všech 1000 vložených symbolů lze správně vyhledat. */
    for (int i = 0; i < 1000; i++) {
        char key[32];
        snprintf(key, sizeof(key), "var_%04d", i);

        AVLNode *found = avl_search(root, key);

        assert(found != NULL);
        assert(strcmp(found->key, key) == 0);
    }

    /* Ověří, že vyhledání neexistujícího symbolu vrátí NULL. */
    assert(avl_search(root, "neexistuje") == NULL);

    /* Uvolní paměť celého AVL stromu. */
    avl_free(root);

    printf("AVL stress test uspesne prosel!\n");
    return 0;
}
