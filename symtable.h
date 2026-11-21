#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

/* Rozlisuje promenne a funkce ulozene v tabulce symbolu. */
typedef enum {
    SYMBOL_VARIABLE,
    SYMBOL_FUNCTION
} SymbolKind;

/* Navratove hodnoty operaci nad tabulkou symbolu. */
typedef enum {
    SYMTABLE_OK,
    SYMTABLE_DUPLICATE,
    SYMTABLE_ERROR
} SymtableResult;

/* Datove typy pouzivane pri semanticke analyze. */
typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOLEAN,
    TYPE_UNKNOWN,
    TYPE_ANY
} DataType;

/* Uchovava nazev a datovy typ parametru funkce. */
typedef struct {
    char *name;
    DataType type;
} FunctionParam;

/* Uchovava informace o promenne nebo funkci. */
typedef struct {
    SymbolKind kind;

    /* Informace o promenne. */
    DataType type;
    bool is_mutable;

    /* Informace o funkci. */
    FunctionParam *params;
    size_t param_count;
    DataType return_type;
    bool is_main;
    bool has_explicit_return_type;
} Symbol;

/* Uzel AVL stromu obsahujici jeden symbol. */
typedef struct AVLNode {
    char *key;
    Symbol symbol;

    int height;

    struct AVLNode *left;
    struct AVLNode *right;
} AVLNode;

/* Lokalni scope s odkazem na nadrazeny scope. */
typedef struct Scope {
    AVLNode *symbols;
    struct Scope *parent;
} Scope;

/* Vlozi symbol do AVL stromu a overi duplicity. */
SymtableResult symtable_insert(
    AVLNode **root,
    const char *key,
    const Symbol *symbol
);

/* Vlozi symbol do aktualniho scope. */
SymtableResult scope_insert(
    Scope *scope,
    const char *key,
    const Symbol *symbol
);

/* Vytvori novy uzel AVL stromu. */
AVLNode *avl_create_node(
    const char *key,
    const Symbol *symbol
);

/* Uvolni AVL strom a pamet jeho uzlu. */
void avl_free(AVLNode *root);

/* Vyhleda symbol podle klice v AVL stromu. */
AVLNode *avl_search(
    AVLNode *root,
    const char *key
);

/* Vytvori novy scope s odkazem na nadrazeny scope. */
Scope *scope_create(Scope *parent);

/* Vyhleda symbol v aktualnim a nadrazenych scope. */
AVLNode *scope_search(
    Scope *scope,
    const char *key
);

/* Uvolni scope a jeho tabulku symbolu. */
void scope_free(Scope *scope);

#endif
