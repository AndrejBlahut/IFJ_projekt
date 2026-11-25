/*
 * IFJ26 – tabulka symbolů implementovaná pomocí AVL stromu
 * Autor: Filip Jeřábek (xjerabf00)
 */
#include "symtable.h"
#include <stdlib.h>
#include <string.h>

/* Vytvoří samostatnou kopii řetězce. */
static char *copy_string(const char *src)
{
    if (src == NULL) {
        return NULL;
    }

    size_t len = strlen(src);
    char *copy = malloc(len + 1);

    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, src, len + 1);
    return copy;
}

/* Uvolní celý AVL strom včetně uložených symbolů. */
void avl_free(AVLNode *root)
{
    if (root == NULL) {
        return;
    }

    avl_free(root->left);
    avl_free(root->right);

    for (size_t i = 0; i < root->symbol.param_count; i++) {
        free(root->symbol.params[i].name);
    }

    free(root->symbol.params);
    free(root->key);
    free(root);
}

/* Vytvoří nový uzel AVL stromu a zkopíruje jeho symbol. */
AVLNode *avl_create_node(const char *key, const Symbol *symbol)
{
    if (key == NULL || symbol == NULL) {
        return NULL;
    }

    if (symbol->kind != SYMBOL_VARIABLE && symbol->kind != SYMBOL_FUNCTION) {
        return NULL;
    }

    if (symbol->param_count > 0 && symbol->params == NULL) {
        return NULL;
    }

    AVLNode *node = calloc(1, sizeof(AVLNode));

    if (node == NULL) {
        return NULL;
    }

    node->key = copy_string(key);

    if (node->key == NULL) {
        avl_free(node);
        return NULL;
    }

    node->symbol.kind = symbol->kind;
    node->symbol.type = symbol->type;
    node->symbol.is_mutable = symbol->is_mutable;
    node->symbol.return_type = symbol->return_type;
    node->symbol.is_main = symbol->is_main;
    node->symbol.has_explicit_return_type = symbol->has_explicit_return_type;

    /* Parametry funkce se kopírují do vlastní paměti uzlu. */
    if (symbol->param_count > 0) {
        node->symbol.params =
            calloc(symbol->param_count, sizeof(FunctionParam));

        if (node->symbol.params == NULL) {
            avl_free(node);
            return NULL;
        }

        /* Počet se zvyšuje postupně kvůli bezpečnému uvolnění. */
        for (size_t i = 0; i < symbol->param_count; i++) {

            if (symbol->params[i].name == NULL) {
                avl_free(node);
                return NULL;
            }

            node->symbol.params[i].name = copy_string(symbol->params[i].name);

            if (node->symbol.params[i].name == NULL) {
                avl_free(node);
                return NULL;
            }

            node->symbol.params[i].type = symbol->params[i].type;

            node->symbol.param_count++;
        }
    }

    node->height = 1;
    return node;
}

/* Vyhledá symbol podle klíče v AVL stromu. */
AVLNode *avl_search(AVLNode *root, const char *key)
{
    if (key == NULL) {
        return NULL;
    }

    while (root != NULL) {
        int cmp = strcmp(key, root->key);

        if (cmp == 0) {
            return root;
        }

        if (cmp < 0) {
            root = root->left;
        } else {
            root = root->right;
        }
    }

    return NULL;
}

/* Vrátí výšku uzlu nebo nulu pro prázdný podstrom. */
static int avl_height(const AVLNode *node)
{
    return node == NULL ? 0 : node->height;
}

/* Vypočítá faktor vyvážení uzlu AVL stromu. */
static int avl_balance(const AVLNode *node)
{
    if (node == NULL) {
        return 0;
    }

    return avl_height(node->left) - avl_height(node->right);
}

/* Vrátí větší ze dvou celých čísel. */
static int max_int(int a, int b)
{
    return a > b ? a : b;
}

/* Aktualizuje výšku uzlu podle jeho potomků. */
static void avl_update_height(AVLNode *node)
{
    if (node == NULL) {
        return;
    }

    node->height = 1 + max_int(avl_height(node->left), avl_height(node->right));
}

/* Provede pravou rotaci AVL stromu. */
static AVLNode *avl_rotate_right(AVLNode *y)
{
    AVLNode *x = y->left;
    AVLNode *temp = x->right;

    x->right = y;
    y->left = temp;

    avl_update_height(y);
    avl_update_height(x);

    return x;
}

/* Provede levou rotaci AVL stromu. */
static AVLNode *avl_rotate_left(AVLNode *x)
{
    AVLNode *y = x->right;
    AVLNode *temp = y->left;

    y->left = x;
    x->right = temp;

    avl_update_height(x);
    avl_update_height(y);

    return y;
}

/* Vloží připravený uzel a podle potřeby vyváží AVL strom. */
static AVLNode *avl_insert_node(AVLNode *root, AVLNode *new_node)
{
    if (root == NULL) {
        return new_node;
    }

    int cmp = strcmp(new_node->key, root->key);

    if (cmp < 0) {
        root->left = avl_insert_node(root->left, new_node);
    } else if (cmp > 0) {
        root->right = avl_insert_node(root->right, new_node);
    } else {
        /* Duplicity se kontrolují před samotným vložením. */
        return root;
    }

    avl_update_height(root);

    int balance = avl_balance(root);

    /* Případy LL a LR. */
    if (balance > 1) {
        if (avl_balance(root->left) < 0) {
            root->left = avl_rotate_left(root->left);
        }

        return avl_rotate_right(root);
    }

    /* Případy RR a RL. */
    if (balance < -1) {
        if (avl_balance(root->right) > 0) {
            root->right = avl_rotate_right(root->right);
        }

        return avl_rotate_left(root);
    }

    return root;
}

/* Bezpečně vloží symbol do AVL stromu a ověří duplicity. */
SymtableResult symtable_insert(AVLNode **root, const char *key,
                               const Symbol *symbol)
{
    if (root == NULL || key == NULL || symbol == NULL) {
        return SYMTABLE_ERROR;
    }

    if (avl_search(*root, key) != NULL) {
        return SYMTABLE_DUPLICATE;
    }

    AVLNode *new_node = avl_create_node(key, symbol);

    if (new_node == NULL) {
        return SYMTABLE_ERROR;
    }

    *root = avl_insert_node(*root, new_node);

    return SYMTABLE_OK;
}

/* Vytvoří nový rozsah platnosti s odkazem na nadřazený rozsah platnosti. */
Scope *scope_create(Scope *parent)
{
    Scope *scope = malloc(sizeof(Scope));

    if (scope == NULL) {
        return NULL;
    }

    scope->symbols = NULL;
    scope->parent = parent;

    return scope;
}

/* Vyhledá symbol v aktuálním a nadřazených rozsazích platnosti. */
AVLNode *scope_search(Scope *scope, const char *key)
{
    if (key == NULL) {
        return NULL;
    }

    while (scope != NULL) {
        AVLNode *found = avl_search(scope->symbols, key);

        if (found != NULL) {
            return found;
        }

        scope = scope->parent;
    }

    return NULL;
}

/* Vloží symbol pouze do aktuálního rozsahu platnosti. */
SymtableResult scope_insert(Scope *scope, const char *key, const Symbol *symbol)
{
    if (scope == NULL) {
        return SYMTABLE_ERROR;
    }

    return symtable_insert(&scope->symbols, key, symbol);
}

/* Uvolní rozsah platnosti a všechny jeho lokální symboly. */
void scope_free(Scope *scope)
{
    if (scope == NULL) {
        return;
    }

    avl_free(scope->symbols);
    free(scope);
}

/* Vyhledá symbol pouze v aktuálním rozsahu platnosti. */
AVLNode *scope_search_local(Scope *scope, const char *key)
{
    if (scope == NULL || key == NULL) {
        return NULL;
    }

    return avl_search(scope->symbols, key);
}

/* Spočítá funkce označené jako @main. */
static size_t count_main_functions(const AVLNode *node)
{
    if (node == NULL) {
        return 0;
    }

    size_t count = 0;

    if (node->symbol.kind == SYMBOL_FUNCTION && node->symbol.is_main) {
        count = 1;
    }

    count += count_main_functions(node->left);
    count += count_main_functions(node->right);

    return count;
}

/* Vrátí počet vstupních funkcí v daném rozsahu platnosti. */
size_t scope_count_main_functions(const Scope *scope)
{
    if (scope == NULL) {
        return 0;
    }

    return count_main_functions(scope->symbols);
}
