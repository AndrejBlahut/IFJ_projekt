#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdbool.h>
#include <stddef.h>

#include "symtable.h"
#include "ast.h"

/* Navratove kody semanticke analyzy. */
typedef enum {
    SEMANTIC_OK = 0,
    SEMANTIC_UNDEFINED = 3,
    SEMANTIC_REDEFINITION = 4,
    SEMANTIC_ARGUMENT_ERROR = 5,
    SEMANTIC_TYPE_ERROR = 6,
    SEMANTIC_IMMUTABLE = 7,
    SEMANTIC_OTHER_ERROR = 10,
    SEMANTIC_INTERNAL_ERROR = 99,

    /* Interni stav pro dosud neodvozeny navratovy typ. */
    SEMANTIC_PENDING_TYPE = 100
} SemanticResult;

/* Aritmeticke operatory. */
typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV
} ArithmeticOp;

/* Unarni operatory. */
typedef enum {
    OP_UNARY_MINUS
} UnaryOp;

/* Relacni operatory. */
typedef enum {
    OP_LT,
    OP_LE,
    OP_GT,
    OP_GE,
    OP_EQ,
    OP_NE
} RelationalOp;

/* Druhy posledniho prikazu bloku. */
typedef enum {
    BLOCK_LAST_EXPRESSION,
    BLOCK_LAST_FUNCTION_CALL,
    BLOCK_LAST_DECLARATION,
    BLOCK_LAST_ASSIGNMENT,
    BLOCK_LAST_WHILE
} BlockLastStatement;

/* Overi kompatibilitu dvou datovych typu. */
bool semantic_types_compatible(
    DataType expected,
    DataType actual
);

/* Zkontroluje aritmetickou operaci a urci typ vysledku. */
SemanticResult semantic_check_arithmetic(
    ArithmeticOp op,
    DataType left,
    DataType right,
    DataType *result_type
);

/* Zkontroluje relacni operaci a urci typ vysledku. */
SemanticResult semantic_check_relational(
    RelationalOp op,
    DataType left,
    DataType right,
    DataType *result_type
);

/* Zkontroluje unarni minus a urci typ vysledku. */
SemanticResult semantic_check_unary(
    UnaryOp op,
    DataType operand_type,
    DataType *result_type
);

/* Overi platnost relacni podminky. */
SemanticResult semantic_check_condition(
    DataType condition_type,
    bool is_relational_expression
);

/* Zkontroluje prirazeni do existujici promenne. */
SemanticResult semantic_check_assignment(
    Scope *scope,
    const char *name,
    DataType value_type
);

/* Zaregistruje promennou a overi typ inicializace. */
SemanticResult semantic_declare_variable(
    Scope *scope,
    const char *name,
    DataType declared_type,
    DataType value_type,
    bool is_mutable
);

/* Overi existenci funkce, pocet a typy argumentu. */
SemanticResult semantic_check_function_call(
    Scope *scope,
    const char *name,
    const DataType *argument_types,
    size_t argument_count
);

/* Zaregistruje funkci do globalni tabulky symbolu. */
SemanticResult semantic_declare_function(
    Scope *global_scope,
    const char *name,
    const FunctionParam *params,
    size_t param_count,
    DataType return_type,
    bool is_main
);

/* Overi existenci prave jedne vstupni funkce @main. */
SemanticResult semantic_check_main(
    const Scope *global_scope
);

/* Zaregistruje vestavene funkce IFJ26. */
SemanticResult semantic_register_builtins(
    Scope *global_scope
);

/* Ziska navratovy typ funkce z tabulky symbolu. */
SemanticResult semantic_get_function_return_type(
    Scope *scope,
    const char *name,
    DataType *return_type
);

/* Ulozi odvozeny navratovy typ funkce. */
SemanticResult semantic_set_function_return_type(
    Scope *scope,
    const char *name,
    DataType inferred_type
);

/* Zkontroluje typ hodnoty vracene prikazem return. */
SemanticResult semantic_check_return(
    DataType function_return_type,
    DataType value_type,
    bool has_value
);

/* Overi povinnost explicitniho navratoveho typu funkce. */
SemanticResult semantic_check_function_return_requirement(
    bool has_explicit_return_type,
    bool contains_return,
    bool is_recursive
);

/* Zaregistruje parametry funkce do jejiho scope. */
SemanticResult semantic_register_parameters(
    Scope *function_scope,
    const FunctionParam *params,
    size_t param_count
);

/* Urci vysledny typ bloku podle posledniho prikazu. */
SemanticResult semantic_get_block_result_type(
    BlockLastStatement last_statement,
    DataType statement_type,
    DataType *result_type
);

/* Provede semantickou analyzu AST bez prevzeti jeho vlastnictvi. */
SemanticResult semantic_analyze_program(
    const AstNode *program
);

#endif
