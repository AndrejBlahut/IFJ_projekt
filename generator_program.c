/*
 * IFJ26 – generování cílového kódu z abstraktního
 * syntaktického stromu
 * Autor: Filip Jeřábek (xjerabf00)
 */
#include "generator.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Uchovává informace o proměnné v aktuální funkci. */
typedef struct {
    const char *name;
    DataType type;
    int is_mutable;
    char operand[256];
} ProgramVariable;

/* Uchovává pomocnou proměnnou pro vyhodnocení podmínky. */
typedef struct {
    const AstNode *node;
    char destination[256];
} ProgramCondition;

/* Uchovává předem deklarovanou proměnnou ve vnořeném bloku. */
typedef struct {
    const AstNode *declaration;
    char operand[256];
} ProgramPreparedVariable;

/* Uchovává předem připravené argumenty volání funkce. */
typedef struct {
    const AstNode *call;
    size_t index;
    char operand[256];
} ProgramCallArgument;

/* Uchovává pomocnou proměnnou pro sestavení řetězce. */
typedef struct {
    const AstNode *expression;
    char operand[256];
} ProgramStringTemporary;

/* Uchovává stav generování funkce a připravené pomocné operandy. */
typedef struct {
    ProgramVariable *variables;
    size_t count;
    size_t capacity;

    ProgramCondition *conditions;
    size_t condition_count;
    size_t condition_capacity;

    ProgramPreparedVariable *prepared;
    size_t prepared_count;
    size_t prepared_capacity;

    ProgramCallArgument *call_args;
    size_t call_arg_count;
    size_t call_arg_capacity;

    ProgramStringTemporary *string_temps;
    size_t string_temp_count;
    size_t string_temp_capacity;

    size_t scope_start;
    unsigned nested_depth;

    const AstNode *program;
    const AstNode *function;
} ProgramContext;

/* Vyhledá proměnnou podle názvu v aktuálním kontextu. */
static ProgramVariable *program_find(ProgramContext *context, const char *name)
{
    size_t i;

    if (context == NULL || name == NULL) {
        return NULL;
    }

    for (i = context->count; i > 0; --i) {
        if (strcmp(context->variables[i - 1].name, name) == 0) {
            return &context->variables[i - 1];
        }
    }

    return NULL;
}

/* Zvětší kapacitu seznamu proměnných podle potřeby. */
static int program_reserve_variable(ProgramContext *context)
{
    ProgramVariable *grown;
    size_t next;

    if (context->count < context->capacity) {
        return 0;
    }

    next = context->capacity == 0 ? 8 : context->capacity * 2;

    if (next < context->capacity ||
        next > SIZE_MAX / sizeof(*context->variables)) {
        return -1;
    }

    grown = realloc(context->variables, next * sizeof(*grown));

    if (grown == NULL) {
        return -1;
    }

    context->variables = grown;
    context->capacity = next;
    return 0;
}

/* Zaregistruje proměnnou a ověří duplicity v aktuálním bloku. */
static int program_register(ProgramContext *context, const char *name,
                            DataType type, int is_mutable, const char *operand,
                            size_t scope_start)
{
    size_t i;
    ProgramVariable *entry;

    if (name == NULL || operand == NULL || scope_start > context->count) {
        return -1;
    }

    for (i = scope_start; i < context->count; ++i) {
        if (strcmp(context->variables[i].name, name) == 0) {
            return -1;
        }
    }

    if (program_reserve_variable(context) != 0) {
        return -1;
    }

    entry = &context->variables[context->count++];
    entry->name = name;
    entry->type = type;
    entry->is_mutable = is_mutable;

    if (snprintf(entry->operand, sizeof(entry->operand), "%s", operand) >=
        (int)sizeof(entry->operand)) {
        --context->count;
        return -1;
    }

    return 0;
}

/* Najde předem připravený operand deklarace. */
static const char *program_prepared_operand(ProgramContext *context,
                                            const AstNode *declaration)
{
    size_t i;

    for (i = 0; i < context->prepared_count; ++i) {
        if (context->prepared[i].declaration == declaration) {
            return context->prepared[i].operand;
        }
    }

    return NULL;
}

/* Uloží operand připravený pro vnořený blok. */
static int program_store_prepared(ProgramContext *context,
                                  const AstNode *declaration,
                                  const char *operand)
{
    ProgramPreparedVariable *grown;
    size_t next;

    if (context->prepared_count == context->prepared_capacity) {
        next = context->prepared_capacity == 0 ? 8
                                               : context->prepared_capacity * 2;

        if (next < context->prepared_capacity ||
            next > SIZE_MAX / sizeof(*context->prepared)) {
            return -1;
        }

        grown = realloc(context->prepared, next * sizeof(*grown));

        if (grown == NULL) {
            return -1;
        }

        context->prepared = grown;
        context->prepared_capacity = next;
    }

    context->prepared[context->prepared_count].declaration = declaration;

    if (snprintf(context->prepared[context->prepared_count].operand,
                 sizeof(context->prepared[context->prepared_count].operand),
                 "%s", operand) >=
        (int)sizeof(context->prepared[context->prepared_count].operand)) {
        return -1;
    }

    ++context->prepared_count;
    return 0;
}

/* Vyhledá pomocnou proměnnou připravenou pro konkatenaci. */
static const char *program_string_temporary(const ProgramContext *context,
                                            const AstNode *expression)
{
    size_t i;

    for (i = 0; i < context->string_temp_count; ++i) {
        if (context->string_temps[i].expression == expression) {
            return context->string_temps[i].operand;
        }
    }

    return NULL;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav přípravu proměnných pro konkatenaci, ať se stejná proměnná nedeklaruje
 * víckrát v cyklu
 */

/* Deklaruje pomocnou proměnnou před vyhodnocováním konkatenace. */
static int program_prepare_string_temporary(Generator *generator,
                                            const AstNode *expression,
                                            ProgramContext *context)
{
    ProgramStringTemporary *grown;
    ProgramStringTemporary *entry;
    char temporary[64];
    size_t next;
    int written;

    if (program_string_temporary(context, expression) != NULL) {
        return 0;
    }

    if (context->string_temp_count == context->string_temp_capacity) {
        next = context->string_temp_capacity == 0
                   ? 8
                   : context->string_temp_capacity * 2;

        if (next < context->string_temp_capacity ||
            next > SIZE_MAX / sizeof(*context->string_temps)) {
            return -1;
        }

        grown = realloc(context->string_temps, next * sizeof(*grown));
        if (grown == NULL) {
            return -1;
        }

        context->string_temps = grown;
        context->string_temp_capacity = next;
    }

    if (generator_make_temporary(generator, temporary, sizeof(temporary)) !=
        0) {
        return -1;
    }

    entry = &context->string_temps[context->string_temp_count];
    written =
        snprintf(entry->operand, sizeof(entry->operand), "LF@%s", temporary);

    if (written < 0 || (size_t)written >= sizeof(entry->operand) ||
        generator_emit_defvar(generator, "LF", temporary) != 0) {
        return -1;
    }

    entry->expression = expression;
    ++context->string_temp_count;
    return 0;
}

/* Získá typ a operand proměnné pro generování výrazu. */
static int program_resolve(void *opaque, const char *name, DataType *type,
                           char *operand, size_t operand_size)
{
    ProgramVariable *variable = program_find((ProgramContext *)opaque, name);
    int written;

    if (variable == NULL || type == NULL || operand == NULL) {
        return -1;
    }

    written = snprintf(operand, operand_size, "%s", variable->operand);

    if (written < 0 || (size_t)written >= operand_size) {
        return -1;
    }

    *type = variable->type;
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * zkontroluj typy parametrů a návratové typy builtin funkcí podle zadání a
 * oprav je
 */

/* Vrátí signaturu podporované vestavěné funkce. */
static const AstNode *program_builtin_function(const char *name)
{
    static FunctionParam one_string[] = {{"arg0", TYPE_STRING}};
    static FunctionParam one_double[] = {{"arg0", TYPE_DOUBLE}};
    static FunctionParam one_int[] = {{"arg0", TYPE_INT}};
    static FunctionParam string_int[] = {{"arg0", TYPE_STRING},
                                         {"arg1", TYPE_INT}};
    static FunctionParam string_two_int[] = {
        {"arg0", TYPE_STRING}, {"arg1", TYPE_INT}, {"arg2", TYPE_INT}};

    static AstNode builtins[8];

    static const char *names[] = {"readLine",  "readInt", "readDouble", "toInt",
                                  "strLength", "subStr",  "ord",        "chr"};

    size_t i;

    if (name == NULL) {
        return NULL;
    }

    for (i = 0; i < 8; ++i) {
        if (strcmp(name, names[i]) != 0) {
            continue;
        }

        AstNode *fn = &builtins[i];

        fn->kind = AST_FUNCTION;
        fn->as.function.name = (char *)names[i];
        fn->as.function.params = NULL;
        fn->as.function.param_count = 0;

        switch (i) {
        case 0:
            fn->as.function.return_type = TYPE_STRING;
            break;
        case 1:
            fn->as.function.return_type = TYPE_INT;
            break;
        case 2:
            fn->as.function.return_type = TYPE_DOUBLE;
            break;
        case 3:
            fn->as.function.return_type = TYPE_INT;
            fn->as.function.params = one_double;
            fn->as.function.param_count = 1;
            break;
        case 4:
            fn->as.function.return_type = TYPE_INT;
            fn->as.function.params = one_string;
            fn->as.function.param_count = 1;
            break;
        case 5:
            fn->as.function.return_type = TYPE_STRING;
            fn->as.function.params = string_two_int;
            fn->as.function.param_count = 3;
            break;
        case 6:
            fn->as.function.return_type = TYPE_INT;
            fn->as.function.params = string_int;
            fn->as.function.param_count = 2;
            break;
        default:
            fn->as.function.return_type = TYPE_STRING;
            fn->as.function.params = one_int;
            fn->as.function.param_count = 1;
            break;
        }

        return fn;
    }

    return NULL;
}

/* Vyhledá uživatelskou nebo vestavěnou funkci. */
static const AstNode *program_lookup_function(const ProgramContext *context,
                                              const char *name)
{
    size_t i;

    if (context == NULL || context->program == NULL || name == NULL) {
        return NULL;
    }

    for (i = 0; i < context->program->as.program.count; ++i) {
        const AstNode *fn = context->program->as.program.functions[i];

        if (fn != NULL && fn->kind == AST_FUNCTION &&
            fn->as.function.name != NULL &&
            strcmp(fn->as.function.name, name) == 0) {
            return fn;
        }
    }

    return program_builtin_function(name);
}

/*
 * AI (ChatGPT) – rekonstruované prompty:
 * oprav funkci, ať správně určuje typ smíšených výrazů, zkontroluj i návratové
 * typy funkcí, konkatenaci a Unit
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * pořád to nevrací správný typ, oprav to podle výsledků testů
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav ještě určování typu při volání funkce
 */

/* Určí výsledný typ výrazu podle jeho uzlů AST. */
static int program_expression_type(const AstNode *node, ProgramContext *context,
                                   DataType *type)
{
    DataType left;
    DataType right;
    ProgramVariable *variable;

    if (node == NULL || type == NULL) {
        return -1;
    }

    switch (node->kind) {
    case AST_INT:
        *type = TYPE_INT;
        return 0;

    case AST_DOUBLE:
        *type = TYPE_DOUBLE;
        return 0;

    case AST_STRING:
        *type = TYPE_STRING;
        return 0;

    case AST_UNIT:
        *type = TYPE_UNIT;
        return 0;

    case AST_IDENTIFIER:
        variable = program_find(context, node->as.identifier);

        if (variable == NULL) {
            return -1;
        }

        *type = variable->type;
        return 0;

    /*
     * Unární minus zachovává číselný typ operandu.
     * Použít jej lze pouze pro Int a Double.
     */
    case AST_UNARY:
        if (node->as.unary.op != AST_OP_NEGATE ||
            program_expression_type(node->as.unary.operand, context, type) !=
                0) {
            return -1;
        }

        if (*type != TYPE_INT && *type != TYPE_DOUBLE) {
            return -1;
        }

        return 0;

    case AST_CALL: {
        if (node->as.call.name != NULL &&
            strcmp(node->as.call.name, "print") == 0) {
            *type = TYPE_UNIT;
            return 0;
        }
        if (node->as.call.name != NULL &&
            strcmp(node->as.call.name, "toStr") == 0) {
            *type = TYPE_STRING;
            return 0;
        }
        const AstNode *fn =
            program_lookup_function(context, node->as.call.name);

        if (fn == NULL || fn->as.function.return_type == TYPE_UNKNOWN) {
            return -1;
        }

        *type = fn->as.function.return_type;
        return 0;
    }

    case AST_BINARY:
        if (node->as.binary.op != AST_OP_ADD &&
            node->as.binary.op != AST_OP_SUBTRACT &&
            node->as.binary.op != AST_OP_MULTIPLY &&
            node->as.binary.op != AST_OP_DIVIDE) {
            return -1;
        }

        if (program_expression_type(node->as.binary.left, context, &left) !=
                0 ||
            program_expression_type(node->as.binary.right, context, &right) !=
                0) {
            return -1;
        }

        /* Spojování dvou řetězců operátorem +. */
        if (node->as.binary.op == AST_OP_ADD && left == TYPE_STRING &&
            right == TYPE_STRING) {
            *type = TYPE_STRING;
            return 0;
        }

        /* Ostatní aritmetické operace vyžadují čísla. */
        if ((left != TYPE_INT && left != TYPE_DOUBLE) ||
            (right != TYPE_INT && right != TYPE_DOUBLE)) {
            return -1;
        }

        *type = left == TYPE_DOUBLE || right == TYPE_DOUBLE ? TYPE_DOUBLE
                                                            : TYPE_INT;
        return 0;

    default:
        return -1;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav funkci podle testů, musí správně předávat typ argumentu a operand v
 * IFJcode26
 */

/* Převede jednoduchý argument volání na operand IFJcode26. */
static int program_argument_operand(const AstNode *node,
                                    ProgramContext *context, char *operand,
                                    size_t size, DataType *type)
{
    int n;
    size_t i;
    size_t pos;

    if (node == NULL || operand == NULL || size == 0 || type == NULL) {
        return -1;
    }

    if (node->kind == AST_IDENTIFIER) {
        return program_resolve(context, node->as.identifier, type, operand,
                               size);
    }

    if (node->kind == AST_INT) {
        *type = TYPE_INT;

        n = snprintf(operand, size, "int@%" PRId64, node->as.int_literal);

        return n >= 0 && (size_t)n < size ? 0 : -1;
    }

    if (node->kind == AST_UNIT) {
        *type = TYPE_UNIT;

        n = snprintf(operand, size, "string@()");

        return n >= 0 && (size_t)n < size ? 0 : -1;
    }

    if (node->kind == AST_DOUBLE) {
        *type = TYPE_DOUBLE;

        n = snprintf(operand, size, "float@%a", node->as.double_literal);

        return n >= 0 && (size_t)n < size ? 0 : -1;
    }

    if (node->kind != AST_STRING ||
        (node->as.string_literal.length > 0 &&
         node->as.string_literal.data == NULL) ||
        size < 8) {
        return -1;
    }

    *type = TYPE_STRING;
    memcpy(operand, "string@", 7);
    pos = 7;

    for (i = 0; i < node->as.string_literal.length; ++i) {
        unsigned char c = (unsigned char)node->as.string_literal.data[i];

        if (c > 127) {
            return -1;
        }

        if (c <= 32 || c == '#' || c == '\\') {
            if (size - pos <= 4) {
                return -1;
            }

            operand[pos++] = '\\';
            operand[pos++] = (char)('0' + c / 100);
            operand[pos++] = (char)('0' + c / 10 % 10);
            operand[pos++] = (char)('0' + c % 10);
        } else {
            if (size - pos <= 1) {
                return -1;
            }

            operand[pos++] = (char)c;
        }
    }

    operand[pos] = '\0';
    return 0;
}

/* Vyhledá předem připravený argument konkrétního volání. */
static const char *program_call_arg(const ProgramContext *ctx,
                                    const AstNode *call, size_t index)
{
    size_t j;

    for (j = 0; j < ctx->call_arg_count; ++j) {
        if (ctx->call_args[j].call == call &&
            ctx->call_args[j].index == index) {
            return ctx->call_args[j].operand;
        }
    }

    return NULL;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav přípravu argumentů funkce, pomocné proměnné deklaruj před jejich
 * vyhodnocením
 */

/* Připraví argumenty vnořených volání před vytvořením rámce. */
static int program_prepare_expr_call(Generator *generator, const AstNode *value,
                                     ProgramContext *ctx)
{
    GeneratorTypeResolver resolver = {program_resolve, ctx};

    size_t i;
    int complex = 0;

    if (value == NULL || value->kind != AST_CALL) {
        return 0;
    }

    if (value->as.call.count > 0 && value->as.call.arguments == NULL) {
        return -1;
    }

    for (i = 0; i < value->as.call.count; ++i) {
        const AstNode *arg = value->as.call.arguments[i];

        if (arg == NULL) {
            return -1;
        }

        if (arg->kind == AST_CALL || arg->kind == AST_BINARY) {
            complex = 1;
        }
    }

    if (!complex) {
        return 0;
    }

    for (i = 0; i < value->as.call.count; ++i) {
        const AstNode *arg = value->as.call.arguments[i];

        if (arg->kind == AST_CALL &&
            program_prepare_expr_call(generator, arg, ctx) != 0) {
            return -1;
        }

        if (arg->kind == AST_BINARY &&
            generator_prepare_ast_numeric_expr_with_resolver(generator, arg,
                                                             &resolver) != 0) {
            return -1;
        }
    }

    for (i = 0; i < value->as.call.count; ++i) {
        ProgramCallArgument *grown;
        ProgramCallArgument *slot;
        size_t next;
        char temp[64];

        if (ctx->call_arg_count == ctx->call_arg_capacity) {
            next = ctx->call_arg_capacity == 0 ? 8 : ctx->call_arg_capacity * 2;

            if (next < ctx->call_arg_capacity ||
                next > SIZE_MAX / sizeof(*ctx->call_args)) {
                return -1;
            }

            grown = realloc(ctx->call_args, next * sizeof(*grown));

            if (grown == NULL) {
                return -1;
            }

            ctx->call_args = grown;
            ctx->call_arg_capacity = next;
        }

        if (generator_make_temporary(generator, temp, sizeof(temp)) != 0 ||
            generator_emit_defvar(generator, "LF", temp) != 0) {
            return -1;
        }

        slot = &ctx->call_args[ctx->call_arg_count];
        slot->call = value;
        slot->index = i;

        if (snprintf(slot->operand, sizeof(slot->operand), "LF@%s", temp) >=
            (int)sizeof(slot->operand)) {
            return -1;
        }

        ++ctx->call_arg_count;
    }

    return 0;
}

/* Vygeneruje hodnotu výrazu do cílové proměnné. */
static int program_emit_value(Generator *generator, const AstNode *value,
                              const char *destination, DataType target_type,
                              ProgramContext *context);

/* Vygeneruje předání argumentů a volání funkce. */
static int program_emit_call(Generator *generator, const AstNode *call,
                             const char *destination, ProgramContext *context)
{
    const AstNode *fn;
    size_t i;
    char label[256];
    int n;

    if (call == NULL || call->kind != AST_CALL ||
        (call->as.call.count != 0 && call->as.call.arguments == NULL)) {
        return -1;
    }

    /*
     * AI (ChatGPT) – rekonstruovaný prompt:
     * oprav toStr, ať používá správnou konverzi podle typu argumentu
     */

    /* Vestavěná funkce toStr(value: Any): String. */
    if (call->as.call.name != NULL &&
        strcmp(call->as.call.name, "toStr") == 0) {

        char operand[256];
        DataType type;

        if (destination == NULL || call->as.call.count != 1 ||
            call->as.call.arguments == NULL ||
            program_argument_operand(call->as.call.arguments[0], context,
                                     operand, sizeof(operand), &type) != 0) {
            return -1;
        }

        switch (type) {
        case TYPE_INT:
            return generator_emit_int2str(generator, destination, operand);

        case TYPE_DOUBLE:
            return generator_emit_float2str(generator, destination, operand);

        case TYPE_STRING:
            return generator_emit_move(generator, destination, operand);

        case TYPE_UNIT:
            return generator_emit_move(generator, destination, "string@()");

        default:
            return -1;
        }
    }

    /*
     * AI (ChatGPT) – rekonstruovaný prompt:
     * oprav funkci podle testů výpisu různých typů, hlavně Unit
     */

    if (call->as.call.name != NULL &&
        strcmp(call->as.call.name, "print") == 0) {
        char operand[256];
        DataType type;

        if (destination != NULL || call->as.call.count != 1 ||
            call->as.call.arguments == NULL ||
            program_expression_type(call->as.call.arguments[0], context,
                                    &type) != 0) {
            return -1;
        }

        /*
         * Hodnota Unit se vypisuje jako ().
         */
        if (type == TYPE_UNIT) {
            return generator_emit_write(generator, "string@()");
        }

        if ((type != TYPE_INT && type != TYPE_DOUBLE && type != TYPE_STRING) ||
            program_argument_operand(call->as.call.arguments[0], context,
                                     operand, sizeof(operand), &type) != 0) {
            return -1;
        }

        return generator_emit_write(generator, operand);
    }

    fn = program_lookup_function(context, call->as.call.name);

    if (fn == NULL || fn->as.function.param_count != call->as.call.count ||
        (fn->as.function.param_count > 0 && fn->as.function.params == NULL)) {
        return -1;
    }

    if ((fn->as.function.return_type == TYPE_UNIT) != (destination == NULL)) {
        return -1;
    }

    /*
     * Složené argumenty nejdříve vyhodnotíme do LF.
     * Vnořené CREATEFRAME tak nepřepíše vnější TF.
     */
    if (call->as.call.count > 0 && program_call_arg(context, call, 0) != NULL) {

        for (i = 0; i < call->as.call.count; ++i) {
            const AstNode *arg = call->as.call.arguments[i];
            const char *stage = program_call_arg(context, call, i);

            DataType arg_type;
            DataType param_type = fn->as.function.params[i].type;

            if (stage == NULL ||
                program_expression_type(arg, context, &arg_type) != 0 ||
                (param_type != arg_type &&
                 !(param_type == TYPE_DOUBLE && arg_type == TYPE_INT)) ||
                program_emit_value(generator, arg, stage, param_type,
                                   context) != 0) {
                return -1;
            }
        }

        if (generator_emit_createframe(generator) != 0) {
            return -1;
        }

        for (i = 0; i < call->as.call.count; ++i) {
            const char *name = fn->as.function.params[i].name;

            const char *stage = program_call_arg(context, call, i);

            char target[256];
            int written;

            if (name == NULL || stage == NULL) {
                return -1;
            }

            written = snprintf(target, sizeof(target), "TF@%s", name);

            if (written < 0 || (size_t)written >= sizeof(target) ||
                generator_emit_defvar(generator, "TF", name) != 0 ||
                generator_emit_move(generator, target, stage) != 0) {
                return -1;
            }
        }

        n = snprintf(label, sizeof(label), "%s%s",
                     program_builtin_function(fn->as.function.name) != NULL
                         ? "%builtin_"
                         : "%",
                     fn->as.function.name);

        if (n < 0 || (size_t)n >= sizeof(label) ||
            generator_emit_call(generator, label) != 0) {
            return -1;
        }

        return destination == NULL
                   ? 0
                   : generator_emit_pops(generator, destination);
    }

    if (generator_emit_createframe(generator) != 0) {
        return -1;
    }

    for (i = 0; i < call->as.call.count; ++i) {
        char operand[256];
        char target[256];
        DataType arg_type;
        DataType param_type = fn->as.function.params[i].type;

        const char *param_name = fn->as.function.params[i].name;

        if (param_name == NULL ||
            program_argument_operand(call->as.call.arguments[i], context,
                                     operand, sizeof(operand),
                                     &arg_type) != 0 ||
            (arg_type != param_type &&
             !(param_type == TYPE_DOUBLE && arg_type == TYPE_INT))) {
            return -1;
        }

        n = snprintf(target, sizeof(target), "TF@%s", param_name);

        if (n < 0 || (size_t)n >= sizeof(target) ||
            generator_emit_defvar(generator, "TF", param_name) != 0 ||
            generator_emit_move(generator, target, operand) != 0) {
            return -1;
        }

        /*
         * AI (ChatGPT) – rekonstruovaný prompt:
         * oprav předávání argumentu typu Int do parametru Double
         */
        if (param_type == TYPE_DOUBLE && arg_type == TYPE_INT &&
            generator_emit_int2float(generator, target, target) != 0) {
            return -1;
        }
    }

    n = snprintf(label, sizeof(label), "%s%s",
                 program_builtin_function(fn->as.function.name) != NULL
                     ? "%builtin_"
                     : "%",
                 fn->as.function.name);

    if (n < 0 || (size_t)n >= sizeof(label) ||
        generator_emit_call(generator, label) != 0) {
        return -1;
    }

    if (destination != NULL) {
        return generator_emit_pops(generator, destination);
    }

    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav konkatenaci, aby prošly i testy vnořených výrazů a výrazů se závorkami
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav tu funkci podle dalších testů konkatenace
 */

/*
 * Rekurzivně projde konkatenaci řetězců zleva doprava.
 *
 * První term uloží do cílové proměnné.
 * Každý další term připojí instrukcí CONCAT.
 *
 * Díky tomu fungují i závorkované výrazy:
 * "A" + ("B" + "C")
 * ("A" + "B") + ("C" + "D")
 */
static int program_emit_string_concat(Generator *generator,
                                      const AstNode *value,
                                      const char *destination,
                                      ProgramContext *context, int *initialized)
{
    char operand[256];
    DataType type;

    if (value == NULL || destination == NULL || initialized == NULL) {
        return -1;
    }

    /*
     * Vnořená konkatenace: nejprve levý,
     * potom pravý podvýraz.
     */
    if (value->kind == AST_BINARY) {
        if (value->as.binary.op != AST_OP_ADD) {
            return -1;
        }

        if (program_emit_string_concat(generator, value->as.binary.left,
                                       destination, context,
                                       initialized) != 0) {
            return -1;
        }

        return program_emit_string_concat(generator, value->as.binary.right,
                                          destination, context, initialized);
    }

    /*
     * List AST je jednoduchý řetězcový term.
     */
    if (program_argument_operand(value, context, operand, sizeof(operand),
                                 &type) != 0 ||
        type != TYPE_STRING) {
        return -1;
    }

    /*
     * První term inicializuje výslednou proměnnou.
     */
    if (!*initialized) {
        *initialized = 1;

        return generator_emit_move(generator, destination, operand);
    }

    /*
     * Další term připojíme ke stávajícímu výsledku.
     */
    return generator_emit_concat(generator, destination, destination, operand);
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav generování hodnoty podle cílového typu, zkontroluj převod Int na
 * Double a výsledky volání funkcí
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * test pořád neprochází, oprav převod výsledku z Int na Double
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav ještě zpracování návratové hodnoty funkce podle jejího typu
 */

/* Vygeneruje hodnotu výrazu do cílové proměnné. */
static int program_emit_value(Generator *generator, const AstNode *value,
                              const char *destination, DataType target_type,
                              ProgramContext *context)
{
    DataType value_type;
    GeneratorTypeResolver resolver = {program_resolve, context};
    char source[256];

    if (program_expression_type(value, context, &value_type) != 0 ||
        (target_type != value_type &&
         !(target_type == TYPE_DOUBLE && value_type == TYPE_INT))) {
        return -1;
    }

    if (value->kind == AST_UNIT) {
        return generator_emit_move(generator, destination, "string@()");
    }

    /*
     * Konkatenace řetězců s libovolným závorkováním.
     */
    if (value->kind == AST_BINARY && value->as.binary.op == AST_OP_ADD &&
        value_type == TYPE_STRING) {

        const char *temporary;
        int initialized = 0;

        if (context->nested_depth == 0 &&
            program_prepare_string_temporary(generator, value, context) != 0) {
            return -1;
        }

        temporary = program_string_temporary(context, value);
        if (temporary == NULL ||
            program_emit_string_concat(generator, value, temporary, context,
                                       &initialized) != 0) {
            return -1;
        }

        return generator_emit_move(generator, destination, temporary);
    }

    if (value->kind == AST_CALL) {
        /* AI (ChatGPT): prompt "ok", context: Unit side effects and function calls. */
        if (value_type == TYPE_UNIT) {
            if (program_emit_call(generator, value, NULL, context) != 0) {
                return -1;
            }
            return generator_emit_move(generator, destination, "string@()");
        }
        if (program_emit_call(generator, value, destination, context) != 0) {
            return -1;
        }

        if (target_type == TYPE_DOUBLE && value_type == TYPE_INT) {
            return generator_emit_int2float(generator, destination,
                                            destination);
        }

        return 0;
    }

    if (value->kind == AST_BINARY || value->kind == AST_UNARY ||
        value->kind == AST_INT || value->kind == AST_DOUBLE ||
        (value->kind == AST_IDENTIFIER && value_type != TYPE_STRING)) {

        /*
         * Ve vnořeném bloku už byly pomocné proměnné
         * deklarovány před začátkem cyklu.
         */
        if (context->nested_depth == 0 &&
            generator_prepare_ast_numeric_expr_with_resolver(generator, value,
                                                             &resolver) != 0) {
            return -1;
        }

        if (generator_emit_ast_numeric_expr_with_resolver(
                generator, value, destination, &resolver) != 0) {
            return -1;
        }

        if (target_type == TYPE_DOUBLE && value_type == TYPE_INT) {
            return generator_emit_int2float(generator, destination,
                                            destination);
        }

        return 0;
    }

    if (value->kind == AST_IDENTIFIER) {
        if (program_resolve(context, value->as.identifier, &value_type, source,
                            sizeof(source)) != 0) {
            return -1;
        }

        return generator_emit_move(generator, destination, source);
    }

    if (value->kind == AST_STRING) {
        AstNode assignment = {0};
        const char *prefix = "LF@";

        if (strncmp(destination, prefix, strlen(prefix)) != 0) {
            return -1;
        }

        assignment.kind = AST_ASSIGNMENT;
        assignment.as.assignment.name = (char *)(destination + strlen(prefix));
        assignment.as.assignment.value = (AstNode *)value;

        return generator_emit_ast_assignment(generator, &assignment);
    }

    return -1;
}

/* Připraví pomocné proměnné pro řídicí konstrukce a návraty. */
static int program_prepare_control(Generator *generator,
                                   const AstNode *statement,
                                   ProgramContext *context);

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav deklarace ve vnořených blocích podle testů, DEFVAR se nesmí opakovat v
 * cyklu a musí sedět scope
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav to, ať se pomocné proměnné nedeklarují při každém průchodu cyklem
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav funkci podle výsledků testů vnořených bloků
 */

/* Připraví deklarace a výrazy před vstupem do vnořeného bloku. */
static int program_prepare_block(Generator *generator, const AstNode *block,
                                 ProgramContext *context)
{
    size_t mark = context->count;
    size_t i;
    int result = -1;

    GeneratorTypeResolver resolver = {program_resolve, context};

    if (block == NULL || block->kind != AST_BLOCK ||
        (block->as.block.count > 0 && block->as.block.statements == NULL)) {
        return -1;
    }

    for (i = 0; i < block->as.block.count; ++i) {
        const AstNode *statement = block->as.block.statements[i];

        if (statement == NULL) {
            goto done;
        }

        if (statement->kind == AST_VAR_DECL) {
            const char *name = statement->as.var_decl.name;

            const AstNode *value = statement->as.var_decl.initializer;

            DataType actual;
            DataType type;
            char temp[64];
            char operand[256];

            if (name == NULL ||
                program_expression_type(value, context, &actual) != 0) {
                goto done;
            }

            type = statement->as.var_decl.declared_type;

            if (type == TYPE_UNKNOWN) {
                type = actual;
            }

            if (type != actual &&
                !(type == TYPE_DOUBLE && actual == TYPE_INT)) {
                goto done;
            }

            if (generator_make_temporary(generator, temp, sizeof(temp)) != 0 ||
                snprintf(operand, sizeof(operand), "LF@%s", temp) >=
                    (int)sizeof(operand) ||
                program_register(context, name, type,
                                 statement->as.var_decl.is_mutable, operand,
                                 mark) != 0 ||
                generator_emit_defvar(generator, "LF", temp) != 0 ||
                program_store_prepared(context, statement, operand) != 0) {
                goto done;
            }

            if (value->kind == AST_CALL &&
                program_prepare_expr_call(generator, value, context) != 0) {
                goto done;
            }

            /*
             * Pomocné proměnné numerického generátoru
             * připravujeme pouze pro číselné výrazy.
             * Konkatenace String používá CONCAT.
             */
            if (value->kind == AST_BINARY && actual == TYPE_STRING) {
                if (program_prepare_string_temporary(generator, value,
                                                     context) != 0) {
                    goto done;
                }
            } else if ((value->kind == AST_BINARY ||
                        value->kind == AST_UNARY) &&
                       generator_prepare_ast_numeric_expr_with_resolver(
                           generator, value, &resolver) != 0) {
                goto done;
            }
        } else if (program_prepare_control(generator, statement, context) !=
                   0) {
            goto done;
        }
    }

    result = 0;

done:
    context->count = mark;
    return result;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav přípravu pomocných proměnných pro přiřazení, podmínky a return podle
 * výsledného typu
 */

/* Připraví pomocné proměnné pro řídicí konstrukce a návraty. */
static int program_prepare_control(Generator *generator,
                                   const AstNode *statement,
                                   ProgramContext *context)
{
    const AstNode *condition;
    const AstNode *blocks[2];

    GeneratorTypeResolver resolver = {program_resolve, context};

    ProgramCondition *slot;
    ProgramCondition *grown;
    char temporary[64];
    size_t i;
    DataType source_type;
    ProgramVariable *variable;

    if (statement == NULL) {
        return -1;
    }

    if (statement->kind == AST_ASSIGNMENT) {
        variable = program_find(context, statement->as.assignment.name);

        if (variable == NULL || !variable->is_mutable ||
            program_expression_type(statement->as.assignment.value, context,
                                    &source_type) != 0 ||
            (variable->type != source_type &&
             !(variable->type == TYPE_DOUBLE && source_type == TYPE_INT))) {
            return -1;
        }

        if (statement->as.assignment.value->kind == AST_CALL) {
            return program_prepare_expr_call(
                generator, statement->as.assignment.value, context);
        }

        /*
         * Numerický generátor používáme pouze pro
         * číselné výrazy. Konkatenaci řetězců
         * zpracovává samostatně program_emit_value().
         */
        if (statement->as.assignment.value->kind == AST_BINARY &&
            source_type == TYPE_STRING) {
            return program_prepare_string_temporary(
                generator, statement->as.assignment.value, context);
        }
        if (statement->as.assignment.value->kind == AST_BINARY ||
            statement->as.assignment.value->kind == AST_UNARY) {
            return generator_prepare_ast_numeric_expr_with_resolver(
                generator, statement->as.assignment.value, &resolver);
        }

        return 0;
    }

    if (statement->kind == AST_CALL) {
        return program_prepare_expr_call(generator, statement, context);
    }

    if (statement->kind == AST_RETURN) {
        const AstNode *value = statement->as.return_stmt.value;

        DataType result_type;
        char temp[64];
        char operand[256];

        if (value == NULL) {
            return 0;
        }

        /* AI (ChatGPT), doloženo dřívějším patchem ifj_semantic_runtime.patch.
         * Rekonstrukce zadání (původní prompt nedoložen): Připrav návrat
         * Int z funkce Double včetně potřebné dočasné proměnné. */
        DataType target_type = context->function->as.function.return_type;

        if (program_expression_type(value, context, &result_type) != 0 ||
            (target_type != TYPE_UNIT && result_type != target_type &&
             !(target_type == TYPE_DOUBLE && result_type == TYPE_INT))) {
            return -1;
        }

        if (value->kind != AST_BINARY && value->kind != AST_UNARY &&
            value->kind != AST_CALL &&
            !(target_type == TYPE_DOUBLE && result_type == TYPE_INT)) {
            return 0;
        }

        if (result_type == TYPE_UNIT) {
            return value->kind == AST_CALL
                       ? program_prepare_expr_call(generator, value, context)
                       : 0;
        }

        if (generator_make_temporary(generator, temp, sizeof(temp)) != 0 ||
            snprintf(operand, sizeof(operand), "LF@%s", temp) >=
                (int)sizeof(operand) ||
            generator_emit_defvar(generator, "LF", temp) != 0 ||
            program_store_prepared(context, statement, operand) != 0) {
            return -1;
        }

        if (value->kind == AST_CALL) {
            return program_prepare_expr_call(generator, value, context);
        }

        if (value->kind == AST_BINARY && result_type == TYPE_STRING) {
            return program_prepare_string_temporary(generator, value, context);
        }
        if (value->kind == AST_BINARY || value->kind == AST_UNARY) {
            return generator_prepare_ast_numeric_expr_with_resolver(
                generator, value, &resolver);
        }

        return 0;
    }

    /* Připraví místo pro samostatný výraz také uvnitř cyklu. */
    if (statement->kind == AST_BINARY || statement->kind == AST_UNARY) {
        DataType result_type;
        char temp[64];
        char operand[256];

        if (program_expression_type(statement, context, &result_type) != 0 ||
            generator_make_temporary(generator, temp, sizeof(temp)) != 0 ||
            snprintf(operand, sizeof(operand), "LF@%s", temp) >=
                (int)sizeof(operand) ||
            generator_emit_defvar(generator, "LF", temp) != 0 ||
            program_store_prepared(context, statement, operand) != 0) {
            return -1;
        }

        if (statement->kind == AST_BINARY && result_type == TYPE_STRING) {
            return program_prepare_string_temporary(generator, statement,
                                                    context);
        }

        return generator_prepare_ast_numeric_expr_with_resolver(
            generator, statement, &resolver);
    }

    if (statement->kind == AST_UNIT || statement->kind == AST_INT ||
        statement->kind == AST_DOUBLE || statement->kind == AST_STRING ||
        statement->kind == AST_IDENTIFIER) {
        return 0;
    }

    if (statement->kind != AST_IF && statement->kind != AST_WHILE) {
        return -1;
    }

    condition = statement->kind == AST_IF ? statement->as.if_stmt.condition
                                          : statement->as.while_stmt.condition;

    /* AI: prompt: jo pokračujme (kontrola relačních operátorů dle sekce 3 IFJ26). */
    DataType comparison_type;
    if (condition == NULL || condition->kind != AST_BINARY ||
        program_expression_type(condition->as.binary.left, context,
                                &comparison_type) != 0) {
        return -1;
    }
    if (comparison_type == TYPE_STRING || comparison_type == TYPE_UNIT) {
        const AstNode *operands[2] = {condition->as.binary.left,
                                      condition->as.binary.right};
        for (size_t j = 0; j < 2; ++j) {
            if (operands[j]->kind == AST_BINARY &&
                program_prepare_string_temporary(generator, operands[j],
                                                 context) != 0) {
                return -1;
            }
        }
    } else if (generator_prepare_ast_comparison_with_resolver(
                   generator, condition, &resolver) != 0) {
        return -1;
    }

    if (generator_make_temporary(generator, temporary, sizeof(temporary)) !=
            0 ||
        generator_emit_defvar(generator, "LF", temporary) != 0) {
        return -1;
    }

    if (context->condition_count == context->condition_capacity) {
        size_t next = context->condition_capacity == 0
                          ? 4
                          : context->condition_capacity * 2;

        if (next < context->condition_capacity ||
            next > SIZE_MAX / sizeof(*context->conditions)) {
            return -1;
        }

        grown = realloc(context->conditions, next * sizeof(*grown));

        if (grown == NULL) {
            return -1;
        }

        context->conditions = grown;
        context->condition_capacity = next;
    }

    slot = &context->conditions[context->condition_count++];

    slot->node = statement;

    if (snprintf(slot->destination, sizeof(slot->destination), "LF@%s",
                 temporary) >= (int)sizeof(slot->destination)) {
        return -1;
    }

    blocks[0] = statement->kind == AST_IF ? statement->as.if_stmt.then_block
                                          : statement->as.while_stmt.body;

    blocks[1] =
        statement->kind == AST_IF ? statement->as.if_stmt.else_block : NULL;

    for (i = 0; i < 2; ++i) {
        if (blocks[i] == NULL) {
            if (i == 0) {
                return -1;
            }

            continue;
        }

        if (program_prepare_block(generator, blocks[i], context) != 0) {
            return -1;
        }
    }

    return 0;
}

/* Vyhledá pomocnou proměnnou pro výsledek podmínky. */
static const char *program_condition_destination(ProgramContext *context,
                                                 const AstNode *statement)
{
    size_t i;

    for (i = 0; i < context->condition_count; ++i) {
        if (context->conditions[i].node == statement) {
            return context->conditions[i].destination;
        }
    }

    return NULL;
}

/* Vygeneruje příkaz v aktuálním rozsahu platnosti. */
static int program_emit_statement(Generator *generator,
                                  const AstNode *statement,
                                  ProgramContext *context, int nested);

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav vnořené bloky, ať se po opuštění bloku obnoví původní scope
 */

/* Vygeneruje příkazy bloku a obnoví původní rozsah platnosti. */
static int program_emit_block(Generator *generator, const AstNode *block,
                              ProgramContext *context)
{
    size_t i;
    size_t mark = context->count;
    size_t outer_scope = context->scope_start;
    int result = -1;

    if (block == NULL || block->kind != AST_BLOCK ||
        (block->as.block.count > 0 && block->as.block.statements == NULL)) {
        return -1;
    }

    context->scope_start = mark;
    ++context->nested_depth;

    for (i = 0; i < block->as.block.count; ++i) {
        if (program_emit_statement(generator, block->as.block.statements[i],
                                   context, 1) != 0) {
            goto done;
        }
    }

    result = 0;

done:
    --context->nested_depth;
    context->count = mark;
    context->scope_start = outer_scope;
    return result;
}

/* AI: prompt: jo pokračujme (kontrola relačních operátorů dle sekce 3 IFJ26). */
static int program_emit_comparison_value(Generator *generator,
                                         const AstNode *condition,
                                         const char *destination,
                                         ProgramContext *context)
{
    const AstNode *nodes[2] = {condition->as.binary.left,
                               condition->as.binary.right};
    DataType type;
    char operands[2][256];
    const char *values[2];
    GeneratorTypeResolver resolver = {program_resolve, context};

    if (program_expression_type(nodes[0], context, &type) != 0) {
        return -1;
    }
    if (type != TYPE_STRING && type != TYPE_UNIT) {
        return generator_emit_ast_comparison_with_resolver(
            generator, condition, destination, &resolver);
    }
    for (size_t i = 0; i < 2; ++i) {
        if (nodes[i]->kind == AST_BINARY) {
            int initialized = 0;
            values[i] = program_string_temporary(context, nodes[i]);
            if (values[i] == NULL ||
                program_emit_string_concat(generator, nodes[i], values[i],
                                           context, &initialized) != 0) {
                return -1;
            }
        } else {
            if (program_argument_operand(nodes[i], context, operands[i],
                                         sizeof(operands[i]), &type) != 0) {
                return -1;
            }
            values[i] = operands[i];
        }
    }
    return generator_emit_comparison(generator, condition->as.binary.op,
                                     destination, values[0], values[1]);
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav podmínky a cykly podle testů, zkontroluj labely, skoky a vyhodnocování
 * podmínky while
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav funkci, aby prošel ten test cyklu while
 */

/* Vygeneruje podmínku if nebo cyklus while. */
static int program_emit_control(Generator *generator, const AstNode *statement,
                                ProgramContext *context)
{
    const AstNode *condition = statement->kind == AST_IF
                                   ? statement->as.if_stmt.condition
                                   : statement->as.while_stmt.condition;

    const char *destination = program_condition_destination(context, statement);

    char start[64];
    char end[64];

    if (destination == NULL) {
        return -1;
    }

    if (statement->kind == AST_IF) {
        if (program_emit_comparison_value(generator, condition, destination,
                                          context) != 0 ||
            generator_emit_if_begin(generator, destination, start,
                                    sizeof(start), end, sizeof(end)) != 0 ||
            program_emit_block(generator, statement->as.if_stmt.then_block,
                               context) != 0) {
            return -1;
        }

        if (statement->as.if_stmt.else_block != NULL) {
            if (generator_emit_if_else(generator, start, end) != 0 ||
                program_emit_block(generator, statement->as.if_stmt.else_block,
                                   context) != 0 ||
                generator_emit_if_end(generator, end) != 0) {
                return -1;
            }
        } else if (generator_emit_label(generator, start) != 0) {
            return -1;
        }

        return 0;
    }

    if (generator_emit_while_begin(generator, start, sizeof(start), end,
                                   sizeof(end)) != 0 ||
        program_emit_comparison_value(generator, condition, destination,
                                      context) != 0 ||
        generator_emit_while_condition(generator, destination, end) != 0 ||
        program_emit_block(generator, statement->as.while_stmt.body, context) !=
            0 ||
        generator_emit_while_end(generator, start, end) != 0) {
        return -1;
    }

    return 0;
}

/*
 * AI (ChatGPT) – rekonstrukce zadání:
 * Oprav vyhodnocování výrazů, jejichž výsledek
 * se nepoužije. Zachovej vedlejší účinky
 * volaných funkcí, zejména u návratů Unit.
 */

/* Vyhodnotí výraz, jehož výsledná hodnota se nepoužije. */
static int program_emit_discarded_value(Generator *generator,
                                        const AstNode *value,
                                        ProgramContext *context, int nested,
                                        const AstNode *owner)
{
    DataType type;
    const char *prepared;
    char operand[256];
    char temporary[64];

    if (value == NULL || program_expression_type(value, context, &type) != 0) {
        return -1;
    }

    if (value->kind == AST_CALL && type == TYPE_UNIT) {
        if (!nested &&
            program_prepare_expr_call(generator, value, context) != 0) {
            return -1;
        }
        return program_emit_call(generator, value, NULL, context);
    }

    if (value->kind != AST_BINARY && value->kind != AST_UNARY &&
        value->kind != AST_CALL) {
        return 0;
    }

    prepared = nested ? program_prepared_operand(context, owner) : NULL;
    if (nested) {
        if (prepared == NULL || snprintf(operand, sizeof(operand), "%s",
                                         prepared) >= (int)sizeof(operand)) {
            return -1;
        }
    } else if (generator_make_temporary(generator, temporary,
                                        sizeof(temporary)) != 0 ||
               generator_emit_defvar(generator, "LF", temporary) != 0 ||
               snprintf(operand, sizeof(operand), "LF@%s", temporary) >=
                   (int)sizeof(operand)) {
        return -1;
    }

    if (!nested && value->kind == AST_CALL &&
        program_prepare_expr_call(generator, value, context) != 0) {
        return -1;
    }

    return program_emit_value(generator, value, operand, type, context);
}

/* Vygeneruje deklaraci, přiřazení, volání nebo návrat. */
static int program_emit_statement(Generator *generator,
                                  const AstNode *statement,
                                  ProgramContext *context, int nested)
{
    const AstNode *value;
    ProgramVariable *variable;
    DataType type;
    char destination[256];
    int written;

    if (statement == NULL) {
        return -1;
    }

    if (statement->kind == AST_IF || statement->kind == AST_WHILE) {
        if (!nested &&
            program_prepare_control(generator, statement, context) != 0) {
            return -1;
        }

        return program_emit_control(generator, statement, context);
    }

    /*
     * AI (ChatGPT) – rekonstruovaný prompt:
     * oprav deklaraci proměnné, ať funguje odvozený typ i typ zadaný
     * explicitně
     */

    if (statement->kind == AST_VAR_DECL) {
        const char *name = statement->as.var_decl.name;

        const char *prepared_operand = NULL;

        value = statement->as.var_decl.initializer;

        if (name == NULL ||
            program_expression_type(value, context, &type) != 0) {
            return -1;
        }

        if (statement->as.var_decl.declared_type != TYPE_UNKNOWN &&
            statement->as.var_decl.declared_type != type &&
            !(statement->as.var_decl.declared_type == TYPE_DOUBLE &&
              type == TYPE_INT)) {
            return -1;
        }

        if (nested) {
            prepared_operand = program_prepared_operand(context, statement);

            if (prepared_operand == NULL) {
                return -1;
            }

            written = snprintf(destination, sizeof(destination), "%s",
                               prepared_operand);
        } else {
            written = snprintf(destination, sizeof(destination), "LF@%s", name);
        }

        if (written < 0 || (size_t)written >= sizeof(destination)) {
            return -1;
        }

        if (!nested && value->kind == AST_CALL &&
            program_prepare_expr_call(generator, value, context) != 0) {
            return -1;
        }

        if (!nested && generator_emit_defvar(generator, "LF", name) != 0) {
            return -1;
        }

        if (program_register(context, name,
                             statement->as.var_decl.declared_type ==
                                     TYPE_UNKNOWN
                                 ? type
                                 : statement->as.var_decl.declared_type,
                             statement->as.var_decl.is_mutable, destination,
                             context->scope_start) != 0) {
            return -1;
        }

        variable = &context->variables[context->count - 1];

        return program_emit_value(generator, value, destination, variable->type,
                                  context);
    }

    /*
     * AI (ChatGPT) – rekonstruovaný prompt:
     * oprav přiřazení podle testů, zachovej typ cílové proměnné a potřebné
     * převody
     */

    if (statement->kind == AST_ASSIGNMENT) {
        variable = program_find(context, statement->as.assignment.name);

        if (variable == NULL || !variable->is_mutable) {
            return -1;
        }

        written =
            snprintf(destination, sizeof(destination), "%s", variable->operand);

        if (written < 0 || (size_t)written >= sizeof(destination)) {
            return -1;
        }

        if (!nested && statement->as.assignment.value != NULL &&
            statement->as.assignment.value->kind == AST_CALL &&
            program_prepare_expr_call(generator, statement->as.assignment.value,
                                      context) != 0) {
            return -1;
        }

        return program_emit_value(generator, statement->as.assignment.value,
                                  destination, variable->type, context);
    }

    if (statement->kind == AST_CALL) {
        if (!nested &&
            program_prepare_expr_call(generator, statement, context) != 0) {
            return -1;
        }

        return program_emit_call(generator, statement, NULL, context);
    }

    if (statement->kind == AST_RETURN) {
        const AstNode *return_value = statement->as.return_stmt.value;

        DataType fn_type = context->function->as.function.return_type;

        if (fn_type == TYPE_UNIT) {
            if (return_value != NULL &&
                program_emit_discarded_value(generator, return_value, context,
                                             nested, statement) != 0) {
                return -1;
            }
            return generator_emit_popframe(generator) == 0 &&
                           generator_emit_return(generator) == 0
                       ? 0
                       : -1;
        }

        if (return_value == NULL ||
            (fn_type == TYPE_UNIT && return_value->kind == AST_UNIT)) {
            if (fn_type != TYPE_UNIT) {
                return -1;
            }
        } else {
            char operand[256];
            DataType actual;

            /* AI (ChatGPT), rekonstrukce zadání podle ifj_semantic_runtime.patch:
             * Povol návrat Int z funkce Double a zajisti převod při emisi.
             * Přesné znění původního promptu nedoloženo. */
            if (fn_type == TYPE_UNIT ||
                program_expression_type(return_value, context, &actual) != 0 ||
                (actual != fn_type &&
                 !(fn_type == TYPE_DOUBLE && actual == TYPE_INT))) {
                return -1;
            }

            if (!nested && return_value->kind == AST_CALL &&
                program_prepare_expr_call(generator, return_value, context) !=
                    0) {
                return -1;
            }

            if (return_value->kind == AST_BINARY ||
                return_value->kind == AST_UNARY ||
                return_value->kind == AST_CALL ||
                (fn_type == TYPE_DOUBLE && actual == TYPE_INT)) {
                const char *prepared =
                    context->nested_depth != 0
                        ? program_prepared_operand(context, statement)
                        : NULL;

                if (prepared != NULL) {
                    if (snprintf(operand, sizeof(operand), "%s", prepared) >=
                        (int)sizeof(operand)) {
                        return -1;
                    }
                } else {
                    char temporary[64];

                    if (context->nested_depth != 0 ||
                        generator_make_temporary(generator, temporary,
                                                 sizeof(temporary)) != 0 ||
                        generator_emit_defvar(generator, "LF", temporary) !=
                            0 ||
                        snprintf(operand, sizeof(operand), "LF@%s",
                                 temporary) >= (int)sizeof(operand)) {
                        return -1;
                    }
                }

                if (program_emit_value(generator, return_value, operand,
                                       fn_type, context) != 0) {
                    return -1;
                }
            } else if (program_argument_operand(return_value, context, operand,
                                                sizeof(operand),
                                                &actual) != 0) {
                return -1;
            }

            if (generator_emit_pushs(generator, operand) != 0) {
                return -1;
            }
        }

        if (generator_emit_popframe(generator) != 0 ||
            generator_emit_return(generator) != 0) {
            return -1;
        }

        return 0;
    }

    if (statement->kind == AST_UNIT || statement->kind == AST_INT ||
        statement->kind == AST_DOUBLE || statement->kind == AST_STRING ||
        statement->kind == AST_IDENTIFIER || statement->kind == AST_BINARY ||
        statement->kind == AST_UNARY) {
        return program_emit_discarded_value(generator, statement, context,
                                            nested, statement);
    }

    return -1;
}

/* Zjistí, zda příkaz nebo blok zaručeně končí návratem z funkce. */
/* AI (ChatGPT), rekonstrukce zadání podle ifj_semantic_runtime.patch:
 * Rozpoznej zaručený návrat z příkazu, obou větví if nebo bloku.
 * Přesné znění původního promptu nedoloženo. */
static bool program_guarantees_return(const AstNode *node)
{
    if (node == NULL)
        return false;
    if (node->kind == AST_RETURN)
        return true;
    if (node->kind == AST_IF) {
        return program_guarantees_return(node->as.if_stmt.then_block) &&
               program_guarantees_return(node->as.if_stmt.else_block);
    }
    if (node->kind == AST_BLOCK) {
        for (size_t i = 0; i < node->as.block.count; ++i) {
            if (program_guarantees_return(node->as.block.statements[i]))
                return true;
        }
    }
    return false;
}

/* Vygeneruje tělo funkce včetně parametrů a návratu. */
static int program_emit_function(Generator *generator, const AstNode *fn,
                                 const AstNode *program)
{
    ProgramContext context = {0};
    const AstNode *body = fn->as.function.body;
    AstNode one_line_body = {0};
    AstNode *one_line_statement = NULL;
    char label[256];
    size_t i;
    int result = -1;
    int n;

    if (body != NULL && body->kind != AST_BLOCK) {
        one_line_statement = (AstNode *)body;
        one_line_body.kind = AST_BLOCK;
        one_line_body.as.block.statements = &one_line_statement;
        one_line_body.as.block.count = 1;
        body = &one_line_body;
    }

    if (body == NULL || body->kind != AST_BLOCK ||
        (body->as.block.count > 0 && body->as.block.statements == NULL) ||
        (fn->as.function.param_count > 0 && fn->as.function.params == NULL)) {
        return -1;
    }

    context.program = program;
    context.function = fn;

    n = snprintf(label, sizeof(label), "%%%s", fn->as.function.name);

    if (n < 0 || (size_t)n >= sizeof(label) ||
        generator_emit_label(generator, label) != 0 ||
        generator_emit_pushframe(generator) != 0) {
        goto cleanup;
    }

    for (i = 0; i < fn->as.function.param_count; ++i) {
        char operand[256];
        const FunctionParam *param = &fn->as.function.params[i];

        if (param->name == NULL) {
            goto cleanup;
        }

        n = snprintf(operand, sizeof(operand), "LF@%s", param->name);

        if (n < 0 || (size_t)n >= sizeof(operand) ||
            program_register(&context, param->name, param->type, 1, operand,
                             0) != 0) {
            goto cleanup;
        }
    }

    /*
     * AI (ChatGPT) – rekonstruovaný prompt:
     * oprav implicitní return, poslední výraz musí vrátit hodnotu správného
     * typu
     */

    /*
     * Poslední výraz funkce s návratovou hodnotou
     * představuje implicitní návrat z funkce.
     * Pro generování jej zpracujeme jako příkaz return.
     */
    for (i = 0; i < body->as.block.count; ++i) {
        const AstNode *statement = body->as.block.statements[i];
        AstNode implicit_return = {0};

        if (!fn->as.function.is_main &&
            fn->as.function.return_type != TYPE_UNIT &&
            i + 1 == body->as.block.count && statement != NULL &&
            statement->kind != AST_RETURN && statement->kind != AST_IF) {
            implicit_return.kind = AST_RETURN;
            implicit_return.as.return_stmt.value = (AstNode *)statement;
            statement = &implicit_return;
        }

        if (program_emit_statement(generator, statement, &context, 0) != 0) {
            goto cleanup;
        }
        /* AI (ChatGPT), stejná doložená úprava: ukonči emisi za zaručeným návratem.
         * Rekonstrukce zadání, nikoli původní prompt. */
        if (program_guarantees_return(statement)) {
            break;
        }
    }

    /*
     * Funkce s návratovou hodnotou musí mít neprázdné tělo.
     * Explicitní i implicitní návrat již byly zpracovány.
     */
    if (!fn->as.function.is_main && fn->as.function.return_type != TYPE_UNIT) {

        if (body->as.block.count == 0) {
            goto cleanup;
        }

    } else if (generator_emit_popframe(generator) != 0 ||
               generator_emit_return(generator) != 0) {
        goto cleanup;
    }

    result = 0;

cleanup:
    free(context.string_temps);
    free(context.call_args);
    free(context.prepared);
    free(context.conditions);
    free(context.variables);
    return result;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav průchod AST, ať najde builtin funkce i ve vnořených blocích a výrazech
 */

/* Zjistí, zda AST obsahuje volání vybrané vestavěné funkce. */
static int program_uses_builtin(const AstNode *node, const char *name)
{
    size_t i;

    if (node == NULL || name == NULL) {
        return 0;
    }

    switch (node->kind) {
    case AST_PROGRAM:
        if (node->as.program.functions == NULL) {
            return 0;
        }

        for (i = 0; i < node->as.program.count; ++i) {
            if (program_uses_builtin(node->as.program.functions[i], name)) {
                return 1;
            }
        }
        return 0;

    case AST_FUNCTION:
        return program_uses_builtin(node->as.function.body, name);

    case AST_BLOCK:
        if (node->as.block.statements == NULL) {
            return 0;
        }

        for (i = 0; i < node->as.block.count; ++i) {
            if (program_uses_builtin(node->as.block.statements[i], name)) {
                return 1;
            }
        }
        return 0;

    case AST_CALL:
        if (node->as.call.name != NULL &&
            strcmp(node->as.call.name, name) == 0) {
            return 1;
        }

        if (node->as.call.arguments == NULL) {
            return 0;
        }

        for (i = 0; i < node->as.call.count; ++i) {
            if (program_uses_builtin(node->as.call.arguments[i], name)) {
                return 1;
            }
        }
        return 0;

    case AST_UNARY:
        return program_uses_builtin(node->as.unary.operand, name);

    case AST_BINARY:
        return program_uses_builtin(node->as.binary.left, name) ||
               program_uses_builtin(node->as.binary.right, name);

    case AST_VAR_DECL:
        return program_uses_builtin(node->as.var_decl.initializer, name);

    case AST_ASSIGNMENT:
        return program_uses_builtin(node->as.assignment.value, name);

    case AST_IF:
        return program_uses_builtin(node->as.if_stmt.condition, name) ||
               program_uses_builtin(node->as.if_stmt.then_block, name) ||
               program_uses_builtin(node->as.if_stmt.else_block, name);

    case AST_WHILE:
        return program_uses_builtin(node->as.while_stmt.condition, name) ||
               program_uses_builtin(node->as.while_stmt.body, name);

    case AST_RETURN:
        return program_uses_builtin(node->as.return_stmt.value, name);

    default:
        return 0;
    }
}

/* Vygeneruje program IFJcode26 a potřebné vestavěné funkce. */
int generator_emit_program(Generator *generator, const AstNode *program)
{
    size_t i;
    size_t main_count = 0;
    /* AI (ChatGPT): prompt: uploaded runtime log, FAIL: 61_inferred_main (interpret exit 52). */
    char main_label[256];

    if (generator == NULL || generator->output == NULL || generator->failed ||
        program == NULL || program->kind != AST_PROGRAM ||
        program->as.program.count == 0 ||
        program->as.program.functions == NULL) {
        return -1;
    }

    for (i = 0; i < program->as.program.count; ++i) {
        const AstNode *fn = program->as.program.functions[i];

        size_t j;

        if (fn == NULL || fn->kind != AST_FUNCTION ||
            fn->as.function.name == NULL ||
            fn->as.function.return_type == TYPE_UNKNOWN) {
            return -1;
        }

        if (fn->as.function.is_main) {
            if (fn->as.function.param_count != 0) {
                return -1;
            }

            /* AI (ChatGPT): same prompt; use the actual annotated function name. */
            /* Kontext původního hlášení 61_inferred_main: použij skutečný
             * název funkce označené @main, nikoli pevný název main. */
            int n = snprintf(main_label, sizeof(main_label), "%%%s",
                             fn->as.function.name);
            if (n < 0 || (size_t)n >= sizeof(main_label)) {
                return -1;
            }
            ++main_count;
        }

        for (j = 0; j < i; ++j) {
            if (strcmp(fn->as.function.name,
                       program->as.program.functions[j]->as.function.name) ==
                0) {
                return -1;
            }
        }
    }

    if (main_count != 1 || generator_emit_header(generator) != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_call(generator, main_label) != 0 ||
        generator_emit_exit(generator, "int@0") != 0) {
        return -1;
    }

    for (i = 0; i < program->as.program.count; ++i) {
        if (program_emit_function(generator, program->as.program.functions[i],
                                  program) != 0) {
            return -1;
        }
    }

    /*
     * Vygenerujeme jen skutečně použité
     * vestavěné funkce.
     */
    if ((program_uses_builtin(program, "readLine") &&
         generator_emit_builtin_readline(generator) != 0) ||
        (program_uses_builtin(program, "readInt") &&
         generator_emit_builtin_readint(generator) != 0) ||
        (program_uses_builtin(program, "readDouble") &&
         generator_emit_builtin_readdouble(generator) != 0) ||
        (program_uses_builtin(program, "toInt") &&
         generator_emit_builtin_toint(generator) != 0) ||
        (program_uses_builtin(program, "strLength") &&
         generator_emit_builtin_strlen(generator) != 0) ||
        (program_uses_builtin(program, "subStr") &&
         generator_emit_builtin_substr(generator) != 0) ||
        (program_uses_builtin(program, "ord") &&
         generator_emit_builtin_ord(generator) != 0) ||
        (program_uses_builtin(program, "chr") &&
         generator_emit_builtin_chr(generator) != 0)) {
        return -1;
    }

    return 0;
}
