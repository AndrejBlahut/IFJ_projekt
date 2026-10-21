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

#endif