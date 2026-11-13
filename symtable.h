#ifndef SYMTABLE_H
#define SYMTABLE_H
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    SYMBOL_VARIABLE,
    SYMBOL_FUNCTION
} SymbolKind;

typedef enum {
    SYMTABLE_OK,
    SYMTABLE_DUPLICATE,
    SYMTABLE_ERROR
} SymtableResult;

typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT,
    TYPE_BOOLEAN,
    TYPE_UNKNOWN,
    TYPE_ANY
} DataType;

typedef struct {
    char *name;
    DataType type;
} FunctionParam;

typedef struct {
    SymbolKind kind;

    // Informace o promenne
    DataType type;
    bool is_mutable;

    // Informace o funkci
    FunctionParam *params;
    size_t param_count;
    DataType return_type;
    bool is_main;

    // Byl navratovy typ uveden v hlavicce funkce?
    bool has_explicit_return_type;
} Symbol;

typedef struct AVLNode {
    char *key;
    Symbol symbol;

    int height;

    struct AVLNode *left;
    struct AVLNode *right;
} AVLNode;

typedef struct Scope {
    AVLNode *symbols;
    struct Scope *parent;
} Scope;

SymtableResult symtable_insert(
    AVLNode **root,
    const char *key,
    const Symbol *symbol
);

SymtableResult scope_insert(
    Scope *scope,
    const char *key,
    const Symbol *symbol
);

AVLNode *avl_create_node(const char *key,
                         const Symbol *symbol);

void avl_free(AVLNode *root);

AVLNode *avl_search(AVLNode *root, const char *key);

Scope *scope_create(Scope *parent);

AVLNode *scope_search(Scope *scope, const char *key);

void scope_free(Scope *scope);

#endif