/*
 * IFJ26 – generátor cílového kódu IFJcode26
 * Autor: Filip Jeřábek (xjerabf00)
 */
#include "generator.h"

#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/* Účely pomocných proměnných číselných výrazů. */
enum {
    AST_NUMERIC_TEMP_NONE = 0,
    AST_NUMERIC_TEMP_RESULT = 1,
    AST_NUMERIC_TEMP_CONVERSION = 2
};

/* Přiřazuje uzlu AST pomocný operand a údaje o číselných typech. */
typedef struct {
    const AstNode *expression;
    char operand[256];
    GeneratorResolveIdentifier resolver;
    void *resolver_context;
    DataType left_type;
    DataType right_type;
    char left_operand[256];
    char right_operand[256];
    int has_numeric_types;
    int numeric_temp_role;
    DataType result_type;
} AstTempBinding;

/* Zapíše jeden řádek cílového kódu a zaznamená chybu výstupu. */
static int write_line(Generator *generator, const char *format, ...)
{
    va_list arguments;
    int result;

    if (generator == NULL || generator->output == NULL || generator->failed) {
        return -1;
    }

    va_start(arguments, format);
    result = vfprintf(generator->output, format, arguments);
    va_end(arguments);

    if (result < 0 || fputc('\n', generator->output) == EOF) {
        generator->failed = 1;
        return -1;
    }
    return 0;
}

/* Ověří, zda token obsahuje pouze povolené znaky. */
static int valid_token(const char *token)
{
    size_t i;

    if (token == NULL || token[0] == '\0') {
        return 0;
    }
    for (i = 0; token[i] != '\0'; ++i) {
        unsigned char character = (unsigned char)token[i];
        if (character <= 32 || character == '#') {
            return 0;
        }
    }
    return 1;
}

/* Ověří název rámce GF, LF nebo TF. */
static int valid_frame(const char *frame)
{
    return frame != NULL &&
           (strcmp(frame, "GF") == 0 || strcmp(frame, "LF") == 0 ||
            strcmp(frame, "TF") == 0);
}

/* Ověří znak použitý v názvu proměnné nebo návěští. */
static int valid_name_character(unsigned char character, int first)
{
    int is_letter = (character >= 'A' && character <= 'Z') ||
                    (character >= 'a' && character <= 'z');
    int is_digit = character >= '0' && character <= '9';
    int is_special = strchr("_-$&%*!?", character) != NULL;

    return is_letter || (!first && is_digit) || is_special;
}

/* Ověří platnost názvu proměnné. */
static int valid_variable_name(const char *name)
{
    size_t i;

    if (name == NULL || name[0] == '\0' ||
        !valid_name_character((unsigned char)name[0], 1)) {
        return 0;
    }
    for (i = 1; name[i] != '\0'; ++i) {
        if (!valid_name_character((unsigned char)name[i], 0)) {
            return 0;
        }
    }
    return 1;
}

/* Ověří platnost názvu návěští. */
static int valid_label(const char *label)
{
    return valid_variable_name(label);
}

/* Ověří operand proměnné včetně označení rámce. */
static int valid_variable(const char *variable)
{
    const char *separator;

    if (variable == NULL) {
        return 0;
    }
    separator = strchr(variable, '@');
    if (separator == NULL || separator - variable != 2 ||
        (strncmp(variable, "GF@", 3) != 0 && strncmp(variable, "LF@", 3) != 0 &&
         strncmp(variable, "TF@", 3) != 0) ||
        !valid_variable_name(separator + 1)) {
        return 0;
    }
    return 1;
}

/* Ověří celočíselnou konstantu a případně vrátí její hodnotu. */
static int valid_integer_constant(const char *value, long long *number)
{
    char *end;
    long long parsed;

    if (value == NULL || value[0] == '\0') {
        return 0;
    }
    errno = 0;
    parsed = strtoll(value, &end, 10);
    if (errno == ERANGE || *end != '\0') {
        return 0;
    }
    if (number != NULL) {
        *number = parsed;
    }
    return 1;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * zkontroluj mi valid_symbol a oprav validaci operandů podle typů v IFJcode26
 */

/* Ověří platnost symbolu v jazyce IFJcode26. */
static int valid_symbol(const char *symbol)
{
    const char *separator;
    const char *type;
    const char *value;

    if (!valid_token(symbol)) {
        return 0;
    }
    separator = strchr(symbol, '@');
    if (separator == NULL || separator == symbol) {
        return 0;
    }
    type = symbol;
    value = separator + 1;
    if (strncmp(type, "GF@", 3) == 0 || strncmp(type, "LF@", 3) == 0 ||
        strncmp(type, "TF@", 3) == 0) {
        return valid_variable(symbol);
    }
    if (strncmp(type, "int@", 4) == 0) {
        return valid_integer_constant(value, NULL);
    }
    if (strncmp(type, "bool@", 5) == 0) {
        return strcmp(value, "true") == 0 || strcmp(value, "false") == 0;
    }
    if (strncmp(type, "nil@", 4) == 0) {
        return strcmp(value, "nil") == 0;
    }
    if (strncmp(type, "string@", 7) == 0) {
        return 1;
    }
    if (strncmp(type, "float@", 6) == 0) {
        char *end;

        errno = 0;
        (void)strtod(value, &end);
        return value[0] != '\0' && errno != ERANGE && *end == '\0';
    }
    return 0;
}

/* Vytvoří jedinečný název z prefixu a pořadového čísla. */
static int make_name(const char *prefix, unsigned long number, char *buffer,
                     size_t buffer_size)
{
    int written;

    if (buffer == NULL || buffer_size == 0) {
        return -1;
    }
    written = snprintf(buffer, buffer_size, "%s%lu", prefix, number);
    return written < 0 || (size_t)written >= buffer_size ? -1 : 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav zápis stringu, ať se správně escapují řídicí znaky, mezery, # a zpětné
 * lomítko
 */

/* Zapíše obsah řetězce s potřebným escapováním znaků. */
static int write_string_payload(Generator *generator, const char *value,
                                size_t length)
{
    size_t i;

    if (generator == NULL || generator->output == NULL || value == NULL ||
        generator->failed) {
        return -1;
    }
    for (i = 0; i < length; ++i) {
        unsigned char character = (unsigned char)value[i];
        if (character > 127) {
            generator->failed = 1;
            return -1;
        }
        if (character <= 32 || character == '#' || character == '\\') {
            if (fprintf(generator->output, "\\%03u", character) < 0) {
                generator->failed = 1;
                return -1;
            }
        } else if (fputc(character, generator->output) == EOF) {
            generator->failed = 1;
            return -1;
        }
    }
    return 0;
}

/* Zapíše řetězec jako operand typu string. */
static int emit_string_operand(Generator *generator, const char *value,
                               size_t length)
{
    if (generator == NULL || generator->output == NULL || value == NULL ||
        generator->failed || fputs("string@", generator->output) == EOF) {
        if (generator != NULL) {
            generator->failed = 1;
        }
        return -1;
    }
    return write_string_payload(generator, value, length);
}

/* Přiřadí řetězcovou konstantu do cílové proměnné. */
static int emit_move_string(Generator *generator, const char *destination,
                            const char *value, size_t length)
{
    if (!valid_variable(destination) || generator == NULL ||
        generator->output == NULL || value == NULL || generator->failed ||
        fprintf(generator->output, "MOVE %s ", destination) < 0) {
        if (generator != NULL) {
            generator->failed = 1;
        }
        return -1;
    }
    if (emit_string_operand(generator, value, length) != 0 ||
        fputc('\n', generator->output) == EOF) {
        generator->failed = 1;
        return -1;
    }
    return 0;
}

/* Zapíše instrukci s cílem a dvěma operandy. */
static int emit_binary_instruction(Generator *generator, const char *opcode,
                                   const char *destination, const char *left,
                                   const char *right)
{
    if (opcode == NULL || !valid_variable(destination) || !valid_symbol(left) ||
        !valid_symbol(right)) {
        return -1;
    }
    return write_line(generator, "%s %s %s %s", opcode, destination, left,
                      right);
}

/* Zapíše instrukci s cílem a jedním operandem. */
static int emit_unary_instruction(Generator *generator, const char *opcode,
                                  const char *destination, const char *source)
{
    if (opcode == NULL || !valid_variable(destination) ||
        !valid_symbol(source)) {
        return -1;
    }
    return write_line(generator, "%s %s %s", opcode, destination, source);
}

/* Zapíše instrukci pracující s návěštím. */
static int emit_jump_instruction(Generator *generator, const char *opcode,
                                 const char *label)
{
    if (opcode == NULL || !valid_label(label)) {
        return -1;
    }
    return write_line(generator, "%s %s", opcode, label);
}

/* Zapíše podmíněný skok se dvěma operandy. */
static int emit_conditional_jump(Generator *generator, const char *opcode,
                                 const char *label, const char *left,
                                 const char *right)
{
    if (opcode == NULL || !valid_label(label) || !valid_symbol(left) ||
        !valid_symbol(right)) {
        return -1;
    }
    return write_line(generator, "%s %s %s %s", opcode, label, left, right);
}

/* Inicializuje stav generátoru a nastaví výstupní soubor. */
int generator_init(Generator *generator, FILE *output)
{
    if (generator == NULL || output == NULL) {
        return -1;
    }
    generator->output = output;
    generator->label_counter = 0;
    generator->temporary_counter = 0;
    generator->ast_temp_bindings = NULL;
    generator->ast_temp_binding_count = 0;
    generator->ast_temp_binding_capacity = 0;
    generator->failed = 0;
    return 0;
}

/* Uvolní pomocnou paměť a vymaže stav generátoru. */
void generator_destroy(Generator *generator)
{
    if (generator == NULL) {
        return;
    }
    free(generator->ast_temp_bindings);
    generator->ast_temp_bindings = NULL;
    generator->ast_temp_binding_count = 0;
    generator->ast_temp_binding_capacity = 0;
    generator->output = NULL;
    generator->label_counter = 0;
    generator->temporary_counter = 0;
    generator->failed = 0;
}

/* Zapíše hlavičku cílového jazyka IFJcode26. */
int generator_emit_header(Generator *generator)
{
    return write_line(generator, ".IFJcode26");
}

/* Vygeneruje deklaraci proměnné ve vybraném rámci. */
int generator_emit_defvar(Generator *generator, const char *frame,
                          const char *name)
{
    char variable[256];
    int written;

    if (!valid_frame(frame) || !valid_variable_name(name)) {
        return -1;
    }
    written = snprintf(variable, sizeof(variable), "%s@%s", frame, name);
    if (written < 0 || (size_t)written >= sizeof(variable) ||
        !valid_variable(variable)) {
        return -1;
    }
    return write_line(generator, "DEFVAR %s", variable);
}

/* Vygeneruje deklaraci proměnné s literálem z AST. */
int generator_emit_ast_var_decl(Generator *generator,
                                const AstNode *declaration)
{
    char destination[256];
    char source[64];
    int written;

    if (declaration == NULL || declaration->kind != AST_VAR_DECL ||
        declaration->as.var_decl.name == NULL ||
        declaration->as.var_decl.initializer == NULL) {
        return -1;
    }

    written = snprintf(destination, sizeof(destination), "LF@%s",
                       declaration->as.var_decl.name);
    if (written < 0 || (size_t)written >= sizeof(destination)) {
        return -1;
    }

    switch (declaration->as.var_decl.declared_type) {
    case TYPE_INT:
        if (declaration->as.var_decl.initializer->kind != AST_INT ||
            generator_format_int_literal(source, sizeof(source),
                                         (long long)declaration->as.var_decl
                                             .initializer->as.int_literal) !=
                0) {
            return -1;
        }
        break;
    case TYPE_DOUBLE:
        if (declaration->as.var_decl.initializer->kind != AST_DOUBLE ||
            generator_format_float_literal(
                source, sizeof(source),
                declaration->as.var_decl.initializer->as.double_literal) != 0) {
            return -1;
        }
        break;
    case TYPE_STRING:
        if (declaration->as.var_decl.initializer->kind != AST_STRING ||
            declaration->as.var_decl.initializer->as.string_literal.data ==
                NULL) {
            return -1;
        }
        break;
    default:
        return -1;
    }

    if (generator_emit_defvar(generator, "LF", declaration->as.var_decl.name) !=
        0) {
        return -1;
    }
    if (declaration->as.var_decl.declared_type == TYPE_STRING) {
        return emit_move_string(
            generator, destination,
            declaration->as.var_decl.initializer->as.string_literal.data,
            declaration->as.var_decl.initializer->as.string_literal.length);
    }
    return generator_emit_move(generator, destination, source);
}

/* Vygeneruje deklaraci celočíselné proměnné z AST. */
int generator_emit_ast_int_var_decl(Generator *generator,
                                    const AstNode *declaration)
{
    if (declaration == NULL || declaration->kind != AST_VAR_DECL ||
        declaration->as.var_decl.declared_type != TYPE_INT) {
        return -1;
    }
    return generator_emit_ast_var_decl(generator, declaration);
}

/* Vygeneruje přiřazení literálu do existující proměnné. */
int generator_emit_ast_assignment(Generator *generator,
                                  const AstNode *assignment)
{
    char destination[256];
    char source[64];
    const AstNode *value;
    int written;

    if (assignment == NULL || assignment->kind != AST_ASSIGNMENT ||
        assignment->as.assignment.name == NULL ||
        assignment->as.assignment.value == NULL) {
        return -1;
    }

    value = assignment->as.assignment.value;
    written = snprintf(destination, sizeof(destination), "LF@%s",
                       assignment->as.assignment.name);
    if (written < 0 || (size_t)written >= sizeof(destination)) {
        return -1;
    }

    switch (value->kind) {
    case AST_INT:
        if (generator_format_int_literal(source, sizeof(source),
                                         (long long)value->as.int_literal) !=
            0) {
            return -1;
        }
        return generator_emit_move(generator, destination, source);
    case AST_DOUBLE:
        if (generator_format_float_literal(source, sizeof(source),
                                           value->as.double_literal) != 0) {
            return -1;
        }
        return generator_emit_move(generator, destination, source);
    case AST_STRING:
        if (value->as.string_literal.data == NULL) {
            return -1;
        }
        return emit_move_string(generator, destination,
                                value->as.string_literal.data,
                                value->as.string_literal.length);
    default:
        return -1;
    }
}

/* Převede celočíselný literál nebo identifikátor na operand. */
static int format_ast_int_operand(const AstNode *operand, char *buffer,
                                  size_t buffer_size)
{
    int written;

    if (operand == NULL || buffer == NULL || buffer_size == 0) {
        return -1;
    }
    if (operand->kind == AST_INT) {
        return generator_format_int_literal(buffer, buffer_size,
                                            (long long)operand->as.int_literal);
    }
    if (operand->kind != AST_IDENTIFIER || operand->as.identifier == NULL) {
        return -1;
    }

    written = snprintf(buffer, buffer_size, "LF@%s", operand->as.identifier);
    if (written < 0 || (size_t)written >= buffer_size ||
        !valid_variable(buffer)) {
        return -1;
    }
    return 0;
}

/* Vyhledá pomocnou proměnnou přiřazenou k uzlu AST. */
static AstTempBinding *find_ast_temp_binding(Generator *generator,
                                             const AstNode *expression)
{
    AstTempBinding *bindings;
    size_t i;

    if (generator == NULL || expression == NULL) {
        return NULL;
    }
    bindings = (AstTempBinding *)generator->ast_temp_bindings;
    for (i = 0; i < generator->ast_temp_binding_count; ++i) {
        if (bindings[i].expression == expression) {
            return &bindings[i];
        }
    }
    return NULL;
}

/* Ověří podporované operace celočíselného výrazu. */
static int validate_ast_int_expression(const AstNode *expression)
{
    if (expression == NULL) {
        return -1;
    }

    switch (expression->kind) {
    case AST_INT:
        return 0;
    case AST_IDENTIFIER: {
        char operand[256];

        return format_ast_int_operand(expression, operand, sizeof(operand));
    }
    case AST_BINARY:
        if (expression->as.binary.op != AST_OP_ADD &&
            expression->as.binary.op != AST_OP_SUBTRACT &&
            expression->as.binary.op != AST_OP_MULTIPLY &&
            expression->as.binary.op != AST_OP_DIVIDE) {
            return -1;
        }
        return validate_ast_int_expression(expression->as.binary.left) == 0 &&
                       validate_ast_int_expression(
                           expression->as.binary.right) == 0
                   ? 0
                   : -1;
    default:
        return -1;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav mi zvětšování pole, ošetři přetečení velikosti a když selže realloc
 */

/* Zvětší kapacitu pole pomocných proměnných podle potřeby. */
static int reserve_ast_temp_bindings(Generator *generator, size_t required)
{
    AstTempBinding *bindings;
    size_t capacity;

    if (required <= generator->ast_temp_binding_capacity) {
        return 0;
    }

    capacity = generator->ast_temp_binding_capacity == 0
                   ? 4
                   : generator->ast_temp_binding_capacity;
    while (capacity < required) {
        if (capacity > SIZE_MAX / 2) {
            capacity = required;
            break;
        }
        capacity *= 2;
    }
    if (capacity < required || capacity > SIZE_MAX / sizeof(AstTempBinding)) {
        return -1;
    }

    bindings = realloc(generator->ast_temp_bindings,
                       capacity * sizeof(AstTempBinding));
    if (bindings == NULL) {
        return -1;
    }
    generator->ast_temp_bindings = bindings;
    generator->ast_temp_binding_capacity = capacity;
    return 0;
}

/* Spočítá vnořené binární výrazy vyžadující pomocné proměnné. */
static int count_nested_ast_binary(const AstNode *expression, size_t *count)
{
    if (expression->kind != AST_BINARY) {
        return 0;
    }
    if (expression->as.binary.left->kind == AST_BINARY) {
        if (*count == SIZE_MAX) {
            return -1;
        }
        ++*count;
    }
    if (expression->as.binary.right->kind == AST_BINARY) {
        if (*count == SIZE_MAX) {
            return -1;
        }
        ++*count;
    }
    return count_nested_ast_binary(expression->as.binary.left, count) == 0 &&
                   count_nested_ast_binary(expression->as.binary.right,
                                           count) == 0
               ? 0
               : -1;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav přípravu proměnných pro vnořené int výrazy, nesmí se deklarovat
 * víckrát
 */

/* Připraví pomocné proměnné pro vnořený celočíselný výraz. */
static int prepare_ast_int_expression(Generator *generator,
                                      const AstNode *expression, int nested)
{
    char temporary[64];
    char operand[256];
    AstTempBinding *bindings;
    AstTempBinding *binding;
    int written;

    if (expression->kind != AST_BINARY) {
        return 0;
    }
    if (prepare_ast_int_expression(generator, expression->as.binary.left, 1) !=
            0 ||
        prepare_ast_int_expression(generator, expression->as.binary.right, 1) !=
            0) {
        return -1;
    }
    if (!nested || find_ast_temp_binding(generator, expression) != NULL) {
        return 0;
    }
    if (generator_make_temporary(generator, temporary, sizeof(temporary)) !=
        0) {
        return -1;
    }
    written = snprintf(operand, sizeof(operand), "LF@%s", temporary);
    if (written < 0 || (size_t)written >= sizeof(operand) ||
        !valid_variable(operand) ||
        generator_emit_defvar(generator, "LF", temporary) != 0) {
        return -1;
    }

    bindings = (AstTempBinding *)generator->ast_temp_bindings;
    binding = &bindings[generator->ast_temp_binding_count++];
    binding->expression = expression;
    binding->resolver = NULL;
    binding->resolver_context = NULL;
    binding->left_type = TYPE_UNKNOWN;
    binding->right_type = TYPE_UNKNOWN;
    binding->left_operand[0] = '\0';
    binding->right_operand[0] = '\0';
    binding->has_numeric_types = 0;
    binding->numeric_temp_role = AST_NUMERIC_TEMP_NONE;
    binding->result_type = TYPE_UNKNOWN;
    memcpy(binding->operand, operand, (size_t)written + 1);
    return 0;
}

/* Připraví deklarace pomocných proměnných pro celočíselný výraz. */
int generator_prepare_ast_int_binary_expr(Generator *generator,
                                          const AstNode *expression)
{
    size_t nested_count = 0;
    size_t required;

    if (generator == NULL || generator->output == NULL || generator->failed ||
        expression == NULL || expression->kind != AST_BINARY ||
        validate_ast_int_expression(expression) != 0) {
        return -1;
    }
    if (count_nested_ast_binary(expression, &nested_count) != 0 ||
        nested_count > SIZE_MAX - generator->ast_temp_binding_count) {
        return -1;
    }
    required = generator->ast_temp_binding_count + nested_count;
    if (reserve_ast_temp_bindings(generator, required) != 0) {
        return -1;
    }
    return prepare_ast_int_expression(generator, expression, 0);
}

/* Ověří připravenost pomocných proměnných pro výraz. */
static int ast_int_expression_is_prepared(Generator *generator,
                                          const AstNode *expression, int nested)
{
    if (expression->kind != AST_BINARY) {
        return 0;
    }
    if (nested && find_ast_temp_binding(generator, expression) == NULL) {
        return -1;
    }
    return ast_int_expression_is_prepared(generator, expression->as.binary.left,
                                          1) == 0 &&
                   ast_int_expression_is_prepared(
                       generator, expression->as.binary.right, 1) == 0
               ? 0
               : -1;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav tu funkci pro int výrazy, ať fungují i vnořené operace s připravenými
 * mezivýsledky
 */

/* Rekurzivně vygeneruje celočíselný výraz z AST. */
static int emit_ast_int_expression(Generator *generator,
                                   const AstNode *expression,
                                   const char *destination, int nested)
{
    char left[256];
    char right[256];
    const char *target = destination;
    AstTempBinding *binding;
    int result;

    if (expression->kind != AST_BINARY) {
        return -1;
    }
    if (nested) {
        binding = find_ast_temp_binding(generator, expression);
        if (binding == NULL) {
            return -1;
        }
        target = binding->operand;
    }

    if (expression->as.binary.left->kind == AST_BINARY) {
        result = emit_ast_int_expression(generator, expression->as.binary.left,
                                         NULL, 1);
        if (result != 0) {
            return -1;
        }
        binding = find_ast_temp_binding(generator, expression->as.binary.left);
        if (binding == NULL ||
            snprintf(left, sizeof(left), "%s", binding->operand) < 0) {
            return -1;
        }
    } else if (format_ast_int_operand(expression->as.binary.left, left,
                                      sizeof(left)) != 0) {
        return -1;
    }

    if (expression->as.binary.right->kind == AST_BINARY) {
        result = emit_ast_int_expression(generator, expression->as.binary.right,
                                         NULL, 1);
        if (result != 0) {
            return -1;
        }
        binding = find_ast_temp_binding(generator, expression->as.binary.right);
        if (binding == NULL ||
            snprintf(right, sizeof(right), "%s", binding->operand) < 0) {
            return -1;
        }
    } else if (format_ast_int_operand(expression->as.binary.right, right,
                                      sizeof(right)) != 0) {
        return -1;
    }

    switch (expression->as.binary.op) {
    case AST_OP_ADD:
        return generator_emit_add(generator, target, left, right);
    case AST_OP_SUBTRACT:
        return generator_emit_sub(generator, target, left, right);
    case AST_OP_MULTIPLY:
        return generator_emit_mul(generator, target, left, right);
    case AST_OP_DIVIDE:
        return generator_emit_idiv(generator, target, left, right);
    default:
        return -1;
    }
}

/* Vygeneruje připravený celočíselný binární výraz. */
int generator_emit_ast_int_binary_expr(Generator *generator,
                                       const AstNode *expression,
                                       const char *destination)
{
    if (generator == NULL || generator->output == NULL || generator->failed ||
        expression == NULL || expression->kind != AST_BINARY ||
        !valid_variable(destination) ||
        validate_ast_int_expression(expression) != 0 ||
        ast_int_expression_is_prepared(generator, expression, 0) != 0) {
        return -1;
    }
    return emit_ast_int_expression(generator, expression, destination, 0);
}

/* Převede desetinný literál na operand IFJcode26. */
static int format_ast_double_operand(const AstNode *operand, char *buffer,
                                     size_t buffer_size)
{
    if (operand == NULL || operand->kind != AST_DOUBLE) {
        return -1;
    }
    return generator_format_float_literal(buffer, buffer_size,
                                          operand->as.double_literal);
}

/* Vygeneruje jednoduchý binární výraz typu Double. */
int generator_emit_ast_double_binary_expr(Generator *generator,
                                          const AstNode *expression,
                                          const char *destination)
{
    char left[64];
    char right[64];

    if (generator == NULL || generator->output == NULL || generator->failed ||
        expression == NULL || expression->kind != AST_BINARY ||
        expression->as.binary.left == NULL ||
        expression->as.binary.right == NULL || !valid_variable(destination) ||
        format_ast_double_operand(expression->as.binary.left, left,
                                  sizeof(left)) != 0 ||
        format_ast_double_operand(expression->as.binary.right, right,
                                  sizeof(right)) != 0) {
        return -1;
    }

    switch (expression->as.binary.op) {
    case AST_OP_ADD:
        return generator_emit_add(generator, destination, left, right);
    case AST_OP_SUBTRACT:
        return generator_emit_sub(generator, destination, left, right);
    case AST_OP_MULTIPLY:
        return generator_emit_mul(generator, destination, left, right);
    case AST_OP_DIVIDE:
        return generator_emit_div(generator, destination, left, right);
    default:
        return -1;
    }
}

/* Ověří, zda je uzel celočíselný nebo desetinný literál. */
static int is_numeric_ast_literal(const AstNode *operand)
{
    return operand != NULL &&
           (operand->kind == AST_INT || operand->kind == AST_DOUBLE);
}

/* Ověří podporovaný číselný výraz z literálů. */
static int validate_ast_numeric_expression(const AstNode *expression)
{
    if (expression == NULL || expression->kind != AST_BINARY ||
        (expression->as.binary.op != AST_OP_ADD &&
         expression->as.binary.op != AST_OP_SUBTRACT &&
         expression->as.binary.op != AST_OP_MULTIPLY &&
         expression->as.binary.op != AST_OP_DIVIDE) ||
        !is_numeric_ast_literal(expression->as.binary.left) ||
        !is_numeric_ast_literal(expression->as.binary.right)) {
        return -1;
    }
    return 0;
}

/* Převede číselný literál na operand IFJcode26. */
static int format_ast_numeric_operand(const AstNode *operand, char *buffer,
                                      size_t buffer_size)
{
    if (!is_numeric_ast_literal(operand) || buffer == NULL ||
        buffer_size == 0) {
        return -1;
    }
    if (operand->kind == AST_INT) {
        return generator_format_int_literal(buffer, buffer_size,
                                            (long long)operand->as.int_literal);
    }
    return generator_format_float_literal(buffer, buffer_size,
                                          operand->as.double_literal);
}

/* Zjistí, zda má výraz operandy rozdílných číselných typů. */
static int ast_numeric_expression_is_mixed(const AstNode *expression)
{
    return expression->as.binary.left->kind !=
           expression->as.binary.right->kind;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * doplň pomocnou proměnnou pro převod Int na Double ve smíšeném výrazu
 */

/* Připraví konverzní proměnnou pro smíšený číselný výraz. */
int generator_prepare_ast_numeric_expr(Generator *generator,
                                       const AstNode *expression)
{
    AstTempBinding *bindings;
    AstTempBinding *binding;
    char temporary[64];
    char operand[256];
    int written;

    if (generator == NULL || generator->output == NULL || generator->failed ||
        validate_ast_numeric_expression(expression) != 0) {
        return -1;
    }
    if (!ast_numeric_expression_is_mixed(expression)) {
        return 0;
    }
    if (find_ast_temp_binding(generator, expression) != NULL) {
        return 0;
    }
    if (reserve_ast_temp_bindings(generator,
                                  generator->ast_temp_binding_count + 1) != 0 ||
        generator_make_temporary(generator, temporary, sizeof(temporary)) !=
            0) {
        return -1;
    }
    written = snprintf(operand, sizeof(operand), "LF@%s", temporary);
    if (written < 0 || (size_t)written >= sizeof(operand) ||
        !valid_variable(operand) ||
        generator_emit_defvar(generator, "LF", temporary) != 0) {
        return -1;
    }

    bindings = (AstTempBinding *)generator->ast_temp_bindings;
    binding = &bindings[generator->ast_temp_binding_count++];
    binding->expression = expression;
    binding->resolver = NULL;
    binding->resolver_context = NULL;
    binding->left_type = TYPE_UNKNOWN;
    binding->right_type = TYPE_UNKNOWN;
    binding->left_operand[0] = '\0';
    binding->right_operand[0] = '\0';
    binding->has_numeric_types = 0;
    binding->numeric_temp_role = AST_NUMERIC_TEMP_NONE;
    binding->result_type = TYPE_UNKNOWN;
    memcpy(binding->operand, operand, (size_t)written + 1);
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav smíšené výrazy, převáděj správný operand na Double a používej správnou
 * instrukci pro dělení
 */

/* Vygeneruje číselný výraz včetně potřebné konverze. */
int generator_emit_ast_numeric_expr(Generator *generator,
                                    const AstNode *expression,
                                    const char *destination)
{
    char left[256];
    char right[256];
    const char *left_operand = left;
    const char *right_operand = right;
    AstTempBinding *binding;
    int mixed;
    int left_is_int;

    if (generator == NULL || generator->output == NULL || generator->failed ||
        !valid_variable(destination) ||
        validate_ast_numeric_expression(expression) != 0) {
        return -1;
    }

    mixed = ast_numeric_expression_is_mixed(expression);
    binding = mixed ? find_ast_temp_binding(generator, expression) : NULL;
    if (mixed && binding == NULL) {
        return -1;
    }
    if (format_ast_numeric_operand(expression->as.binary.left, left,
                                   sizeof(left)) != 0 ||
        format_ast_numeric_operand(expression->as.binary.right, right,
                                   sizeof(right)) != 0) {
        return -1;
    }

    if (!mixed) {
        if (expression->as.binary.left->kind == AST_INT) {
            switch (expression->as.binary.op) {
            case AST_OP_ADD:
                return generator_emit_add(generator, destination, left, right);
            case AST_OP_SUBTRACT:
                return generator_emit_sub(generator, destination, left, right);
            case AST_OP_MULTIPLY:
                return generator_emit_mul(generator, destination, left, right);
            case AST_OP_DIVIDE:
                return generator_emit_idiv(generator, destination, left, right);
            default:
                return -1;
            }
        }
        switch (expression->as.binary.op) {
        case AST_OP_ADD:
            return generator_emit_add(generator, destination, left, right);
        case AST_OP_SUBTRACT:
            return generator_emit_sub(generator, destination, left, right);
        case AST_OP_MULTIPLY:
            return generator_emit_mul(generator, destination, left, right);
        case AST_OP_DIVIDE:
            return generator_emit_div(generator, destination, left, right);
        default:
            return -1;
        }
    }

    left_is_int = expression->as.binary.left->kind == AST_INT;
    if (left_is_int) {
        if (generator_emit_int2float(generator, binding->operand, left) != 0) {
            return -1;
        }
        left_operand = binding->operand;
    } else {
        if (generator_emit_int2float(generator, binding->operand, right) != 0) {
            return -1;
        }
        right_operand = binding->operand;
    }

    switch (expression->as.binary.op) {
    case AST_OP_ADD:
        return generator_emit_add(generator, destination, left_operand,
                                  right_operand);
    case AST_OP_SUBTRACT:
        return generator_emit_sub(generator, destination, left_operand,
                                  right_operand);
    case AST_OP_MULTIPLY:
        return generator_emit_mul(generator, destination, left_operand,
                                  right_operand);
    case AST_OP_DIVIDE:
        return generator_emit_div(generator, destination, left_operand,
                                  right_operand);
    default:
        return -1;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav mi formátování stringu do bufferu, hlídej velikost i při escapování
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * podle toho výstupu testu oprav escapování speciálních znaků
 */

/* Převede řetězcový literál na operand IFJcode26. */
static int format_ast_string_operand(const AstNode *operand, char *buffer,
                                     size_t buffer_size)
{
    size_t i;
    size_t position = 0;

    if (operand == NULL || operand->kind != AST_STRING ||
        operand->as.string_literal.data == NULL || buffer == NULL ||
        buffer_size < sizeof("string@")) {
        return -1;
    }

    memcpy(buffer, "string@", sizeof("string@") - 1);
    position = sizeof("string@") - 1;

    for (i = 0; i < operand->as.string_literal.length; ++i) {
        unsigned char c = (unsigned char)operand->as.string_literal.data[i];

        if (c > 127) {
            return -1;
        }

        if (c <= 32 || c == '#' || c == '\\') {
            if (buffer_size - position <= 4) {
                return -1;
            }

            buffer[position++] = '\\';
            buffer[position++] = (char)('0' + c / 100);
            buffer[position++] = (char)('0' + (c / 10) % 10);
            buffer[position++] = (char)('0' + c % 10);
        } else {
            if (buffer_size - position <= 1) {
                return -1;
            }

            buffer[position++] = (char)c;
        }
    }

    buffer[position] = '\0';
    return 0;
}

/* Získá operand řetězcové proměnné pomocí resolveru. */
static int resolve_string_identifier(const AstNode *operand,
                                     const GeneratorTypeResolver *resolver,
                                     char *buffer, size_t buffer_size)
{
    DataType type;

    if (operand == NULL || operand->kind != AST_IDENTIFIER ||
        operand->as.identifier == NULL || resolver == NULL ||
        resolver->resolve == NULL || buffer == NULL || buffer_size == 0) {
        return -1;
    }

    if (resolver->resolve(resolver->context, operand->as.identifier, &type,
                          buffer, buffer_size) != 0) {
        return -1;
    }

    if (type != TYPE_STRING || !valid_variable(buffer)) {
        return -1;
    }

    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav funkci, ať bere i identifikátory přes resolver, ne jen literály
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav tu funkci, ať vrací správný typ literálu i identifikátoru a správný
 * kód při chybě
 */

/* Získá typ a operand číselné hodnoty nebo identifikátoru. */
static int resolve_numeric_operand(const AstNode *operand,
                                   const GeneratorTypeResolver *resolver,
                                   char *buffer, size_t buffer_size,
                                   DataType *type)
{
    int result;

    if (operand == NULL || buffer == NULL || buffer_size == 0 || type == NULL) {
        return -1;
    }
    if (operand->kind == AST_INT) {
        *type = TYPE_INT;
        return generator_format_int_literal(buffer, buffer_size,
                                            (long long)operand->as.int_literal);
    }
    if (operand->kind == AST_DOUBLE) {
        *type = TYPE_DOUBLE;
        return generator_format_float_literal(buffer, buffer_size,
                                              operand->as.double_literal);
    }
    if (operand->kind != AST_IDENTIFIER || operand->as.identifier == NULL ||
        resolver == NULL || resolver->resolve == NULL) {
        return -1;
    }

    result = resolver->resolve(resolver->context, operand->as.identifier, type,
                               buffer, buffer_size);
    if (result != 0 || (*type != TYPE_INT && *type != TYPE_DOUBLE) ||
        !valid_symbol(buffer)) {
        return -1;
    }
    return 0;
}

/* Vyhledá připravenou pomocnou proměnnou podle výrazu a účelu. */
static AstTempBinding *
find_ast_numeric_temp(Generator *generator, const AstNode *expression,
                      const GeneratorTypeResolver *resolver, int role)
{
    AstTempBinding *bindings;
    GeneratorResolveIdentifier callback =
        resolver == NULL ? NULL : resolver->resolve;
    void *context = resolver == NULL ? NULL : resolver->context;
    size_t i;

    if (generator == NULL || expression == NULL) {
        return NULL;
    }
    bindings = (AstTempBinding *)generator->ast_temp_bindings;
    for (i = 0; i < generator->ast_temp_binding_count; ++i) {
        if (bindings[i].expression == expression &&
            bindings[i].resolver == callback &&
            bindings[i].resolver_context == context &&
            bindings[i].has_numeric_types &&
            bindings[i].numeric_temp_role == role) {
            return &bindings[i];
        }
    }
    return NULL;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav ukládání pomocné proměnné, zohledni její účel, typ a kontext resolveru
 */

/* Vytvoří a uloží novou pomocnou číselnou proměnnou. */
static int add_ast_numeric_temp(Generator *generator, const AstNode *expression,
                                const GeneratorTypeResolver *resolver, int role,
                                DataType result_type)
{
    AstTempBinding *bindings;
    AstTempBinding *binding;
    char temporary[64];
    char operand[256];
    int written;

    if (generator == NULL || expression == NULL ||
        generator->ast_temp_binding_count >=
            generator->ast_temp_binding_capacity ||
        generator_make_temporary(generator, temporary, sizeof(temporary)) !=
            0) {
        return -1;
    }
    written = snprintf(operand, sizeof(operand), "LF@%s", temporary);
    if (written < 0 || (size_t)written >= sizeof(operand) ||
        !valid_variable(operand) ||
        generator_emit_defvar(generator, "LF", temporary) != 0) {
        return -1;
    }

    bindings = (AstTempBinding *)generator->ast_temp_bindings;
    binding = &bindings[generator->ast_temp_binding_count++];
    binding->expression = expression;
    binding->resolver = resolver == NULL ? NULL : resolver->resolve;
    binding->resolver_context = resolver == NULL ? NULL : resolver->context;
    binding->left_type = TYPE_UNKNOWN;
    binding->right_type = TYPE_UNKNOWN;
    binding->left_operand[0] = '\0';
    binding->right_operand[0] = '\0';
    binding->has_numeric_types = 1;
    binding->numeric_temp_role = role;
    binding->result_type = result_type;
    memcpy(binding->operand, operand, (size_t)written + 1);
    return 0;
}

/* Ověří podporovaný aritmetický operátor. */
static int numeric_operator_is_supported(AstOperator op)
{
    return op == AST_OP_ADD || op == AST_OP_SUBTRACT || op == AST_OP_MULTIPLY ||
           op == AST_OP_DIVIDE;
}

/* Určí výsledný typ číselné operace. */
static DataType numeric_expression_result_type(DataType left_type,
                                               DataType right_type)
{
    return left_type == TYPE_DOUBLE || right_type == TYPE_DOUBLE ? TYPE_DOUBLE
                                                                 : TYPE_INT;
}

/* Bezpečně zvýší počet potřebných pomocných proměnných. */
static int increment_numeric_requirement(size_t *count)
{
    if (count == NULL || *count == SIZE_MAX) {
        return -1;
    }
    ++*count;
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav počítání pomocných proměnných i pro vnořené výrazy, unární minus a
 * převody Int na Double
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav funkci, ať správně určuje typ vnořeného výrazu a počet pomocných
 * proměnných
 */

/* Spočítá pomocné proměnné potřebné pro číselný výraz. */
static int count_numeric_requirements(Generator *generator,
                                      const AstNode *expression,
                                      const GeneratorTypeResolver *resolver,
                                      int root, size_t *count,
                                      DataType *result_type)
{
    char left_operand[256];
    DataType left_type;
    DataType right_type;
    DataType current_type;

    if (expression == NULL || count == NULL || result_type == NULL) {
        return -1;
    }
    if (expression->kind == AST_UNARY) {
        if (expression->as.unary.op != AST_OP_NEGATE ||
            count_numeric_requirements(generator, expression->as.unary.operand,
                                       resolver, 0, count, result_type) != 0) {
            return -1;
        }
        if (!root &&
            find_ast_numeric_temp(generator, expression, resolver,
                                  AST_NUMERIC_TEMP_RESULT) == NULL &&
            increment_numeric_requirement(count) != 0) {
            return -1;
        }
        return 0;
    }
    if (expression->kind != AST_BINARY) {
        return resolve_numeric_operand(expression, resolver, left_operand,
                                       sizeof(left_operand), result_type);
    }
    if (!numeric_operator_is_supported(expression->as.binary.op) ||
        count_numeric_requirements(generator, expression->as.binary.left,
                                   resolver, 0, count, &left_type) != 0 ||
        count_numeric_requirements(generator, expression->as.binary.right,
                                   resolver, 0, count, &right_type) != 0) {
        return -1;
    }

    current_type = numeric_expression_result_type(left_type, right_type);
    if (!root &&
        find_ast_numeric_temp(generator, expression, resolver,
                              AST_NUMERIC_TEMP_RESULT) == NULL &&
        increment_numeric_requirement(count) != 0) {
        return -1;
    }
    if (left_type != right_type &&
        find_ast_numeric_temp(generator, expression, resolver,
                              AST_NUMERIC_TEMP_CONVERSION) == NULL &&
        increment_numeric_requirement(count) != 0) {
        return -1;
    }
    *result_type = current_type;
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * doplň do mojí funkce rekurzivní přípravu pomocných proměnných pro
 * mezivýsledky a implicitní převody
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav předávání výsledného typu při rekurzivním zpracování výrazu
 */

/* Rekurzivně připraví proměnné pro číselné podvýrazy. */
static int prepare_numeric_node(Generator *generator, const AstNode *expression,
                                const GeneratorTypeResolver *resolver, int root,
                                DataType *result_type)
{
    char left_operand[256];
    DataType left_type;
    DataType right_type;
    DataType current_type;

    if (expression->kind == AST_UNARY) {
        if (expression->as.unary.op != AST_OP_NEGATE ||
            prepare_numeric_node(generator, expression->as.unary.operand,
                                 resolver, 0, result_type) != 0) {
            return -1;
        }
        if (!root &&
            find_ast_numeric_temp(generator, expression, resolver,
                                  AST_NUMERIC_TEMP_RESULT) == NULL &&
            add_ast_numeric_temp(generator, expression, resolver,
                                 AST_NUMERIC_TEMP_RESULT, *result_type) != 0) {
            return -1;
        }
        return 0;
    }
    if (expression->kind != AST_BINARY) {
        return resolve_numeric_operand(expression, resolver, left_operand,
                                       sizeof(left_operand), result_type);
    }
    if (prepare_numeric_node(generator, expression->as.binary.left, resolver, 0,
                             &left_type) != 0 ||
        prepare_numeric_node(generator, expression->as.binary.right, resolver,
                             0, &right_type) != 0) {
        return -1;
    }
    current_type = numeric_expression_result_type(left_type, right_type);
    if (!root &&
        find_ast_numeric_temp(generator, expression, resolver,
                              AST_NUMERIC_TEMP_RESULT) == NULL &&
        add_ast_numeric_temp(generator, expression, resolver,
                             AST_NUMERIC_TEMP_RESULT, current_type) != 0) {
        return -1;
    }
    if (left_type != right_type &&
        find_ast_numeric_temp(generator, expression, resolver,
                              AST_NUMERIC_TEMP_CONVERSION) == NULL &&
        add_ast_numeric_temp(generator, expression, resolver,
                             AST_NUMERIC_TEMP_CONVERSION, current_type) != 0) {
        return -1;
    }
    *result_type = current_type;
    return 0;
}

/* Připraví číselný výraz s podporou identifikátorů. */
int generator_prepare_ast_numeric_expr_with_resolver(
    Generator *generator, const AstNode *expression,
    const GeneratorTypeResolver *resolver)
{
    size_t required = 0;
    size_t total;
    DataType result_type;

    if (generator == NULL || generator->output == NULL || generator->failed ||
        count_numeric_requirements(generator, expression, resolver, 1,
                                   &required, &result_type) != 0 ||
        required > SIZE_MAX - generator->ast_temp_binding_count) {
        return -1;
    }
    total = generator->ast_temp_binding_count + required;
    if (reserve_ast_temp_bindings(generator, total) != 0 ||
        prepare_numeric_node(generator, expression, resolver, 1,
                             &result_type) != 0) {
        return -1;
    }
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav kontrolu, jestli jsou připravené všechny pomocné proměnné i pro
 * vnořené výrazy a převody
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * zkontroluj návratové hodnoty a oprav výsledný typ při kontrole vnořených
 * výrazů
 */

/* Ověří připravenost všech pomocných číselných proměnných. */
static int validate_numeric_prepared(Generator *generator,
                                     const AstNode *expression,
                                     const GeneratorTypeResolver *resolver,
                                     int root, DataType *result_type)
{
    char operand[256];
    DataType left_type;
    DataType right_type;

    if (expression == NULL || result_type == NULL) {
        return -1;
    }
    if (expression->kind == AST_UNARY) {
        if (expression->as.unary.op != AST_OP_NEGATE ||
            validate_numeric_prepared(generator, expression->as.unary.operand,
                                      resolver, 0, result_type) != 0) {
            return -1;
        }
        if (!root && find_ast_numeric_temp(generator, expression, resolver,
                                           AST_NUMERIC_TEMP_RESULT) == NULL) {
            return -1;
        }
        return 0;
    }
    if (expression->kind != AST_BINARY) {
        return resolve_numeric_operand(expression, resolver, operand,
                                       sizeof(operand), result_type);
    }
    if (!numeric_operator_is_supported(expression->as.binary.op) ||
        validate_numeric_prepared(generator, expression->as.binary.left,
                                  resolver, 0, &left_type) != 0 ||
        validate_numeric_prepared(generator, expression->as.binary.right,
                                  resolver, 0, &right_type) != 0) {
        return -1;
    }
    if (!root && find_ast_numeric_temp(generator, expression, resolver,
                                       AST_NUMERIC_TEMP_RESULT) == NULL) {
        return -1;
    }
    if (left_type != right_type &&
        find_ast_numeric_temp(generator, expression, resolver,
                              AST_NUMERIC_TEMP_CONVERSION) == NULL) {
        return -1;
    }
    *result_type = numeric_expression_result_type(left_type, right_type);
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav mi emit_numeric_node, ať fungují vnořené výrazy, unární minus a
 * smíšené typy, rozhraní neměň
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav emit_numeric_node podle výsledků testů číselných výrazů
 */

/* Rekurzivně vygeneruje číselný výraz a typové konverze. */
static int emit_numeric_node(Generator *generator, const AstNode *expression,
                             const char *destination,
                             const GeneratorTypeResolver *resolver, int root,
                             DataType *result_type)
{
    AstTempBinding *result_binding;
    AstTempBinding *conversion_binding;
    char left_operand[256];
    char right_operand[256];
    DataType left_type;
    DataType right_type;
    const char *left;
    const char *right;
    const char *target = destination;

    if (expression->kind != AST_BINARY && expression->kind != AST_UNARY) {
        return resolve_numeric_operand(expression, resolver,
                                       (char *)destination, 256, result_type);
    }
    if (!root) {
        result_binding = find_ast_numeric_temp(generator, expression, resolver,
                                               AST_NUMERIC_TEMP_RESULT);
        if (result_binding == NULL) {
            return -1;
        }
        target = result_binding->operand;
        strcpy((char *)destination, target);
    }
    if (expression->kind == AST_UNARY) {
        if (expression->as.unary.op != AST_OP_NEGATE ||
            emit_numeric_node(generator, expression->as.unary.operand,
                              left_operand, resolver, 0, result_type) != 0) {
            return -1;
        }
        return generator_emit_sub(generator, target,
                                  *result_type == TYPE_DOUBLE ? "float@0x0p+0"
                                                              : "int@0",
                                  left_operand);
    }
    if (emit_numeric_node(generator, expression->as.binary.left, left_operand,
                          resolver, 0, &left_type) != 0 ||
        emit_numeric_node(generator, expression->as.binary.right, right_operand,
                          resolver, 0, &right_type) != 0) {
        return -1;
    }
    left = left_operand;
    right = right_operand;
    if (left_type != right_type) {
        conversion_binding = find_ast_numeric_temp(
            generator, expression, resolver, AST_NUMERIC_TEMP_CONVERSION);
        if (conversion_binding == NULL) {
            return -1;
        }
        if (left_type == TYPE_INT) {
            if (generator_emit_int2float(generator, conversion_binding->operand,
                                         left) != 0) {
                return -1;
            }
            left = conversion_binding->operand;
        } else {
            if (generator_emit_int2float(generator, conversion_binding->operand,
                                         right) != 0) {
                return -1;
            }
            right = conversion_binding->operand;
        }
    }
    *result_type = numeric_expression_result_type(left_type, right_type);
    if (left_type == TYPE_INT && right_type == TYPE_INT) {
        switch (expression->as.binary.op) {
        case AST_OP_ADD:
            return generator_emit_add(generator, target, left, right);
        case AST_OP_SUBTRACT:
            return generator_emit_sub(generator, target, left, right);
        case AST_OP_MULTIPLY:
            return generator_emit_mul(generator, target, left, right);
        case AST_OP_DIVIDE:
            return generator_emit_idiv(generator, target, left, right);
        default:
            return -1;
        }
    }
    switch (expression->as.binary.op) {
    case AST_OP_ADD:
        return generator_emit_add(generator, target, left, right);
    case AST_OP_SUBTRACT:
        return generator_emit_sub(generator, target, left, right);
    case AST_OP_MULTIPLY:
        return generator_emit_mul(generator, target, left, right);
    case AST_OP_DIVIDE:
        return generator_emit_div(generator, target, left, right);
    default:
        return -1;
    }
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav číselné operace, ať výsledek odpovídá typům operandů, hlavně smíšené
 * typy a dělení
 */

/* Vygeneruje připravený číselný výraz pomocí resolveru. */
int generator_emit_ast_numeric_expr_with_resolver(
    Generator *generator, const AstNode *expression, const char *destination,
    const GeneratorTypeResolver *resolver)
{
    DataType result_type;

    if (generator == NULL || generator->output == NULL || generator->failed ||
        expression == NULL || !valid_variable(destination) ||
        validate_numeric_prepared(generator, expression, resolver, 1,
                                  &result_type) != 0) {
        return -1;
    }

    if (expression->kind != AST_BINARY && expression->kind != AST_UNARY) {
        char operand[256];

        if (resolve_numeric_operand(expression, resolver, operand,
                                    sizeof(operand), &result_type) != 0) {
            return -1;
        }

        return generator_emit_move(generator, destination, operand);
    }

    return emit_numeric_node(generator, expression, destination, resolver, 1,
                             &result_type);
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav přípravu porovnání i pro číselné podvýrazy a připrav proměnnou na
 * případný převod
 */

/* Připraví pomocné proměnné pro porovnání operandů. */
int generator_prepare_ast_comparison_with_resolver(
    Generator *generator, const AstNode *expression,
    const GeneratorTypeResolver *resolver)
{
    char left[256];
    char right[256];
    DataType left_type;
    DataType right_type;
    AstOperator op;
    size_t required = 0;
    size_t total;

    if (generator == NULL || generator->output == NULL || generator->failed ||
        expression == NULL || expression->kind != AST_BINARY) {
        return -1;
    }

    op = expression->as.binary.op;

    if (op != AST_OP_EQUAL && op != AST_OP_NOT_EQUAL && op != AST_OP_LESS &&
        op != AST_OP_LESS_EQUAL && op != AST_OP_GREATER &&
        op != AST_OP_GREATER_EQUAL) {
        return -1;
    }

    if (expression->as.binary.left != NULL &&
        expression->as.binary.right != NULL) {
        int left_string = 0;
        int right_string = 0;

        if (expression->as.binary.left->kind == AST_STRING) {
            left_string = format_ast_string_operand(expression->as.binary.left,
                                                    left, sizeof(left)) == 0;
        } else {
            left_string =
                resolve_string_identifier(expression->as.binary.left, resolver,
                                          left, sizeof(left)) == 0;
        }

        if (expression->as.binary.right->kind == AST_STRING) {
            right_string =
                format_ast_string_operand(expression->as.binary.right, right,
                                          sizeof(right)) == 0;
        } else {
            right_string =
                resolve_string_identifier(expression->as.binary.right, resolver,
                                          right, sizeof(right)) == 0;
        }

        if (left_string || right_string) {
            return left_string && right_string ? 0 : -1;
        }
    }

    if (count_numeric_requirements(generator, expression->as.binary.left,
                                   resolver, 0, &required, &left_type) != 0 ||
        count_numeric_requirements(generator, expression->as.binary.right,
                                   resolver, 0, &required, &right_type) != 0 ||
        required > SIZE_MAX - generator->ast_temp_binding_count) {
        return -1;
    }

    total = generator->ast_temp_binding_count + required;

    if (reserve_ast_temp_bindings(generator, total) != 0 ||
        prepare_numeric_node(generator, expression->as.binary.left, resolver, 0,
                             &left_type) != 0 ||
        prepare_numeric_node(generator, expression->as.binary.right, resolver,
                             0, &right_type) != 0) {
        return -1;
    }

    if (left_type == right_type) {
        return 0;
    }

    if (find_ast_numeric_temp(generator, expression, resolver,
                              AST_NUMERIC_TEMP_CONVERSION) != NULL) {
        return 0;
    }

    if (generator->ast_temp_binding_count == SIZE_MAX ||
        reserve_ast_temp_bindings(generator,
                                  generator->ast_temp_binding_count + 1) != 0) {
        return -1;
    }

    return add_ast_numeric_temp(generator, expression, resolver,
                                AST_NUMERIC_TEMP_CONVERSION, TYPE_BOOLEAN);
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav porovnávání čísel a stringů, typ identifikátoru ber z resolveru
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * posílám výsledky testů, oprav tu funkci, ať funguje porovnávání různých
 * číselných typů
 */

/* Vygeneruje porovnání hodnot s potřebnými konverzemi. */
int generator_emit_ast_comparison_with_resolver(
    Generator *generator, const AstNode *expression, const char *destination,
    const GeneratorTypeResolver *resolver)
{
    char left[256];
    char right[256];
    DataType left_type;
    DataType right_type;
    AstOperator op;
    AstTempBinding *conversion_binding;
    const char *left_operand = left;
    const char *right_operand = right;

    if (generator == NULL || generator->output == NULL || generator->failed ||
        expression == NULL || expression->kind != AST_BINARY ||
        !valid_variable(destination)) {
        return -1;
    }

    op = expression->as.binary.op;

    if (op != AST_OP_EQUAL && op != AST_OP_NOT_EQUAL && op != AST_OP_LESS &&
        op != AST_OP_LESS_EQUAL && op != AST_OP_GREATER &&
        op != AST_OP_GREATER_EQUAL) {
        return -1;
    }

    if (expression->as.binary.left != NULL &&
        expression->as.binary.right != NULL) {
        int left_string = 0;
        int right_string = 0;

        if (expression->as.binary.left->kind == AST_STRING) {
            left_string = format_ast_string_operand(expression->as.binary.left,
                                                    left, sizeof(left)) == 0;
        } else {
            left_string =
                resolve_string_identifier(expression->as.binary.left, resolver,
                                          left, sizeof(left)) == 0;
        }

        if (expression->as.binary.right->kind == AST_STRING) {
            right_string =
                format_ast_string_operand(expression->as.binary.right, right,
                                          sizeof(right)) == 0;
        } else {
            right_string =
                resolve_string_identifier(expression->as.binary.right, resolver,
                                          right, sizeof(right)) == 0;
        }

        if (left_string && right_string) {
            return generator_emit_comparison(generator, op, destination, left,
                                             right);
        }
    }

    if (emit_numeric_node(generator, expression->as.binary.left, left, resolver,
                          0, &left_type) != 0 ||
        emit_numeric_node(generator, expression->as.binary.right, right,
                          resolver, 0, &right_type) != 0) {
        return -1;
    }

    if (left_type != right_type) {
        conversion_binding = find_ast_numeric_temp(
            generator, expression, resolver, AST_NUMERIC_TEMP_CONVERSION);

        if (conversion_binding == NULL) {
            return -1;
        }

        if (left_type == TYPE_INT) {
            if (generator_emit_int2float(generator, conversion_binding->operand,
                                         left) != 0) {
                return -1;
            }
            left_operand = conversion_binding->operand;
        } else {
            if (generator_emit_int2float(generator, conversion_binding->operand,
                                         right) != 0) {
                return -1;
            }
            right_operand = conversion_binding->operand;
        }
    }

    return generator_emit_comparison(generator, op, destination, left_operand,
                                     right_operand);
}

/* Zapíše přiřazení hodnoty instrukcí MOVE. */
int generator_emit_move(Generator *generator, const char *destination,
                        const char *source)
{
    if (!valid_variable(destination) || !valid_symbol(source)) {
        return -1;
    }
    return write_line(generator, "MOVE %s %s", destination, source);
}

/* Zapíše instrukci WRITE pro výpis hodnoty. */
int generator_emit_write(Generator *generator, const char *symbol)
{
    if (!valid_symbol(symbol)) {
        return -1;
    }
    return write_line(generator, "WRITE %s", symbol);
}

/* Zapíše načtení hodnoty ze standardního vstupu. */
int generator_emit_read(Generator *generator, const char *destination,
                        const char *type)
{
    if (!valid_variable(destination) || type == NULL || type[0] == '\0' ||
        (strcmp(type, "int") != 0 && strcmp(type, "float") != 0 &&
         strcmp(type, "string") != 0 && strcmp(type, "bool") != 0)) {
        return -1;
    }
    return write_line(generator, "READ %s %s", destination, type);
}

/* Zapíše instrukci pro získání délky řetězce. */
int generator_emit_strlen(Generator *generator, const char *destination,
                          const char *symbol)
{
    return emit_unary_instruction(generator, "STRLEN", destination, symbol);
}

/* Zapíše spojení dvou řetězců. */
int generator_emit_concat(Generator *generator, const char *destination,
                          const char *left, const char *right)
{
    return emit_binary_instruction(generator, "CONCAT", destination, left,
                                   right);
}

/* Zapíše získání znaku z řetězce podle indexu. */
int generator_emit_getchar(Generator *generator, const char *destination,
                           const char *string_symbol, const char *index_symbol)
{
    return emit_binary_instruction(generator, "GETCHAR", destination,
                                   string_symbol, index_symbol);
}

/* Zapíše převod desetinného čísla na celé číslo. */
int generator_emit_float2int(Generator *generator, const char *destination,
                             const char *symbol)
{
    return emit_unary_instruction(generator, "FLOAT2INT", destination, symbol);
}

/* Zapíše převod číselného kódu na znak. */
int generator_emit_int2char(Generator *generator, const char *destination,
                            const char *symbol)
{
    return emit_unary_instruction(generator, "INT2CHAR", destination, symbol);
}

/* Zapíše získání číselného kódu znaku z řetězce. */
int generator_emit_stri2int(Generator *generator, const char *destination,
                            const char *string_symbol, const char *index_symbol)
{
    return emit_binary_instruction(generator, "STRI2INT", destination,
                                   string_symbol, index_symbol);
}

/* Zapíše převod desetinného čísla na řetězec. */
int generator_emit_float2str(Generator *generator, const char *destination,
                             const char *symbol)
{
    return emit_unary_instruction(generator, "FLOAT2STR", destination, symbol);
}

/* Zapíše převod celého čísla na řetězec. */
int generator_emit_int2str(Generator *generator, const char *destination,
                           const char *symbol)
{
    return emit_unary_instruction(generator, "INT2STR", destination, symbol);
}

/* Zapíše instrukci pro zjištění typu hodnoty. */
int generator_emit_type(Generator *generator, const char *destination,
                        const char *symbol)
{
    return emit_unary_instruction(generator, "TYPE", destination, symbol);
}

/* Zapíše instrukci pro kontrolu celočíselné hodnoty. */
int generator_emit_isint(Generator *generator, const char *destination,
                         const char *symbol)
{
    return emit_unary_instruction(generator, "ISINT", destination, symbol);
}

/* Zapíše nahrazení znaku v řetězci. */
int generator_emit_setchar(Generator *generator, const char *destination,
                           const char *index_symbol,
                           const char *replacement_symbol)
{
    return emit_binary_instruction(generator, "SETCHAR", destination,
                                   index_symbol, replacement_symbol);
}

/* Vygeneruje implementaci vestavěné funkce strLength. */
int generator_emit_builtin_strlen(Generator *generator)
{
    if (generator_emit_label(generator, "%builtin_strLength") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_strlen(generator, "LF@result", "LF@arg0") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        return -1;
    }
    return 0;
}

/* Vygeneruje implementaci vestavěné funkce toInt. */
int generator_emit_builtin_toint(Generator *generator)
{
    if (generator_emit_label(generator, "%builtin_toInt") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_float2int(generator, "LF@result", "LF@arg0") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        return -1;
    }
    return 0;
}

/* Vygeneruje implementaci vestavěné funkce chr. */
int generator_emit_builtin_chr(Generator *generator)
{
    if (generator_emit_label(generator, "%builtin_chr") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_int2char(generator, "LF@result", "LF@arg0") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        return -1;
    }
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav readInt a readDouble, když se načte nil, použij nulu správného typu
 */

/* Vygeneruje čtení číselné hodnoty s náhradní hodnotou při nil. */
static int emit_builtin_read_numeric(Generator *generator,
                                     const char *entry_label,
                                     const char *nil_label,
                                     const char *end_label, const char *type,
                                     const char *default_value)
{
    if (generator_emit_label(generator, entry_label) != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_defvar(generator, "LF", "read_value") != 0 ||
        generator_emit_defvar(generator, "LF", "read_type") != 0 ||
        generator_emit_read(generator, "LF@read_value", type) != 0 ||
        generator_emit_type(generator, "LF@read_type", "LF@read_value") != 0 ||
        generator_emit_jumpifeq(generator, nil_label, "LF@read_type",
                                "string@nil") != 0 ||
        generator_emit_move(generator, "LF@result", "LF@read_value") != 0 ||
        generator_emit_jump(generator, end_label) != 0 ||
        generator_emit_label(generator, nil_label) != 0 ||
        generator_emit_move(generator, "LF@result", default_value) != 0 ||
        generator_emit_label(generator, end_label) != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        return -1;
    }
    return 0;
}

/* Vygeneruje implementaci vestavěné funkce readInt. */
int generator_emit_builtin_readint(Generator *generator)
{
    return emit_builtin_read_numeric(generator, "%builtin_readInt",
                                     "%builtin_readInt_nil",
                                     "%builtin_readInt_end", "int", "int@0");
}

/* Vygeneruje implementaci vestavěné funkce readDouble. */
int generator_emit_builtin_readdouble(Generator *generator)
{
    return emit_builtin_read_numeric(
        generator, "%builtin_readDouble", "%builtin_readDouble_nil",
        "%builtin_readDouble_end", "float", "float@0x0p+0");
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav kontrolu indexu u ord, pokud je mimo rozsah, vrať -1
 */

/* Vygeneruje implementaci vestavěné funkce ord. */
int generator_emit_builtin_ord(Generator *generator)
{
    if (generator_emit_label(generator, "%builtin_ord") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "length") != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_defvar(generator, "LF", "is_valid") != 0 ||
        generator_emit_strlen(generator, "LF@length", "LF@arg0") != 0 ||
        generator_emit_lt(generator, "LF@is_valid", "LF@arg1", "int@0") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_ord_invalid",
                                "LF@is_valid", "bool@true") != 0 ||
        generator_emit_lt(generator, "LF@is_valid", "LF@arg1", "LF@length") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_ord_invalid",
                                "LF@is_valid", "bool@false") != 0 ||
        generator_emit_stri2int(generator, "LF@result", "LF@arg0", "LF@arg1") !=
            0 ||
        generator_emit_jump(generator, "%builtin_ord_end") != 0 ||
        generator_emit_label(generator, "%builtin_ord_invalid") != 0 ||
        generator_emit_move(generator, "LF@result", "int@-1") != 0 ||
        generator_emit_label(generator, "%builtin_ord_end") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        return -1;
    }
    return 0;
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav mi subStr, zkontroluj meze indexů, skládání stringu a ukončení chybou
 * 40
 */

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * oprav subStr, aby prošly testy mezních hodnot a neplatných indexů
 */

/* Vygeneruje implementaci vestavěné funkce subStr. */
int generator_emit_builtin_substr(Generator *generator)
{
    if (generator_emit_label(generator, "%builtin_subStr") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "length") != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_defvar(generator, "LF", "index") != 0 ||
        generator_emit_defvar(generator, "LF", "character") != 0 ||
        generator_emit_defvar(generator, "LF", "condition") != 0 ||
        generator_emit_strlen(generator, "LF@length", "LF@arg0") != 0 ||
        generator_emit_lt(generator, "LF@condition", "LF@arg1", "int@0") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_lt(generator, "LF@condition", "LF@arg2", "int@0") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_gt(generator, "LF@condition", "LF@arg1", "LF@arg2") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_lt(generator, "LF@condition", "LF@arg1", "LF@length") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@false") != 0 ||
        generator_emit_gt(generator, "LF@condition", "LF@arg2", "LF@length") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_move(generator, "LF@result", "string@") != 0 ||
        generator_emit_move(generator, "LF@index", "LF@arg1") != 0 ||
        generator_emit_label(generator, "%builtin_subStr_loop") != 0 ||
        generator_emit_lt(generator, "LF@condition", "LF@index", "LF@arg2") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_end",
                                "LF@condition", "bool@false") != 0 ||
        generator_emit_getchar(generator, "LF@character", "LF@arg0",
                               "LF@index") != 0 ||
        generator_emit_concat(generator, "LF@result", "LF@result",
                              "LF@character") != 0 ||
        generator_emit_add(generator, "LF@index", "LF@index", "int@1") != 0 ||
        generator_emit_jump(generator, "%builtin_subStr_loop") != 0 ||
        generator_emit_label(generator, "%builtin_subStr_end") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0 ||
        generator_emit_label(generator, "%builtin_subStr_error") != 0 ||
        generator_emit_exit(generator, "int@40") != 0) {
        return -1;
    }
    return 0;
}

/* Vygeneruje implementaci vestavěné funkce readLine. */
int generator_emit_builtin_readline(Generator *generator)
{
    if (generator_emit_label(generator, "%builtin_readLine") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_read(generator, "LF@result", "string") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        return -1;
    }
    return 0;
}

/* Zapíše výpis řetězce s escapováním speciálních znaků. */
int generator_emit_write_string(Generator *generator, const char *value,
                                size_t length)
{
    if (generator == NULL || generator->output == NULL || value == NULL ||
        generator->failed || fputs("WRITE ", generator->output) == EOF) {
        if (generator != NULL) {
            generator->failed = 1;
        }
        return -1;
    }
    if (emit_string_operand(generator, value, length) != 0 ||
        fputc('\n', generator->output) == EOF) {
        generator->failed = 1;
        return -1;
    }
    return 0;
}

/* Zapíše ukončení programu s platným návratovým kódem. */
int generator_emit_exit(Generator *generator, const char *symbol)
{
    const char *value;
    long long number;

    if (symbol == NULL || strncmp(symbol, "int@", 4) != 0 ||
        !valid_integer_constant(symbol + 4, &number)) {
        return -1;
    }
    value = symbol + 4;
    if (value[0] == '\0' || number < 0 || number > 49) {
        return -1;
    }
    return write_line(generator, "EXIT %s", symbol);
}

/* Zapíše řetězcovou konstantu ve formátu IFJcode26. */
int generator_emit_string_constant(Generator *generator, const char *value,
                                   size_t length)
{
    return emit_string_operand(generator, value, length);
}

/* Naformátuje celočíselný literál pro cílový jazyk. */
int generator_format_int_literal(char *buffer, size_t buffer_size,
                                 long long value)
{
    int written;

    if (buffer == NULL || buffer_size == 0) {
        return -1;
    }
    written = snprintf(buffer, buffer_size, "int@%lld", value);
    return written < 0 || (size_t)written >= buffer_size ? -1 : 0;
}

/* Naformátuje desetinný literál v hexadecimálním tvaru. */
int generator_format_float_literal(char *buffer, size_t buffer_size,
                                   double value)
{
    int written;

    if (buffer == NULL || buffer_size == 0) {
        return -1;
    }
    written = snprintf(buffer, buffer_size, "float@%a", value);
    return written < 0 || (size_t)written >= buffer_size ? -1 : 0;
}

/* Zapíše instrukci pro sčítání. */
int generator_emit_add(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "ADD", destination, left, right);
}

/* Zapíše instrukci pro odčítání. */
int generator_emit_sub(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "SUB", destination, left, right);
}

/* Zapíše instrukci pro násobení. */
int generator_emit_mul(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "MUL", destination, left, right);
}

/* Zapíše instrukci pro celočíselné dělení. */
int generator_emit_idiv(Generator *generator, const char *destination,
                        const char *left, const char *right)
{
    return emit_binary_instruction(generator, "IDIV", destination, left, right);
}

/* Zapíše instrukci pro desetinné dělení. */
int generator_emit_div(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "DIV", destination, left, right);
}

/* Zapíše převod celého čísla na desetinné. */
int generator_emit_int2float(Generator *generator, const char *destination,
                             const char *source)
{
    if (!valid_variable(destination) || !valid_symbol(source)) {
        return -1;
    }
    return write_line(generator, "INT2FLOAT %s %s", destination, source);
}

/* Zapíše porovnání menší než. */
int generator_emit_lt(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "LT", destination, left, right);
}

/* Zapíše porovnání větší než. */
int generator_emit_gt(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "GT", destination, left, right);
}

/* Zapíše porovnání rovnosti operandů. */
int generator_emit_eq(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "EQ", destination, left, right);
}

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav generování !=, <= a >= pomocí instrukcí EQ, LT, GT a NOT
 */

/* Vygeneruje zvolený relační operátor. */
int generator_emit_comparison(Generator *generator, AstOperator op,
                              const char *destination, const char *left,
                              const char *right)
{
    int result;

    if (!valid_variable(destination) || !valid_symbol(left) ||
        !valid_symbol(right)) {
        return -1;
    }

    switch (op) {
    case AST_OP_EQUAL:
        return generator_emit_eq(generator, destination, left, right);

    case AST_OP_NOT_EQUAL:
        result = generator_emit_eq(generator, destination, left, right);
        break;

    case AST_OP_LESS:
        return generator_emit_lt(generator, destination, left, right);

    case AST_OP_LESS_EQUAL:
        result = generator_emit_gt(generator, destination, left, right);
        break;

    case AST_OP_GREATER:
        return generator_emit_gt(generator, destination, left, right);

    case AST_OP_GREATER_EQUAL:
        result = generator_emit_lt(generator, destination, left, right);
        break;

    default:
        return -1;
    }

    if (result != 0) {
        return -1;
    }

    return generator_emit_not(generator, destination, destination);
}

/* Zapíše logickou negaci. */
int generator_emit_not(Generator *generator, const char *destination,
                       const char *source)
{
    return emit_unary_instruction(generator, "NOT", destination, source);
}

/* Zapíše logický součin dvou operandů. */
int generator_emit_and(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "AND", destination, left, right);
}

/* Zapíše logický součet dvou operandů. */
int generator_emit_or(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "OR", destination, left, right);
}

/* Zapíše definici návěští. */
int generator_emit_label(Generator *generator, const char *label)
{
    return emit_jump_instruction(generator, "LABEL", label);
}

/* Zapíše nepodmíněný skok na návěští. */
int generator_emit_jump(Generator *generator, const char *label)
{
    return emit_jump_instruction(generator, "JUMP", label);
}

/* Zapíše podmíněný skok při rovnosti operandů. */
int generator_emit_jumpifeq(Generator *generator, const char *label,
                            const char *left, const char *right)
{
    return emit_conditional_jump(generator, "JUMPIFEQ", label, left, right);
}

/* Zapíše podmíněný skok při nerovnosti operandů. */
int generator_emit_jumpifneq(Generator *generator, const char *label,
                             const char *left, const char *right)
{
    return emit_conditional_jump(generator, "JUMPIFNEQ", label, left, right);
}

/* Vytvoří návěští a začátek konstrukce if. */
int generator_emit_if_begin(Generator *generator, const char *condition,
                            char *else_label, size_t else_label_size,
                            char *end_label, size_t end_label_size)
{
    if (generator_make_label(generator, else_label, else_label_size) != 0 ||
        generator_make_label(generator, end_label, end_label_size) != 0) {
        return -1;
    }
    return generator_emit_jumpifeq(generator, else_label, condition,
                                   "bool@false");
}

/* Ukončí větev if a začne větev else. */
int generator_emit_if_else(Generator *generator, const char *else_label,
                           const char *end_label)
{
    if (generator_emit_jump(generator, end_label) != 0) {
        return -1;
    }
    return generator_emit_label(generator, else_label);
}

/* Zapíše koncové návěští konstrukce if. */
int generator_emit_if_end(Generator *generator, const char *end_label)
{
    return generator_emit_label(generator, end_label);
}

/* Připraví začátek cyklu while a jeho návěští. */
int generator_emit_while_begin(Generator *generator, char *start_label,
                               size_t start_label_size, char *end_label,
                               size_t end_label_size)
{
    if (generator_make_label(generator, start_label, start_label_size) != 0 ||
        generator_make_label(generator, end_label, end_label_size) != 0) {
        return -1;
    }
    return generator_emit_label(generator, start_label);
}

/* Zapíše kontrolu podmínky cyklu while. */
int generator_emit_while_condition(Generator *generator, const char *condition,
                                   const char *end_label)
{
    return generator_emit_jumpifeq(generator, end_label, condition,
                                   "bool@false");
}

/* Zapíše návrat na začátek cyklu a koncové návěští. */
int generator_emit_while_end(Generator *generator, const char *start_label,
                             const char *end_label)
{
    if (generator_emit_jump(generator, start_label) != 0) {
        return -1;
    }
    return generator_emit_label(generator, end_label);
}

/* Zapíše vytvoření dočasného rámce. */
int generator_emit_createframe(Generator *generator)
{
    return write_line(generator, "CREATEFRAME");
}

/* Zapíše aktivování nového lokálního rámce. */
int generator_emit_pushframe(Generator *generator)
{
    return write_line(generator, "PUSHFRAME");
}

/* Zapíše návrat z lokálního rámce. */
int generator_emit_popframe(Generator *generator)
{
    return write_line(generator, "POPFRAME");
}

/* Zapíše volání funkce podle návěští. */
int generator_emit_call(Generator *generator, const char *label)
{
    return emit_jump_instruction(generator, "CALL", label);
}

/* Zapíše návrat z funkce. */
int generator_emit_return(Generator *generator)
{
    return write_line(generator, "RETURN");
}

/* Zapíše uložení hodnoty na zásobník. */
int generator_emit_pushs(Generator *generator, const char *symbol)
{
    if (!valid_symbol(symbol)) {
        return -1;
    }
    return write_line(generator, "PUSHS %s", symbol);
}

/* Zapíše vybrání hodnoty ze zásobníku. */
int generator_emit_pops(Generator *generator, const char *destination)
{
    if (!valid_variable(destination)) {
        return -1;
    }
    return write_line(generator, "POPS %s", destination);
}

/* Vytvoří jedinečný název dočasné proměnné. */
int generator_make_temporary(Generator *generator, char *buffer,
                             size_t buffer_size)
{
    if (generator == NULL || generator->failed) {
        return -1;
    }
    return make_name("%tmp", generator->temporary_counter++, buffer,
                     buffer_size);
}

/* Vytvoří jedinečný název návěští. */
int generator_make_label(Generator *generator, char *buffer, size_t buffer_size)
{
    if (generator == NULL || generator->failed) {
        return -1;
    }
    return make_name("%label", generator->label_counter++, buffer, buffer_size);
}
