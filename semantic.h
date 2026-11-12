#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdbool.h>
#include "symtable.h"

bool semantic_types_compatible(
    DataType expected,
    DataType actual
);

typedef enum {
    SEMANTIC_OK = 0,
    SEMANTIC_UNDEFINED = 3,
    SEMANTIC_REDEFINITION = 4,
    SEMANTIC_ARGUMENT_ERROR = 5,
    SEMANTIC_TYPE_ERROR = 6,
    SEMANTIC_IMMUTABLE = 7,
    SEMANTIC_OTHER_ERROR = 10,
    SEMANTIC_INTERNAL_ERROR = 99
} SemanticResult;

typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV
} ArithmeticOp;

typedef enum {
    OP_UNARY_MINUS
} UnaryOp;

typedef enum {
    OP_LT,
    OP_LE,
    OP_GT,
    OP_GE,
    OP_EQ,
    OP_NE
} RelationalOp;

typedef enum {
    BLOCK_LAST_EXPRESSION,
    BLOCK_LAST_FUNCTION_CALL,
    BLOCK_LAST_DECLARATION,
    BLOCK_LAST_ASSIGNMENT,
    BLOCK_LAST_WHILE
} BlockLastStatement;

SemanticResult semantic_check_relational(
    RelationalOp op,
    DataType left,
    DataType right,
    DataType *result_type
);

SemanticResult semantic_check_arithmetic(
    ArithmeticOp op,
    DataType left,
    DataType right,
    DataType *result_type
);

SemanticResult semantic_check_assignment(
    Scope *scope,
    const char *name,
    DataType value_type
);

SemanticResult semantic_declare_variable(
    Scope *scope,
    const char *name,
    DataType declared_type,
    DataType value_type,
    bool is_mutable
);

SemanticResult semantic_check_function_call(
    Scope *scope,
    const char *name,
    const DataType *argument_types,
    size_t argument_count
);

SemanticResult semantic_declare_function(
    Scope *global_scope,
    const char *name,
    const FunctionParam *params,
    size_t param_count,
    DataType return_type,
    bool is_main
);

SemanticResult semantic_check_main(const Scope *global_scope);

SemanticResult semantic_register_builtins(
    Scope *global_scope
);

SemanticResult semantic_get_function_return_type(
    Scope *scope,
    const char *name,
    DataType *return_type
);

SemanticResult semantic_check_return(
    DataType function_return_type,
    DataType value_type,
    bool has_value
);

SemanticResult semantic_set_function_return_type(
    Scope *scope,
    const char *name,
    DataType inferred_type
);

SemanticResult semantic_check_function_return_requirement(
    bool has_explicit_return_type,
    bool contains_return,
    bool is_recursive
);

SemanticResult semantic_check_unary(
    UnaryOp op,
    DataType operand_type,
    DataType *result_type
);

SemanticResult semantic_check_condition(
    DataType condition_type,
    bool is_relational_expression
);

SemanticResult semantic_register_parameters(
    Scope *function_scope,
    const FunctionParam *params,
    size_t param_count
);

SemanticResult semantic_get_block_result_type(
    BlockLastStatement last_statement,
    DataType statement_type,
    DataType *result_type
);

#endif