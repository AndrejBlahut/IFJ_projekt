/*
 * IFJ26 – tabulka symbolů implementovaná pomocí AVL stromu
 * Autor: Filip Jeřábek (xjerabf00)
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

/* Rozlišuje proměnné a funkce uložené v tabulce symbolů. */
typedef enum { SYMBOL_VARIABLE, SYMBOL_FUNCTION } SymbolKind;

/* Návratové hodnoty operací nad tabulkou symbolů. */
typedef enum { SYMTABLE_OK, SYMTABLE_DUPLICATE, SYMTABLE_ERROR } SymtableResult;

/* Datové typy používané při sémantické analýze. */
typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOLEAN,
    TYPE_UNKNOWN,
    TYPE_ANY
} DataType;

/* Uchovává název a datový typ parametru funkce. */
typedef struct {
    char *name;
    DataType type;
} FunctionParam;

/* Uchovává informace o proměnné nebo funkci. */
typedef struct {
    SymbolKind kind;

    /* Informace o proměnné. */
    DataType type;
    bool is_mutable;

    /* Informace o funkci. */
    FunctionParam *params;
    size_t param_count;
    DataType return_type;
    bool is_main;
    bool has_explicit_return_type;
} Symbol;

/* Uzel AVL stromu obsahující jeden symbol. */
typedef struct AVLNode {
    char *key;
    Symbol symbol;

    int height;

    struct AVLNode *left;
    struct AVLNode *right;
} AVLNode;

/* Lokální rozsah platnosti s odkazem na nadřazený rozsah platnosti. */
typedef struct Scope {
    AVLNode *symbols;
    struct Scope *parent;
} Scope;

/* Vloží symbol do AVL stromu a ověří duplicity. */
SymtableResult symtable_insert(AVLNode **root, const char *key,
                               const Symbol *symbol);

/* Vloží symbol do aktuálního rozsahu platnosti. */
SymtableResult scope_insert(Scope *scope, const char *key,
                            const Symbol *symbol);

/* Vytvoří nový uzel AVL stromu. */
AVLNode *avl_create_node(const char *key, const Symbol *symbol);

/* Uvolní AVL strom a paměť jeho uzlů. */
void avl_free(AVLNode *root);

/* Vyhledá symbol podle klíče v AVL stromu. */
AVLNode *avl_search(AVLNode *root, const char *key);

/* Vytvoří nový rozsah platnosti s odkazem na nadřazený rozsah platnosti. */
Scope *scope_create(Scope *parent);

/* Vyhledá symbol v aktuálním a nadřazených rozsazích platnosti. */
AVLNode *scope_search(Scope *scope, const char *key);

/* Uvolní rozsah platnosti a jeho tabulku symbolů. */
void scope_free(Scope *scope);

/* Vyhledá symbol pouze v aktuálním rozsahu platnosti. */
AVLNode *scope_search_local(Scope *scope, const char *key);

/* Spočítá funkce označené jako @main v daném rozsahu platnosti. */
size_t scope_count_main_functions(const Scope *scope);

#endif
