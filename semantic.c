/*
 * IFJ26 – sémantická analýza
 * Autor: Filip Jeřábek (xjerabf00)
 */
#include "semantic.h"
#include "ast.h"

#include <string.h>
#include <stdlib.h>
#include <stdint.h>

/* Ověří, zda je datový typ povolený pro proměnné a parametry. */
static bool semantic_valid_type(DataType type)
{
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

/* Ověří kompatibilitu dvou datových typů. */
bool semantic_types_compatible(DataType expected, DataType actual)
{
    if (expected == TYPE_UNKNOWN || actual == TYPE_UNKNOWN ||
        expected == TYPE_ANY || actual == TYPE_ANY) {
        return false;
    }

    bool valid_expected = semantic_valid_type(expected);
    bool valid_actual = semantic_valid_type(actual);

    if (!valid_expected || !valid_actual) {
        return false;
    }

    if (expected == actual) {
        return true;
    }

    /* Jediná implicitní konverze je Int na Double. */
    if (expected == TYPE_DOUBLE && actual == TYPE_INT) {
        return true;
    }

    return false;
}

/* Zkontroluje přiřazení do existující proměnné. */
SemanticResult semantic_check_assignment(Scope *scope, const char *name,
                                         DataType value_type)
{
    if (scope == NULL || name == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    AVLNode *node = scope_search(scope, name);

    if (node == NULL) {
        return SEMANTIC_IMMUTABLE;
    }

    if (node->symbol.kind != SYMBOL_VARIABLE) {
        return SEMANTIC_IMMUTABLE;
    }

    if (!node->symbol.is_mutable) {
        return SEMANTIC_IMMUTABLE;
    }

    if (!semantic_types_compatible(node->symbol.type, value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}

/* Zaregistruje proměnnou a ověří typ inicializace. */
SemanticResult semantic_declare_variable(Scope *scope, const char *name,
                                         DataType declared_type,
                                         DataType value_type, bool is_mutable)
{
    if (scope == NULL || name == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    if (scope_search_local(scope, name) != NULL) {
        return SEMANTIC_REDEFINITION;
    }

    DataType final_type = declared_type;

    if (declared_type == TYPE_UNKNOWN) {
        final_type = value_type;
    }

    if (!semantic_valid_type(final_type) || !semantic_valid_type(value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    if (!semantic_types_compatible(final_type, value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    Symbol symbol = {
        .kind = SYMBOL_VARIABLE, .type = final_type, .is_mutable = is_mutable};

    SymtableResult result = scope_insert(scope, name, &symbol);

    if (result == SYMTABLE_DUPLICATE) {
        return SEMANTIC_REDEFINITION;
    }

    if (result != SYMTABLE_OK) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    return SEMANTIC_OK;
}

/* Zkontroluje existenci funkce a její argumenty. */
SemanticResult semantic_check_function_call(Scope *scope, const char *name,
                                            const DataType *argument_types,
                                            size_t argument_count)
{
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

        /* TYPE_ANY povoluje vybrané typy vestavěných funkcí. */
        if (expected == TYPE_ANY) {
            if (actual == TYPE_INT || actual == TYPE_DOUBLE ||
                actual == TYPE_STRING || actual == TYPE_UNIT) {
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

/* Zaregistruje funkci do globální tabulky symbolů. */
SemanticResult semantic_declare_function(Scope *global_scope, const char *name,
                                         const FunctionParam *params,
                                         size_t param_count,
                                         DataType return_type, bool is_main)
{
    if (global_scope == NULL || name == NULL ||
        (param_count > 0 && params == NULL)) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    /* Neznámý typ je dočasně povolen pro pozdější odvození. */
    if (return_type != TYPE_UNKNOWN && !semantic_valid_type(return_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    for (size_t i = 0; i < param_count; i++) {
        if (!semantic_valid_type(params[i].type)) {
            return SEMANTIC_TYPE_ERROR;
        }
    }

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

    if (is_main && param_count != 0) {
        return SEMANTIC_ARGUMENT_ERROR;
    }

    /* AI (ChatGPT): prompt "ok" – pokracovani kontroly syntaxe a semantiky podle IFJ26. */
    if (is_main && return_type != TYPE_UNIT && return_type != TYPE_UNKNOWN) {
        return SEMANTIC_TYPE_ERROR;
    }

    Symbol function = {.kind = SYMBOL_FUNCTION,
                       .params = (FunctionParam *)params,
                       .param_count = param_count,
                       .return_type = return_type,
                       .is_main = is_main,
                       .has_explicit_return_type =
                           (return_type != TYPE_UNKNOWN)};

    SymtableResult result = scope_insert(global_scope, name, &function);

    if (result == SYMTABLE_DUPLICATE) {
        return SEMANTIC_REDEFINITION;
    }

    if (result != SYMTABLE_OK) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    return SEMANTIC_OK;
}

/* Ověří existenci právě jedné vstupní funkce @main. */
SemanticResult semantic_check_main(const Scope *global_scope)
{
    if (global_scope == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    size_t count = scope_count_main_functions(global_scope);

    if (count == 0) {
        return SEMANTIC_UNDEFINED;
    }

    if (count > 1) {
        return SEMANTIC_REDEFINITION;
    }

    return SEMANTIC_OK;
}

/* Zaregistruje jednu vestavěnou funkci. */
static SemanticResult register_builtin(Scope *scope, const char *name,
                                       const DataType *types, size_t count,
                                       DataType return_type)
{
    if (scope == NULL || name == NULL || (count > 0 && types == NULL)) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    FunctionParam params[3] = {0};

    if (count > 3) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    for (size_t i = 0; i < count; i++) {
        params[i].name = (char *)"parameter";
        params[i].type = types[i];
    }

    Symbol function = {.kind = SYMBOL_FUNCTION,
                       .params = count > 0 ? params : NULL,
                       .param_count = count,
                       .return_type = return_type,
                       .is_main = false,
                       .has_explicit_return_type = true};

    SymtableResult result = scope_insert(scope, name, &function);

    if (result == SYMTABLE_DUPLICATE) {
        return SEMANTIC_REDEFINITION;
    }

    if (result != SYMTABLE_OK) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    return SEMANTIC_OK;
}

/* Zaregistruje všechny podporované vestavěné funkce IFJ26. */
SemanticResult semantic_register_builtins(Scope *global_scope)
{
    if (global_scope == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    SemanticResult result;

    const DataType any[] = {TYPE_ANY};
    const DataType one_double[] = {TYPE_DOUBLE};
    const DataType one_string[] = {TYPE_STRING};
    const DataType one_int[] = {TYPE_INT};

    const DataType string_int[] = {TYPE_STRING, TYPE_INT};

    const DataType substring[] = {TYPE_STRING, TYPE_INT, TYPE_INT};

#define REGISTER(name, types, count, ret)                                      \
    do {                                                                       \
        result = register_builtin(global_scope, name, types, count, ret);      \
        if (result != SEMANTIC_OK) {                                           \
            return result;                                                     \
        }                                                                      \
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

/* Získá návratový typ funkce z tabulky symbolů. */
SemanticResult semantic_get_function_return_type(Scope *scope, const char *name,
                                                 DataType *return_type)
{
    if (scope == NULL || name == NULL || return_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    AVLNode *node = scope_search(scope, name);

    if (node == NULL || node->symbol.kind != SYMBOL_FUNCTION) {
        return SEMANTIC_UNDEFINED;
    }

    if (node->symbol.return_type == TYPE_UNKNOWN) {
        return SEMANTIC_PENDING_TYPE;
    }

    *return_type = node->symbol.return_type;

    return SEMANTIC_OK;
}

/* Zkontroluje typ hodnoty vracené příkazem return. */
SemanticResult semantic_check_return(DataType function_return_type,
                                     DataType value_type, bool has_value)
{
    if (!semantic_valid_type(function_return_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    if (!has_value) {
        return function_return_type == TYPE_UNIT ? SEMANTIC_OK
                                                 : SEMANTIC_TYPE_ERROR;
    }

    if (!semantic_valid_type(value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    /* Funkce s typem Unit může zahodit vracenou hodnotu. */
    if (function_return_type == TYPE_UNIT) {
        return SEMANTIC_OK;
    }

    if (!semantic_types_compatible(function_return_type, value_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}

/* Zkontroluje aritmetickou operaci a určí typ výsledku. */
SemanticResult semantic_check_arithmetic(ArithmeticOp op, DataType left,
                                         DataType right, DataType *result_type)
{
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    if (op != OP_ADD && op != OP_SUB && op != OP_MUL && op != OP_DIV) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    if (op == OP_ADD && left == TYPE_STRING && right == TYPE_STRING) {
        *result_type = TYPE_STRING;
        return SEMANTIC_OK;
    }

    bool left_numeric = left == TYPE_INT || left == TYPE_DOUBLE;

    bool right_numeric = right == TYPE_INT || right == TYPE_DOUBLE;

    if (!left_numeric || !right_numeric) {
        return SEMANTIC_TYPE_ERROR;
    }

    if (left == TYPE_DOUBLE || right == TYPE_DOUBLE) {
        *result_type = TYPE_DOUBLE;
    } else {
        *result_type = TYPE_INT;
    }

    return SEMANTIC_OK;
}

/* Zkontroluje relační operaci a určí typ výsledku. */
SemanticResult semantic_check_relational(RelationalOp op, DataType left,
                                         DataType right, DataType *result_type)
{
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    if (op < OP_LT || op > OP_NE) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    bool left_numeric = left == TYPE_INT || left == TYPE_DOUBLE;

    bool right_numeric = right == TYPE_INT || right == TYPE_DOUBLE;

    bool both_numeric = left_numeric && right_numeric;

    bool both_strings = left == TYPE_STRING && right == TYPE_STRING;

    if (op == OP_LT || op == OP_LE || op == OP_GT || op == OP_GE) {

        if (!both_numeric && !both_strings) {
            return SEMANTIC_TYPE_ERROR;
        }
    } else {
        bool same_type =
            left == right && (left == TYPE_INT || left == TYPE_DOUBLE ||
                              left == TYPE_STRING || left == TYPE_UNIT);

        if (!same_type && !both_numeric) {
            return SEMANTIC_TYPE_ERROR;
        }
    }

    *result_type = TYPE_BOOLEAN;

    return SEMANTIC_OK;
}

/* Uloží odvozený návratový typ funkce do tabulky symbolů. */
SemanticResult semantic_set_function_return_type(Scope *scope, const char *name,
                                                 DataType inferred_type)
{
    if (scope == NULL || name == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    if (!semantic_valid_type(inferred_type)) {
        return SEMANTIC_TYPE_ERROR;
    }

    AVLNode *node = scope_search(scope, name);

    if (node == NULL || node->symbol.kind != SYMBOL_FUNCTION) {
        return SEMANTIC_UNDEFINED;
    }

    if (node->symbol.has_explicit_return_type ||
        node->symbol.return_type != TYPE_UNKNOWN) {
        return SEMANTIC_TYPE_ERROR;
    }

    node->symbol.return_type = inferred_type;

    return SEMANTIC_OK;
}

/* Ověří povinnost explicitního návratového typu funkce. */
SemanticResult semantic_check_function_return_requirement(
    bool has_explicit_return_type, bool contains_return, bool is_recursive)
{
    if ((contains_return || is_recursive) && !has_explicit_return_type) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}

/* Zkontroluje unární minus a určí typ výsledku. */
SemanticResult semantic_check_unary(UnaryOp op, DataType operand_type,
                                    DataType *result_type)
{
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    if (op != OP_UNARY_MINUS) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    if (operand_type != TYPE_INT && operand_type != TYPE_DOUBLE) {
        return SEMANTIC_TYPE_ERROR;
    }

    *result_type = operand_type;

    return SEMANTIC_OK;
}

/* Ověří platnost relační podmínky. */
SemanticResult semantic_check_condition(DataType condition_type,
                                        bool is_relational_expression)
{
    if (condition_type != TYPE_BOOLEAN || !is_relational_expression) {
        return SEMANTIC_TYPE_ERROR;
    }

    return SEMANTIC_OK;
}

/* Zaregistruje parametry funkce do jejího rozsahu platnosti. */
SemanticResult semantic_register_parameters(Scope *function_scope,
                                            const FunctionParam *params,
                                            size_t param_count)
{
    if (function_scope == NULL || (param_count > 0 && params == NULL)) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    /* Před vložením zkontroluje všechny parametry. */
    for (size_t i = 0; i < param_count; i++) {
        if (params[i].name == NULL || params[i].name[0] == '\0') {
            return SEMANTIC_INTERNAL_ERROR;
        }

        if (!semantic_valid_type(params[i].type)) {
            return SEMANTIC_TYPE_ERROR;
        }

        if (scope_search_local(function_scope, params[i].name) != NULL) {
            return SEMANTIC_REDEFINITION;
        }

        for (size_t j = 0; j < i; j++) {
            if (strcmp(params[i].name, params[j].name) == 0) {
                return SEMANTIC_REDEFINITION;
            }
        }
    }

    /* Parametry se ukládají jako neměnné proměnné. */
    for (size_t i = 0; i < param_count; i++) {
        Symbol symbol = {0};

        symbol.kind = SYMBOL_VARIABLE;
        symbol.type = params[i].type;
        symbol.is_mutable = false;

        SymtableResult result =
            scope_insert(function_scope, params[i].name, &symbol);

        if (result == SYMTABLE_DUPLICATE) {
            return SEMANTIC_REDEFINITION;
        }

        if (result != SYMTABLE_OK) {
            return SEMANTIC_INTERNAL_ERROR;
        }
    }

    return SEMANTIC_OK;
}

/* Určí výsledný typ bloku podle posledního příkazu. */
SemanticResult semantic_get_block_result_type(BlockLastStatement last_statement,
                                              DataType statement_type,
                                              DataType *result_type)
{
    if (result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    *result_type = TYPE_UNKNOWN;

    switch (last_statement) {
    case BLOCK_LAST_EXPRESSION:
    case BLOCK_LAST_FUNCTION_CALL:
        if (!semantic_valid_type(statement_type)) {
            return SEMANTIC_TYPE_ERROR;
        }

        *result_type = statement_type;
        return SEMANTIC_OK;

    case BLOCK_LAST_DECLARATION:
    case BLOCK_LAST_ASSIGNMENT:
    case BLOCK_LAST_WHILE:
        *result_type = TYPE_UNIT;
        return SEMANTIC_OK;

    default:
        return SEMANTIC_INTERNAL_ERROR;
    }
}

/* Zaregistruje všechny funkce AST před kontrolou jejich těl. */
static SemanticResult semantic_register_ast_functions(const AstNode *program,
                                                      Scope *global_scope)
{
    if (program == NULL || global_scope == NULL ||
        program->kind != AST_PROGRAM) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    /* Registrace před kontrolou těl umožňuje dopředná volání. */
    for (size_t i = 0; i < program->as.program.count; ++i) {
        const AstNode *function = program->as.program.functions[i];

        if (function == NULL || function->kind != AST_FUNCTION ||
            function->as.function.name == NULL) {
            return SEMANTIC_INTERNAL_ERROR;
        }

        SemanticResult result = semantic_declare_function(
            global_scope, function->as.function.name,
            function->as.function.params, function->as.function.param_count,
            function->as.function.return_type, function->as.function.is_main);

        if (result != SEMANTIC_OK) {
            return result;
        }
    }

    return semantic_check_main(global_scope);
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav zpracování argumentů funkce, zkontroluj alokaci pole typů a jeho
 * uvolnění ve všech případech
 */

/* Rekurzivně určí datový typ výrazu reprezentovaného AST. */
static SemanticResult semantic_ast_expression_type(const AstNode *expression,
                                                   Scope *scope,
                                                   DataType *result_type)
{
    if (expression == NULL || scope == NULL || result_type == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    switch (expression->kind) {
    case AST_INT:
        *result_type = TYPE_INT;
        return SEMANTIC_OK;

    case AST_DOUBLE:
        *result_type = TYPE_DOUBLE;
        return SEMANTIC_OK;

    case AST_STRING:
        *result_type = TYPE_STRING;
        return SEMANTIC_OK;

    case AST_UNIT:
        *result_type = TYPE_UNIT;
        return SEMANTIC_OK;

    case AST_IDENTIFIER: {
        if (expression->as.identifier == NULL) {
            return SEMANTIC_INTERNAL_ERROR;
        }

        AVLNode *symbol = scope_search(scope, expression->as.identifier);

        if (symbol == NULL) {
            return SEMANTIC_UNDEFINED;
        }

        if (symbol->symbol.kind != SYMBOL_VARIABLE) {
            return SEMANTIC_TYPE_ERROR;
        }

        *result_type = symbol->symbol.type;
        return SEMANTIC_OK;
    }

    case AST_UNARY: {
        DataType operand_type = TYPE_UNKNOWN;

        SemanticResult result = semantic_ast_expression_type(
            expression->as.unary.operand, scope, &operand_type);

        if (result != SEMANTIC_OK) {
            return result;
        }

        if (expression->as.unary.op != AST_OP_NEGATE) {
            return SEMANTIC_INTERNAL_ERROR;
        }

        return semantic_check_unary(OP_UNARY_MINUS, operand_type, result_type);
    }

    case AST_BINARY: {
        DataType left_type = TYPE_UNKNOWN;
        DataType right_type = TYPE_UNKNOWN;

        SemanticResult result = semantic_ast_expression_type(
            expression->as.binary.left, scope, &left_type);

        if (result != SEMANTIC_OK) {
            return result;
        }

        result = semantic_ast_expression_type(expression->as.binary.right,
                                              scope, &right_type);

        if (result != SEMANTIC_OK) {
            return result;
        }

        AstOperator ast_op = expression->as.binary.op;

        if (ast_op == AST_OP_LESS || ast_op == AST_OP_LESS_EQUAL ||
            ast_op == AST_OP_GREATER || ast_op == AST_OP_GREATER_EQUAL ||
            ast_op == AST_OP_EQUAL || ast_op == AST_OP_NOT_EQUAL) {

            RelationalOp relational_op;

            switch (ast_op) {
            case AST_OP_LESS:
                relational_op = OP_LT;
                break;

            case AST_OP_LESS_EQUAL:
                relational_op = OP_LE;
                break;

            case AST_OP_GREATER:
                relational_op = OP_GT;
                break;

            case AST_OP_GREATER_EQUAL:
                relational_op = OP_GE;
                break;

            case AST_OP_EQUAL:
                relational_op = OP_EQ;
                break;

            case AST_OP_NOT_EQUAL:
                relational_op = OP_NE;
                break;

            default:
                return SEMANTIC_INTERNAL_ERROR;
            }

            return semantic_check_relational(relational_op, left_type,
                                             right_type, result_type);
        }

        ArithmeticOp arithmetic_op;

        switch (ast_op) {
        case AST_OP_ADD:
            arithmetic_op = OP_ADD;
            break;

        case AST_OP_SUBTRACT:
            arithmetic_op = OP_SUB;
            break;

        case AST_OP_MULTIPLY:
            arithmetic_op = OP_MUL;
            break;

        case AST_OP_DIVIDE:
            arithmetic_op = OP_DIV;
            break;

        default:
            return SEMANTIC_INTERNAL_ERROR;
        }

        return semantic_check_arithmetic(arithmetic_op, left_type, right_type,
                                         result_type);
    }

    case AST_CALL: {
        const char *name = expression->as.call.name;
        size_t argument_count = expression->as.call.count;

        if (name == NULL ||
            (argument_count > 0 && expression->as.call.arguments == NULL)) {
            return SEMANTIC_INTERNAL_ERROR;
        }

        DataType *argument_types = NULL;

        if (argument_count > 0) {
            if (argument_count > SIZE_MAX / sizeof *argument_types) {
                return SEMANTIC_INTERNAL_ERROR;
            }

            argument_types = malloc(argument_count * sizeof *argument_types);

            if (argument_types == NULL) {
                return SEMANTIC_INTERNAL_ERROR;
            }
        }

        SemanticResult result = SEMANTIC_OK;

        /* Nejdříve zjistí typy všech argumentů. */
        for (size_t i = 0; i < argument_count; ++i) {
            result = semantic_ast_expression_type(
                expression->as.call.arguments[i], scope, &argument_types[i]);

            if (result != SEMANTIC_OK) {
                break;
            }
        }

        /* Ověří signaturu a získá návratový typ funkce. */
        if (result == SEMANTIC_OK) {
            result = semantic_check_function_call(scope, name, argument_types,
                                                  argument_count);
        }

        if (result == SEMANTIC_OK) {
            result =
                semantic_get_function_return_type(scope, name, result_type);
        }

        free(argument_types);
        return result;
    }

    default:
        return SEMANTIC_INTERNAL_ERROR;
    }
}

/* Zkontroluje deklaraci proměnné nebo přiřazení z AST. */
static SemanticResult
semantic_ast_check_variable_statement(const AstNode *statement, Scope *scope)
{
    if (statement == NULL || scope == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    switch (statement->kind) {
    case AST_VAR_DECL: {
        if (statement->as.var_decl.name == NULL ||
            statement->as.var_decl.initializer == NULL) {
            return SEMANTIC_INTERNAL_ERROR;
        }

        DataType value_type = TYPE_UNKNOWN;

        SemanticResult result = semantic_ast_expression_type(
            statement->as.var_decl.initializer, scope, &value_type);

        if (result != SEMANTIC_OK) {
            return result;
        }

        return semantic_declare_variable(scope, statement->as.var_decl.name,
                                         statement->as.var_decl.declared_type,
                                         value_type,
                                         statement->as.var_decl.is_mutable);
    }

    case AST_ASSIGNMENT: {
        if (statement->as.assignment.name == NULL ||
            statement->as.assignment.value == NULL) {
            return SEMANTIC_INTERNAL_ERROR;
        }

        DataType value_type = TYPE_UNKNOWN;

        SemanticResult result = semantic_ast_expression_type(
            statement->as.assignment.value, scope, &value_type);

        if (result != SEMANTIC_OK) {
            return result;
        }

        return semantic_check_assignment(scope, statement->as.assignment.name,
                                         value_type);
    }

    default:
        return SEMANTIC_INTERNAL_ERROR;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav mi semantic_ast_check_block, ať správně řeší scope vnořených bloků a
 * kontroluje obě větve if i tělo while
 */

/* Projde příkazy bloku a zkontroluje je v odpovídajícím rozsahu platnosti. */
static SemanticResult semantic_ast_check_block(const AstNode *block,
                                               Scope *parent_scope,
                                               DataType function_return_type,
                                               bool create_new_scope,
                                               DataType *block_result_type)
{
    if (block == NULL || parent_scope == NULL || block->kind != AST_BLOCK) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    if (block->as.block.count > 0 && block->as.block.statements == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    if (block_result_type != NULL) {
        *block_result_type = TYPE_UNIT;
    }

    Scope *block_scope = parent_scope;

    /* Vnořené bloky mají vlastní rozsah platnosti. */
    if (create_new_scope) {
        block_scope = scope_create(parent_scope);

        if (block_scope == NULL) {
            return SEMANTIC_INTERNAL_ERROR;
        }
    }

    SemanticResult result = SEMANTIC_OK;

    for (size_t i = 0; i < block->as.block.count; ++i) {
        const AstNode *statement = block->as.block.statements[i];

        if (statement == NULL) {
            result = SEMANTIC_INTERNAL_ERROR;
            break;
        }

        if (block_result_type != NULL) {
            *block_result_type = TYPE_UNIT;
        }

        switch (statement->kind) {
        case AST_VAR_DECL:
        case AST_ASSIGNMENT:
            result =
                semantic_ast_check_variable_statement(statement, block_scope);
            break;

        case AST_IF: {
            const AstNode *condition = statement->as.if_stmt.condition;

            if (condition == NULL || statement->as.if_stmt.then_block == NULL ||
                statement->as.if_stmt.else_block == NULL) {
                result = SEMANTIC_INTERNAL_ERROR;
                break;
            }

            DataType condition_type = TYPE_UNKNOWN;

            result = semantic_ast_expression_type(condition, block_scope,
                                                  &condition_type);

            if (result != SEMANTIC_OK) {
                break;
            }

            bool is_relational =
                condition->kind == AST_BINARY &&
                (condition->as.binary.op == AST_OP_LESS ||
                 condition->as.binary.op == AST_OP_LESS_EQUAL ||
                 condition->as.binary.op == AST_OP_GREATER ||
                 condition->as.binary.op == AST_OP_GREATER_EQUAL ||
                 condition->as.binary.op == AST_OP_EQUAL ||
                 condition->as.binary.op == AST_OP_NOT_EQUAL);

            result = semantic_check_condition(condition_type, is_relational);

            if (result != SEMANTIC_OK) {
                break;
            }

            /* Ověří obě větve if a jejich výsledné typy. */
            DataType then_type = TYPE_UNKNOWN;
            DataType else_type = TYPE_UNKNOWN;

            result = semantic_ast_check_block(
                statement->as.if_stmt.then_block, block_scope,
                function_return_type, true,
                block_result_type != NULL ? &then_type : NULL);

            if (result != SEMANTIC_OK) {
                break;
            }

            result = semantic_ast_check_block(
                statement->as.if_stmt.else_block, block_scope,
                function_return_type, true,
                block_result_type != NULL ? &else_type : NULL);

            if (result != SEMANTIC_OK) {
                break;
            }

            /* Předá informaci o výsledku vnořených větví. */
            if (block_result_type != NULL) {
                if (then_type == TYPE_UNIT && else_type == TYPE_UNIT) {
                    *block_result_type = TYPE_UNIT;
                } else {
                    *block_result_type = TYPE_UNKNOWN;
                }
            }

            break;
        }

        case AST_WHILE: {
            const AstNode *condition = statement->as.while_stmt.condition;

            if (condition == NULL || statement->as.while_stmt.body == NULL) {
                result = SEMANTIC_INTERNAL_ERROR;
                break;
            }

            DataType condition_type = TYPE_UNKNOWN;

            result = semantic_ast_expression_type(condition, block_scope,
                                                  &condition_type);

            if (result != SEMANTIC_OK) {
                break;
            }

            bool is_relational =
                condition->kind == AST_BINARY &&
                (condition->as.binary.op == AST_OP_LESS ||
                 condition->as.binary.op == AST_OP_LESS_EQUAL ||
                 condition->as.binary.op == AST_OP_GREATER ||
                 condition->as.binary.op == AST_OP_GREATER_EQUAL ||
                 condition->as.binary.op == AST_OP_EQUAL ||
                 condition->as.binary.op == AST_OP_NOT_EQUAL);

            result = semantic_check_condition(condition_type, is_relational);

            if (result != SEMANTIC_OK) {
                break;
            }

            result = semantic_ast_check_block(statement->as.while_stmt.body,
                                              block_scope, function_return_type,
                                              true, NULL);

            break;
        }

        case AST_CALL:
        case AST_INT:
        case AST_DOUBLE:
        case AST_STRING:
        case AST_UNIT:
        case AST_IDENTIFIER:
        case AST_UNARY:
        case AST_BINARY: {
            DataType expression_type = TYPE_UNKNOWN;

            result = semantic_ast_expression_type(statement, block_scope,
                                                  &expression_type);

            if (result == SEMANTIC_OK && expression_type == TYPE_BOOLEAN) {
                result = SEMANTIC_TYPE_ERROR;
            }

            if (result == SEMANTIC_OK && block_result_type != NULL) {
                *block_result_type = expression_type;
            }

            break;
        }

        case AST_RETURN: {
            const AstNode *return_value = statement->as.return_stmt.value;

            if (function_return_type == TYPE_UNKNOWN) {
                result = SEMANTIC_TYPE_ERROR;
                break;
            }

            bool has_value = return_value != NULL;
            DataType value_type = TYPE_UNIT;

            if (has_value) {
                result = semantic_ast_expression_type(return_value, block_scope,
                                                      &value_type);

                if (result != SEMANTIC_OK) {
                    break;
                }
            }

            result = semantic_check_return(function_return_type, value_type,
                                           has_value);

            break;
        }

        default:
            result = SEMANTIC_INTERNAL_ERROR;
            break;
        }

        if (result != SEMANTIC_OK) {
            break;
        }
    }

    if (create_new_scope) {
        scope_free(block_scope);
    }

    return result;
}

/* Zjistí, zda AST obsahuje explicitní příkaz return. */
static bool semantic_ast_contains_return(const AstNode *node)
{
    if (node == NULL) {
        return false;
    }

    switch (node->kind) {
    case AST_RETURN:
        return true;

    case AST_BLOCK:
        if (node->as.block.count > 0 && node->as.block.statements == NULL) {
            return false;
        }

        for (size_t i = 0; i < node->as.block.count; ++i) {
            if (semantic_ast_contains_return(node->as.block.statements[i])) {
                return true;
            }
        }

        return false;

    case AST_IF:
        return semantic_ast_contains_return(node->as.if_stmt.then_block) ||
               semantic_ast_contains_return(node->as.if_stmt.else_block);

    case AST_WHILE:
        return semantic_ast_contains_return(node->as.while_stmt.body);

    default:
        return false;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav semantic_ast_guarantees_return, ať kontroluje zaručený return v obou
 * větvích if i ve vnořených blocích
 */
/* Zjistí, zda všechny možné cesty zaručeně končí příkazem return. */
static bool semantic_ast_guarantees_return(const AstNode *node)
{
    if (node == NULL) {
        return false;
    }

    switch (node->kind) {
    case AST_RETURN:
        return true;

    case AST_IF:
        if (node->as.if_stmt.then_block == NULL ||
            node->as.if_stmt.else_block == NULL) {
            return false;
        }

        return semantic_ast_guarantees_return(node->as.if_stmt.then_block) &&
               semantic_ast_guarantees_return(node->as.if_stmt.else_block);

    case AST_BLOCK:
        if (node->as.block.count > 0 && node->as.block.statements == NULL) {
            return false;
        }

        for (size_t i = 0; i < node->as.block.count; ++i) {
            if (semantic_ast_guarantees_return(node->as.block.statements[i])) {
                return true;
            }
        }

        return false;

    default:
        return false;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav mi návratové typy v semantic_ast_check_function, zohledni explicitní
 * return, poslední výraz a kompatibilitu typů
 */

/* Zkontroluje tělo funkce a kompatibilitu návratového typu. */
static SemanticResult semantic_ast_check_function(const AstNode *function,
                                                  Scope *global_scope)
{
    if (function == NULL || global_scope == NULL ||
        function->kind != AST_FUNCTION || function->as.function.name == NULL ||
        function->as.function.body == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    DataType return_type = function->as.function.return_type;

    /* Funkce s explicitním return vyžaduje návratový typ. */
    bool contains_return =
        semantic_ast_contains_return(function->as.function.body);

    if (contains_return && !function->as.function.has_explicit_return_type) {
        return SEMANTIC_TYPE_ERROR;
    }

    Scope *function_scope = scope_create(global_scope);

    if (function_scope == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    SemanticResult result = semantic_register_parameters(
        function_scope, function->as.function.params,
        function->as.function.param_count);

    if (result == SEMANTIC_OK) {
        const AstNode *body = function->as.function.body;

        if (body->kind == AST_BLOCK) {
            DataType block_type = TYPE_UNKNOWN;

            /* Tělo funkce sdílí rozsah platnosti se svými parametry. */
            result = semantic_ast_check_block(body, function_scope, return_type,
                                              false, &block_type);

            if (result == SEMANTIC_OK) {
                bool guarantees_return = semantic_ast_guarantees_return(body);

                /* Ověří poslední if u funkce s odvozovaným typem. */
                if (!function->as.function.has_explicit_return_type &&
                    body->as.block.count > 0) {

                    const AstNode *last =
                        body->as.block.statements[body->as.block.count - 1];

                    if (last != NULL && last->kind == AST_IF &&
                        block_type != TYPE_UNIT) {
                        result = SEMANTIC_TYPE_ERROR;
                    }
                }

                /* Odvodí návratový typ z posledního příkazu bloku. */
                if (result == SEMANTIC_OK &&
                    !function->as.function.has_explicit_return_type) {

                    result = semantic_set_function_return_type(
                        global_scope, function->as.function.name, block_type);

                    if (result == SEMANTIC_OK) {
                        return_type = block_type;
                    }
                }

                if (result == SEMANTIC_OK && !guarantees_return &&
                    return_type != TYPE_UNIT &&
                    !semantic_types_compatible(return_type, block_type)) {
                    result = SEMANTIC_TYPE_ERROR;
                }
            }
        } else {
            DataType body_type = TYPE_UNKNOWN;

            result =
                semantic_ast_expression_type(body, function_scope, &body_type);

            /* Odvodí návratový typ z jednoduchého výrazu. */
            if (result == SEMANTIC_OK &&
                !function->as.function.has_explicit_return_type) {

                result = semantic_set_function_return_type(
                    global_scope, function->as.function.name, body_type);

                if (result == SEMANTIC_OK) {
                    return_type = body_type;
                }
            }

            if (result == SEMANTIC_OK && return_type != TYPE_UNIT &&
                !semantic_types_compatible(return_type, body_type)) {
                result = SEMANTIC_TYPE_ERROR;
            }
        }
    }

    /* AI (ChatGPT): prompt "ok" – pokracovani kontroly syntaxe a semantiky podle IFJ26.*/

    /* Odvozeny typ vstupni funkce musi byt Unit (sekce 2 a 2.3). */
    if (result == SEMANTIC_OK && function->as.function.is_main &&
        return_type != TYPE_UNIT) {
        result = SEMANTIC_TYPE_ERROR;
    }

    scope_free(function_scope);
    return result;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * zkontroluj a oprav hledání volání funkce v AST i ve vnořených výrazech,
 * podmínkách a cyklech
 */

/* Zjistí, zda AST obsahuje volání zadané funkce. */
static bool semantic_ast_calls_function(const AstNode *node, const char *name)
{
    if (node == NULL || name == NULL) {
        return false;
    }

    switch (node->kind) {
    case AST_CALL:
        if (node->as.call.name != NULL &&
            strcmp(node->as.call.name, name) == 0) {
            return true;
        }

        for (size_t i = 0; i < node->as.call.count; ++i) {
            if (semantic_ast_calls_function(node->as.call.arguments[i], name)) {
                return true;
            }
        }

        return false;

    case AST_BLOCK:
        for (size_t i = 0; i < node->as.block.count; ++i) {
            if (semantic_ast_calls_function(node->as.block.statements[i],
                                            name)) {
                return true;
            }
        }

        return false;

    case AST_UNARY:
        return semantic_ast_calls_function(node->as.unary.operand, name);

    case AST_BINARY:
        return semantic_ast_calls_function(node->as.binary.left, name) ||
               semantic_ast_calls_function(node->as.binary.right, name);

    case AST_VAR_DECL:
        return semantic_ast_calls_function(node->as.var_decl.initializer, name);

    case AST_ASSIGNMENT:
        return semantic_ast_calls_function(node->as.assignment.value, name);

    case AST_IF:
        return semantic_ast_calls_function(node->as.if_stmt.condition, name) ||
               semantic_ast_calls_function(node->as.if_stmt.then_block, name) ||
               semantic_ast_calls_function(node->as.if_stmt.else_block, name);

    case AST_WHILE:
        return semantic_ast_calls_function(node->as.while_stmt.condition,
                                           name) ||
               semantic_ast_calls_function(node->as.while_stmt.body, name);

    case AST_RETURN:
        return semantic_ast_calls_function(node->as.return_stmt.value, name);

    default:
        return false;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav mi detekci nepřímé rekurze, použij visited, ať se stejné funkce
 * neprocházejí znovu
 */

/* Zjistí, zda cesta volání vede zpět k původní funkci. */
static bool semantic_ast_reaches_function(const AstNode *program,
                                          size_t current, size_t target,
                                          bool *visited)
{
    visited[current] = true;

    const AstNode *function = program->as.program.functions[current];

    for (size_t i = 0; i < program->as.program.count; ++i) {
        const AstNode *called = program->as.program.functions[i];

        if (!semantic_ast_calls_function(function->as.function.body,
                                         called->as.function.name)) {
            continue;
        }

        if (i == target) {
            return true;
        }

        if (!visited[i] &&
            semantic_ast_reaches_function(program, i, target, visited)) {
            return true;
        }
    }

    return false;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav kontrolu rekurze, přímá ani nepřímá rekurze nesmí projít bez
 * explicitního návratového typu
 */

/* Ověří rekurzi funkcí s odvozovaným návratovým typem. */
static SemanticResult semantic_ast_check_recursion(const AstNode *program)
{
    size_t count = program->as.program.count;

    for (size_t i = 0; i < count; ++i) {
        const AstNode *function = program->as.program.functions[i];

        if (function->as.function.has_explicit_return_type) {
            continue;
        }

        bool *visited = calloc(count, sizeof *visited);

        if (visited == NULL) {
            return SEMANTIC_INTERNAL_ERROR;
        }

        bool recursive = semantic_ast_reaches_function(program, i, i, visited);

        free(visited);

        if (recursive) {
            return SEMANTIC_TYPE_ERROR;
        }
    }

    return SEMANTIC_OK;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav odvozování návratových typů, ať nezáleží na pořadí funkcí a skončí to,
 * když už nejde odvodit další typ
 */

/* Provede sémantickou analýzu celého programu reprezentovaného AST. */
SemanticResult semantic_analyze_program(AstNode *program)
{
    if (program == NULL || program->kind != AST_PROGRAM) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    if (program->as.program.count > 0 &&
        program->as.program.functions == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    Scope *global_scope = scope_create(NULL);

    if (global_scope == NULL) {
        return SEMANTIC_INTERNAL_ERROR;
    }

    /* Nejdříve zaregistruje všechny dostupné funkce. */
    SemanticResult result = semantic_register_builtins(global_scope);

    if (result == SEMANTIC_OK) {
        result = semantic_register_ast_functions(program, global_scope);
    }

    /* Ověří rekurzi před odvozováním návratových typů. */
    if (result == SEMANTIC_OK) {
        result = semantic_ast_check_recursion(program);
    }

    /* Odvodí návratové typy nezávisle na pořadí funkcí. */
    if (result == SEMANTIC_OK) {
        size_t remaining = 0;

        for (size_t i = 0; i < program->as.program.count; ++i) {
            const AstNode *function = program->as.program.functions[i];

            if (!function->as.function.has_explicit_return_type) {
                remaining++;
            }
        }

        while (remaining > 0 && result == SEMANTIC_OK) {
            bool progress = false;

            for (size_t i = 0; i < program->as.program.count; ++i) {
                const AstNode *function = program->as.program.functions[i];

                if (function->as.function.has_explicit_return_type) {
                    continue;
                }

                AVLNode *symbol =
                    scope_search(global_scope, function->as.function.name);

                if (symbol == NULL) {
                    result = SEMANTIC_INTERNAL_ERROR;
                    break;
                }

                if (symbol->symbol.return_type != TYPE_UNKNOWN) {
                    continue;
                }

                SemanticResult check =
                    semantic_ast_check_function(function, global_scope);

                if (check == SEMANTIC_OK) {
                    remaining--;
                    progress = true;
                } else if (check != SEMANTIC_PENDING_TYPE) {
                    result = check;
                    break;
                }
            }

            if (result == SEMANTIC_OK && !progress) {
                result = SEMANTIC_TYPE_ERROR;
            }
        }
    }

    /* Potom zkontroluje funkce s explicitním typem. */
    if (result == SEMANTIC_OK) {
        for (size_t i = 0; i < program->as.program.count; ++i) {
            const AstNode *function = program->as.program.functions[i];

            if (function->as.function.has_explicit_return_type) {
                result = semantic_ast_check_function(function, global_scope);

                if (result != SEMANTIC_OK) {
                    break;
                }
            }
        }
    }

    /* Převede interní stav na veřejnou sémantickou chybu. */
    if (result == SEMANTIC_PENDING_TYPE) {
        result = SEMANTIC_TYPE_ERROR;
    }

    /* Propíše odvozené návratové typy do AST pro generátor. */
    if (result == SEMANTIC_OK) {
        for (size_t i = 0; i < program->as.program.count; ++i) {
            AstNode *function = program->as.program.functions[i];
            AVLNode *symbol =
                scope_search(global_scope, function->as.function.name);

            if (symbol == NULL || symbol->symbol.return_type == TYPE_UNKNOWN) {
                result = SEMANTIC_INTERNAL_ERROR;
                break;
            }

            if (!function->as.function.has_explicit_return_type) {
                function->as.function.return_type = symbol->symbol.return_type;
            }
        }
    }

    scope_free(global_scope);
    return result;
}
