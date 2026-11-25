/*
 * IFJ26 – sémantická analýza
 * Autor: Filip Jeřábek (xjerabf00)
 */
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdbool.h>
#include <stddef.h>

#include "symtable.h"
#include "ast.h"

/* Návratové kódy sémantické analýzy. */
typedef enum {
    SEMANTIC_OK = 0,
    SEMANTIC_UNDEFINED = 3,
    SEMANTIC_REDEFINITION = 4,
    SEMANTIC_ARGUMENT_ERROR = 5,
    SEMANTIC_TYPE_ERROR = 6,
    SEMANTIC_IMMUTABLE = 7,
    SEMANTIC_OTHER_ERROR = 10,
    SEMANTIC_INTERNAL_ERROR = 99,

    /* Interní stav pro dosud neodvozený návratový typ. */
    SEMANTIC_PENDING_TYPE = 100
} SemanticResult;

/* Aritmetické operátory. */
typedef enum { OP_ADD, OP_SUB, OP_MUL, OP_DIV } ArithmeticOp;

/* Unární operátory. */
typedef enum { OP_UNARY_MINUS } UnaryOp;

/* Relační operátory. */
typedef enum { OP_LT, OP_LE, OP_GT, OP_GE, OP_EQ, OP_NE } RelationalOp;

/* Druhy posledního příkazu bloku. */
typedef enum {
    BLOCK_LAST_EXPRESSION,
    BLOCK_LAST_FUNCTION_CALL,
    BLOCK_LAST_DECLARATION,
    BLOCK_LAST_ASSIGNMENT,
    BLOCK_LAST_WHILE
} BlockLastStatement;

/* Ověří kompatibilitu dvou datových typů. */
bool semantic_types_compatible(DataType expected, DataType actual);

/* Zkontroluje aritmetickou operaci a určí typ výsledku. */
SemanticResult semantic_check_arithmetic(ArithmeticOp op, DataType left,
                                         DataType right, DataType *result_type);

/* Zkontroluje relační operaci a určí typ výsledku. */
SemanticResult semantic_check_relational(RelationalOp op, DataType left,
                                         DataType right, DataType *result_type);

/* Zkontroluje unární minus a určí typ výsledku. */
SemanticResult semantic_check_unary(UnaryOp op, DataType operand_type,
                                    DataType *result_type);

/* Ověří platnost relační podmínky. */
SemanticResult semantic_check_condition(DataType condition_type,
                                        bool is_relational_expression);

/* Zkontroluje přiřazení do existující proměnné. */
SemanticResult semantic_check_assignment(Scope *scope, const char *name,
                                         DataType value_type);

/* Zaregistruje proměnnou a ověří typ inicializace. */
SemanticResult semantic_declare_variable(Scope *scope, const char *name,
                                         DataType declared_type,
                                         DataType value_type, bool is_mutable);

/* Ověří existenci funkce, počet a typy argumentů. */
SemanticResult semantic_check_function_call(Scope *scope, const char *name,
                                            const DataType *argument_types,
                                            size_t argument_count);

/* Zaregistruje funkci do globální tabulky symbolů. */
SemanticResult semantic_declare_function(Scope *global_scope, const char *name,
                                         const FunctionParam *params,
                                         size_t param_count,
                                         DataType return_type, bool is_main);

/* Ověří existenci právě jedné vstupní funkce @main. */
SemanticResult semantic_check_main(const Scope *global_scope);

/* Zaregistruje vestavěné funkce IFJ26. */
SemanticResult semantic_register_builtins(Scope *global_scope);

/* Získá návratový typ funkce z tabulky symbolů. */
SemanticResult semantic_get_function_return_type(Scope *scope, const char *name,
                                                 DataType *return_type);

/* Uloží odvozený návratový typ funkce. */
SemanticResult semantic_set_function_return_type(Scope *scope, const char *name,
                                                 DataType inferred_type);

/* Zkontroluje typ hodnoty vracené příkazem return. */
SemanticResult semantic_check_return(DataType function_return_type,
                                     DataType value_type, bool has_value);

/* Ověří povinnost explicitního návratového typu funkce. */
SemanticResult semantic_check_function_return_requirement(
    bool has_explicit_return_type, bool contains_return, bool is_recursive);

/* Zaregistruje parametry funkce do jejího rozsahu platnosti. */
SemanticResult semantic_register_parameters(Scope *function_scope,
                                            const FunctionParam *params,
                                            size_t param_count);

/* Určí výsledný typ bloku podle posledního příkazu. */
SemanticResult semantic_get_block_result_type(BlockLastStatement last_statement,
                                              DataType statement_type,
                                              DataType *result_type);

/* Provede sémantickou analýzu AST bez převzetí jeho vlastnictví. */
SemanticResult semantic_analyze_program(AstNode *program);

#endif
