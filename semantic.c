#include "semantic.h"
#include <string.h>

// Kontrola typu povoleneho pro promenne a parametry
static bool semantic_valid_type(DataType type) {
    switch (type) {
        case TYPE_INT:
        case TYPE_DOUBLE:
        case TYPE_STRING:
        case TYPE_UNIT:
            return true;

        default:
            return false;
    }
}

bool semantic_types_compatible(
    DataType expected,
    DataType actual
) {
    // Pomocne a nezname typy nejsou kompatibilni.
    if (expected == TYPE_UNKNOWN ||
        actual == TYPE_UNKNOWN ||
        expected == TYPE_ANY ||
        actual == TYPE_ANY) {
        return false;
    }

    // Povolené konkretni typy.
    bool valid_expected =
        semantic_valid_type(expected);

    bool valid_actual =
        semantic_valid_type(actual);

    if (!valid_expected || !valid_actual) {
        return false;
    }

    // Stejne typy jsou kompatibilni.
    if (expected == actual) {
        return true;
    }

    // Jedina implicitni konverze: Int -> Double.
    if (expected == TYPE_DOUBLE &&
        actual == TYPE_INT) {
        return true;
    }

    return false;
}

SemanticResult semantic_check_assignment(
    Scope *scope,
    const char *name,
    DataType value_type
) {
    if (scope == NULL || name == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Vyhledani promenne v aktualnim nebo nadrazenem scope
    AVLNode *node = scope_search(scope, name);

    if (node == NULL) {
        return SEMANTIC_IMMUTABLE;
    }

    // Leva strana musi byt promenna
    if (node->symbol.kind != SYMBOL_VARIABLE) {
    return SEMANTIC_IMMUTABLE;
    }

    // Do val nelze znovu priradit
    if (!node->symbol.is_mutable) {
        return SEMANTIC_IMMUTABLE;
    }

    // Kontrola kompatibility datovych typu
    if (!semantic_types_compatible(
            node->symbol.type, value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}

SemanticResult semantic_declare_variable(
    Scope *scope,
    const char *name,
    DataType declared_type,
    DataType value_type,
    bool is_mutable
) {
    if (scope == NULL || name == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Kontrola duplicit pouze v aktualnim scope
    if (avl_search(scope->symbols, name) != NULL) {
        return SEMANTIC_REDEFINITION;
    }

    // Zjisteni vysledneho typu promenne
    DataType final_type = declared_type;

    if (declared_type == TYPE_UNKNOWN) {
        final_type = value_type;
    }

    // Typ nelze odvodit
    if (!semantic_valid_type(final_type) ||
    !semantic_valid_type(value_type)) {
    return SEMANTIC_TYPE_ERROR;
}

    // Kontrola kompatibility inicializace
    if (!semantic_types_compatible(final_type, value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    Symbol symbol = {
        .kind = SYMBOL_VARIABLE,
        .type = final_type,
        .is_mutable = is_mutable
    };

    SymtableResult result =
        scope_insert(scope, name, &symbol);

    if (result == SYMTABLE_DUPLICATE) {
        return SEMANTIC_REDEFINITION;
    }

    if (result != SYMTABLE_OK) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    return SEMANTIC_OK;
}

SemanticResult semantic_check_function_call(
    Scope *scope,
    const char *name,
    const DataType *argument_types,
    size_t argument_count
) {
    if (scope == NULL || name == NULL ||
        (argument_count > 0 && argument_types == NULL)) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    AVLNode *node = scope_search(scope, name);

    if (node == NULL) {
        return SEMANTIC_UNDEFINED;
    }

    if (node->symbol.kind != SYMBOL_FUNCTION) {
        return SEMANTIC_UNDEFINED;
    }

    if (node->symbol.param_count != argument_count) {
        return SEMANTIC_ARGUMENT_ERROR;
    }

    for (size_t i = 0; i < argument_count; i++) {
        DataType expected = node->symbol.params[i].type;
        DataType actual = argument_types[i];

        if (expected == TYPE_ANY) {
    if (actual == TYPE_INT ||
        actual == TYPE_DOUBLE ||
        actual == TYPE_STRING ||
        actual == TYPE_UNIT) {
        continue;
    }

    return SEMANTIC_ARGUMENT_ERROR;
}

if (!semantic_types_compatible(expected, actual)) {
    return SEMANTIC_ARGUMENT_ERROR;
}
    }

    return SEMANTIC_OK;
}

SemanticResult semantic_declare_function(
    Scope *global_scope,
    const char *name,
    const FunctionParam *params,
    size_t param_count,
    DataType return_type,
    bool is_main
) {
    if (global_scope == NULL || name == NULL ||
        (param_count > 0 && params == NULL)) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Kontrola navratoveho typu
// TYPE_UNKNOWN zatim dovolujeme pro pozdejsi odvozeni.
if (return_type != TYPE_UNKNOWN &&
    !semantic_valid_type(return_type)) {
    return SEMANTIC_TYPE_ERROR;
}

// Kontrola datovych typu parametru
for (size_t i = 0; i < param_count; i++) {
    if (!semantic_valid_type(params[i].type)) {
        return SEMANTIC_TYPE_ERROR;
    }
}

    // Kontrola duplicitnich nazvu parametru
    for (size_t i = 0; i < param_count; i++) {
        if (params[i].name == NULL) {
    return SEMANTIC_INTERNAL_ERROR;
}

if (params[i].name[0] == '\0') {
    return SEMANTIC_INTERNAL_ERROR;
}

        for (size_t j = i + 1; j < param_count; j++) {
            if (params[j].name == NULL) {
                return SEMANTIC_INTERNAL_ERROR;
            }

            if (strcmp(params[i].name, params[j].name) == 0) {
                return SEMANTIC_REDEFINITION;
            }
        }
    }

    // Funkce @main nesmi mit parametry
    if (is_main && param_count != 0) {
        return SEMANTIC_ARGUMENT_ERROR;
    }

    // Funkce @main musi vracet Unit
    if (is_main && return_type != TYPE_UNIT) {
        return SEMANTIC_TYPE_ERROR;
    }
   
Symbol function = {
    .kind = SYMBOL_FUNCTION,
    .params = (FunctionParam *)params,
    .param_count = param_count,
    .return_type = return_type,
    .is_main = is_main,
    .has_explicit_return_type =
        (return_type != TYPE_UNKNOWN)
};

    SymtableResult result =
        scope_insert(global_scope, name, &function);

    if (result == SYMTABLE_DUPLICATE) {
        return SEMANTIC_REDEFINITION;
    }

    if (result != SYMTABLE_OK) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    return SEMANTIC_OK;
}

// Spocita funkce oznacene @main
static size_t count_main_functions(const AVLNode *node) {
    if (node == NULL) {
        return 0;
    }

    size_t count = 0;

    if (node->symbol.kind == SYMBOL_FUNCTION &&
        node->symbol.is_main) {
        count = 1;
    }

    count += count_main_functions(node->left);
    count += count_main_functions(node->right);

    return count;
}

// Kontrola vstupni funkce programu
SemanticResult semantic_check_main(
    const Scope *global_scope
) {
    if (global_scope == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    size_t count =
        count_main_functions(global_scope->symbols);

    if (count == 0) {
        return SEMANTIC_UNDEFINED;
    }

    if (count > 1) {
        return SEMANTIC_REDEFINITION;
    }

    return SEMANTIC_OK;
}

// Registrace jedne vestavene funkce
static SemanticResult register_builtin(
    Scope *scope,
    const char *name,
    const DataType *types,
    size_t count,
    DataType return_type
) {
    if (scope == NULL || name == NULL ||
        (count > 0 && types == NULL)) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Zadna z vestavenych funkci nema vice nez 3 parametry
    FunctionParam params[3] = {0};

    if (count > 3) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    for (size_t i = 0; i < count; i++) {
        // Jmena parametru nejsou pro kontrolu volani
        // dulezita, ale musi byt platna
        params[i].name = (char *)"parameter";
        params[i].type = types[i];
    }

    Symbol function = {
        .kind = SYMBOL_FUNCTION,
        .params = count > 0 ? params : NULL,
        .param_count = count,
        .return_type = return_type,
        .is_main = false,
        .has_explicit_return_type = true
    };

    SymtableResult result =
        scope_insert(scope, name, &function);

    if (result == SYMTABLE_DUPLICATE) {
        return SEMANTIC_REDEFINITION;
    }

    if (result != SYMTABLE_OK) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    return SEMANTIC_OK;
}

// Registrace vsech zakladnich vestavenych funkci IFJ26
SemanticResult semantic_register_builtins(
    Scope *global_scope
) {
    if (global_scope == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    SemanticResult result;

    const DataType any[] = {TYPE_ANY};
    const DataType one_double[] = {TYPE_DOUBLE};
    const DataType one_string[] = {TYPE_STRING};
    const DataType one_int[] = {TYPE_INT};
    const DataType string_int[] = {
        TYPE_STRING, TYPE_INT
    };
    const DataType substring[] = {
        TYPE_STRING, TYPE_INT, TYPE_INT
    };

#define REGISTER(name, types, count, ret)                  \
    do {                                                   \
        result = register_builtin(                         \
            global_scope, name, types, count, ret          \
        );                                                 \
        if (result != SEMANTIC_OK) {                       \
            return result;                                \
        }                                                  \
    } while (0)

    REGISTER("print", any, 1, TYPE_UNIT);
    REGISTER("readLine", NULL, 0, TYPE_STRING);
    REGISTER("readInt", NULL, 0, TYPE_INT);
    REGISTER("readDouble", NULL, 0, TYPE_DOUBLE);
    REGISTER("toStr", any, 1, TYPE_STRING);
    REGISTER("toInt", one_double, 1, TYPE_INT);
    REGISTER("strLength", one_string, 1, TYPE_INT);
    REGISTER("subStr", substring, 3, TYPE_STRING);
    REGISTER("ord", string_int, 2, TYPE_INT);
    REGISTER("chr", one_int, 1, TYPE_STRING);

#undef REGISTER

    return SEMANTIC_OK;
}

SemanticResult semantic_get_function_return_type(
    Scope *scope,
    const char *name,
    DataType *return_type
) {
    if (scope == NULL || name == NULL ||
        return_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    AVLNode *node = scope_search(scope, name);

    if (node == NULL ||
        node->symbol.kind != SYMBOL_FUNCTION) {
        return SEMANTIC_UNDEFINED;
    }

    if (node->symbol.return_type == TYPE_UNKNOWN) {
        return SEMANTIC_TYPE_ERROR;
    }

    *return_type = node->symbol.return_type;

    return SEMANTIC_OK;
}

SemanticResult semantic_check_return(
    DataType function_return_type,
    DataType value_type,
    bool has_value
) {
    // Navratovy typ musi byt platny.
    if (!semantic_valid_type(function_return_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    // Return bez vyrazu je povolen pouze pro Unit.
    if (!has_value) {
        return function_return_type == TYPE_UNIT
            ? SEMANTIC_OK
            : SEMANTIC_TYPE_ERROR;
    }

    // Typ vraceneho vyrazu musi byt znamy.
    // TYPE_ANY je pomocny typ pro vestavene funkce.
    if (!semantic_valid_type(value_type)) {
    return SEMANTIC_TYPE_ERROR;
    }

    // Explicitni Unit muze zahodit hodnotu vyrazu.
    if (function_return_type == TYPE_UNIT) {
        return SEMANTIC_OK;
    }

    // Kontrola kompatibility navratove hodnoty.
    if (!semantic_types_compatible(
            function_return_type, value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}


SemanticResult semantic_check_arithmetic(
    ArithmeticOp op,
    DataType left,
    DataType right,
    DataType *result_type
) {
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    if (op != OP_ADD && op != OP_SUB &&
        op != OP_MUL && op != OP_DIV) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Spojovani dvou retezcu
    if (op == OP_ADD &&
        left == TYPE_STRING &&
        right == TYPE_STRING) {
        *result_type = TYPE_STRING;
        return SEMANTIC_OK;
    }

    // Kontrola ciselnych typu
    bool left_numeric =
        left == TYPE_INT || left == TYPE_DOUBLE;

    bool right_numeric =
        right == TYPE_INT || right == TYPE_DOUBLE;

    if (!left_numeric || !right_numeric) {
        return SEMANTIC_TYPE_ERROR;
    }

    // Pokud je alespon jeden operand Double,
    // vysledek bude Double.
    if (left == TYPE_DOUBLE || right == TYPE_DOUBLE) {
        *result_type = TYPE_DOUBLE;
    } else {
        *result_type = TYPE_INT;
    }

    return SEMANTIC_OK;
}

SemanticResult semantic_check_relational(
    RelationalOp op,
    DataType left,
    DataType right,
    DataType *result_type
) {
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    // Kontrola platnosti operatoru
    if (op < OP_LT || op > OP_NE) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    bool left_numeric =
        left == TYPE_INT || left == TYPE_DOUBLE;

    bool right_numeric =
        right == TYPE_INT || right == TYPE_DOUBLE;

    bool both_numeric = left_numeric && right_numeric;

    bool both_strings =
        left == TYPE_STRING && right == TYPE_STRING;

    // Operatory <, <=, >, >=
    if (op == OP_LT || op == OP_LE ||
        op == OP_GT || op == OP_GE) {

        if (!both_numeric && !both_strings) {
            return SEMANTIC_TYPE_ERROR;
        }
    }

    // Operatory == a !=
    else {
        bool same_type =
            left == right &&
            (left == TYPE_INT ||
             left == TYPE_DOUBLE ||
             left == TYPE_STRING ||
             left == TYPE_UNIT);

        if (!same_type && !both_numeric) {
            return SEMANTIC_TYPE_ERROR;
        }
    }

    *result_type = TYPE_BOOLEAN;

    return SEMANTIC_OK;
}

SemanticResult semantic_set_function_return_type(
    Scope *scope,
    const char *name,
    DataType inferred_type
) {
    if (scope == NULL || name == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Odvozeny typ musi byt platny.
    if (!semantic_valid_type(inferred_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    AVLNode *node = scope_search(scope, name);

    if (node == NULL ||
        node->symbol.kind != SYMBOL_FUNCTION) {
        return SEMANTIC_UNDEFINED;
    }

    // Typ muzeme odvodit pouze jednou.
    // Explicitne uvedeny typ nesmime prepsat.
    if (node->symbol.has_explicit_return_type ||
    node->symbol.return_type != TYPE_UNKNOWN) {
    return SEMANTIC_TYPE_ERROR;
    }

    node->symbol.return_type = inferred_type;

    return SEMANTIC_OK;
}

SemanticResult semantic_check_function_return_requirement(
    bool has_explicit_return_type,
    bool contains_return,
    bool is_recursive
) {
    if ((contains_return || is_recursive) &&
        !has_explicit_return_type) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}

SemanticResult semantic_check_unary(
    UnaryOp op,
    DataType operand_type,
    DataType *result_type
) {
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    // Kontrola platnosti operatoru.
    if (op != OP_UNARY_MINUS) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Unarni minus je povoleno pouze pro cisla.
    if (operand_type != TYPE_INT &&
        operand_type != TYPE_DOUBLE) {
        return SEMANTIC_TYPE_ERROR;
    }

    // Unarni minus nemeni datovy typ.
    *result_type = operand_type;

    return SEMANTIC_OK;
}

SemanticResult semantic_check_condition(
    DataType condition_type,
    bool is_relational_expression
) {
    if (condition_type != TYPE_BOOLEAN ||
        !is_relational_expression) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}

SemanticResult semantic_register_parameters(
    Scope *function_scope,
    const FunctionParam *params,
    size_t param_count
) {
    if (function_scope == NULL ||
        (param_count > 0 && params == NULL)) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    // Prvni pruchod: kontrola vsech parametru.
    // Zatim nic nevkladame do tabulky.
    for (size_t i = 0; i < param_count; i++) {
        if (params[i].name == NULL ||
            params[i].name[0] == '\0') {
            return SEMANTIC_INTERNAL_ERROR;
        }

        if (!semantic_valid_type(params[i].type)) {
            return SEMANTIC_TYPE_ERROR;
        }

        // Kontrola kolize v aktualnim scope.
        if (avl_search(
                function_scope->symbols,
                params[i].name) != NULL) {
            return SEMANTIC_REDEFINITION;
        }

        // Kontrola duplicit mezi parametry.
        for (size_t j = 0; j < i; j++) {
            if (strcmp(params[i].name,
                       params[j].name) == 0) {
                return SEMANTIC_REDEFINITION;
            }
        }
    }

    // Druhy pruchod: vlozeni parametru.
    for (size_t i = 0; i < param_count; i++) {
        Symbol symbol = {0};
        symbol.kind = SYMBOL_VARIABLE;
        symbol.type = params[i].type;
        symbol.is_mutable = false;

        SymtableResult result = scope_insert(
            function_scope,
            params[i].name,
            &symbol
        );

        if (result == SYMTABLE_DUPLICATE) {
            return SEMANTIC_REDEFINITION;
        }

        if (result != SYMTABLE_OK) {
            return SEMANTIC_INTERNAL_ERROR;
        }
    }

    return SEMANTIC_OK;
}

SemanticResult semantic_get_block_result_type(
    BlockLastStatement last_statement,
    DataType statement_type,
    DataType *result_type
) {
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    switch (last_statement) {
        case BLOCK_LAST_EXPRESSION:
        case BLOCK_LAST_FUNCTION_CALL:
            // Posledni vyraz urcuje typ bloku.
            if (!semantic_valid_type(statement_type)) {
                return SEMANTIC_TYPE_ERROR;
            }

            *result_type = statement_type;
            return SEMANTIC_OK;

        case BLOCK_LAST_DECLARATION:
        case BLOCK_LAST_ASSIGNMENT:
        case BLOCK_LAST_WHILE:
            // Tyto prikazy maji vysledek Unit.
            *result_type = TYPE_UNIT;
            return SEMANTIC_OK;

        default:
            return SEMANTIC_INTERNAL_ERROR;
    }
}
