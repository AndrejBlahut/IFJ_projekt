/*
 * IFJ26 – abstraktný syntaktický strom
 * Autor: Andrej Blabút (xblahua00)
 */
#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "symtable.h"

typedef enum {
    AST_PROGRAM,
    AST_FUNCTION,
    AST_BLOCK,
    AST_CALL,
    AST_STRING,
    AST_INT,
    AST_DOUBLE,
    AST_UNIT,
    AST_IDENTIFIER,
    AST_UNARY,
    AST_BINARY,
    AST_VAR_DECL,
    AST_ASSIGNMENT,
    AST_IF,
    AST_WHILE,
    AST_RETURN
} AstKind;

typedef enum {
    AST_OP_UNSET,
    AST_OP_NEGATE,
    AST_OP_ADD,
    AST_OP_SUBTRACT,
    AST_OP_MULTIPLY,
    AST_OP_DIVIDE,
    AST_OP_EQUAL,
    AST_OP_NOT_EQUAL,
    AST_OP_LESS,
    AST_OP_LESS_EQUAL,
    AST_OP_GREATER,
    AST_OP_GREATER_EQUAL
} AstOperator;

typedef struct AstNode AstNode;

/*
 * Druh uzla určuje, ktorá položka as je platná.
 * Pozície sa číslujú od 1. Nula označuje neznámy údaj.
 * Uzol vlastní pripojených potomkov, dynamické polia a uložené texty.
 */
struct AstNode {
    AstKind kind;
    size_t line;
    size_t column;

    union {
        struct {
            AstNode **functions;
            size_t count;
        } program;

        struct {
            char *name;
            FunctionParam *params;
            size_t param_count;
            bool is_main;
            bool has_explicit_return_type;
            DataType return_type; /* TYPE_UNKNOWN pri neurčenom type. */
            AstNode *body;        /* Výraz, volanie alebo odsadený blok. */
        } function;

        struct {
            AstNode **statements;
            size_t count;
        } block;

        struct {
            char *name;
            AstNode **arguments;
            size_t count;
        } call;

        struct {
            char *data;
            size_t length; /* Počet bajtov bez ukončovacej nuly. */
        } string_literal;

        int64_t int_literal;
        double double_literal;
        char *identifier;

        struct {
            AstOperator op;
            AstNode *operand;
        } unary;

        struct {
            AstOperator op;
            AstNode *left;
            AstNode *right;
        } binary;

        struct {
            char *name;
            DataType declared_type; /* TYPE_UNKNOWN pri deklarácii bez typu. */
            bool is_mutable;
            AstNode *initializer;
        } var_decl;

        struct {
            char *name;
            AstNode *value;
        } assignment;

        struct {
            AstNode *condition;
            AstNode *then_block;
            AstNode *else_block;
        } if_stmt;

        struct {
            AstNode *condition;
            AstNode *body;
        } while_stmt;

        struct {
            AstNode *value; /* NULL pri return bez hodnoty. */
        } return_stmt;
    } as;
};

/* Vytvorí inicializovaný uzol daného druhu alebo vráti NULL. */
AstNode *ast_create(AstKind kind, size_t line, size_t column);

/*
 * Pridá nepripojeného potomka na koniec zoznamu programu, bloku alebo volania.
 * Pri úspechu ho vlastní rodič. Pri zlyhaní zostáva vlastníkom volajúci.
 */
bool ast_append(AstNode *parent, AstNode *child);

/* Nastaví kópiu mena. Pri zlyhaní ponechá pôvodné meno. */
bool ast_set_name(AstNode *node, const char *name);

/* Pridá parameter na koniec zoznamu a uloží vlastnú kópiu jeho mena. */
bool ast_add_parameter(AstNode *function, const char *name, DataType type);

/* Vytvorí reťazcový uzol s vlastnou kópiou textu alebo vráti NULL. */
AstNode *ast_create_string(const char *data, size_t length, size_t line,
                           size_t column);

/* Uvoľní celý podstrom, ktorý má koreň v node. Prijíma aj NULL. */
void ast_destroy(AstNode *node);

#endif
