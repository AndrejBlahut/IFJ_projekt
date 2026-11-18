#include "generator.h"

#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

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

static int valid_frame(const char *frame)
{
    return frame != NULL && (strcmp(frame, "GF") == 0 ||
                             strcmp(frame, "LF") == 0 ||
                             strcmp(frame, "TF") == 0);
}

static int valid_name_character(unsigned char character, int first)
{
    int is_letter = (character >= 'A' && character <= 'Z') ||
                    (character >= 'a' && character <= 'z');
    int is_digit = character >= '0' && character <= '9';
    int is_special = strchr("_-$&%*!?", character) != NULL;

    return is_letter || (!first && is_digit) || is_special;
}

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

static int valid_label(const char *label)
{
    return valid_variable_name(label);
}

static int valid_variable(const char *variable)
{
    const char *separator;

    if (variable == NULL) {
        return 0;
    }
    separator = strchr(variable, '@');
    if (separator == NULL || separator - variable != 2 ||
        (strncmp(variable, "GF@", 3) != 0 &&
         strncmp(variable, "LF@", 3) != 0 &&
         strncmp(variable, "TF@", 3) != 0) ||
        !valid_variable_name(separator + 1)) {
        return 0;
    }
    return 1;
}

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

static int emit_binary_instruction(Generator *generator, const char *opcode,
                                   const char *destination, const char *left,
                                   const char *right)
{
    if (opcode == NULL || !valid_variable(destination) ||
        !valid_symbol(left) || !valid_symbol(right)) {
        return -1;
    }
    return write_line(generator, "%s %s %s %s", opcode, destination, left,
                      right);
}

static int emit_unary_instruction(Generator *generator, const char *opcode,
                                  const char *destination, const char *source)
{
    if (opcode == NULL || !valid_variable(destination) ||
        !valid_symbol(source)) {
        return -1;
    }
    return write_line(generator, "%s %s %s", opcode, destination, source);
}

static int emit_jump_instruction(Generator *generator, const char *opcode,
                                 const char *label)
{
    if (opcode == NULL || !valid_label(label)) {
        return -1;
    }
    return write_line(generator, "%s %s", opcode, label);
}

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

int generator_init(Generator *generator, FILE *output)
{
    if (generator == NULL || output == NULL) {
        return -1;
    }
    generator->output = output;
    generator->label_counter = 0;
    generator->temporary_counter = 0;
    generator->failed = 0;
    return 0;
}

int generator_emit_header(Generator *generator)
{
    return write_line(generator, ".IFJcode26");
}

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

int generator_emit_move(Generator *generator, const char *destination,
                        const char *source)
{
    if (!valid_variable(destination) || !valid_symbol(source)) {
        return -1;
    }
    return write_line(generator, "MOVE %s %s", destination, source);
}

int generator_emit_write(Generator *generator, const char *symbol)
{
    if (!valid_symbol(symbol)) {
        return -1;
    }
    return write_line(generator, "WRITE %s", symbol);
}

/* AI-generated: Emits READ with one of the four IFJcode26 input types. */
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

/* AI-generated: Emits the basic IFJcode26 string instructions. */
int generator_emit_strlen(Generator *generator, const char *destination,
                          const char *symbol)
{
    return emit_unary_instruction(generator, "STRLEN", destination, symbol);
}

int generator_emit_concat(Generator *generator, const char *destination,
                          const char *left, const char *right)
{
    return emit_binary_instruction(generator, "CONCAT", destination, left,
                                   right);
}

int generator_emit_getchar(Generator *generator, const char *destination,
                           const char *string_symbol,
                           const char *index_symbol)
{
    return emit_binary_instruction(generator, "GETCHAR", destination,
                                   string_symbol, index_symbol);
}

/* AI-generated: Emits scalar conversion and character instructions. */
int generator_emit_float2int(Generator *generator, const char *destination,
                             const char *symbol)
{
    return emit_unary_instruction(generator, "FLOAT2INT", destination,
                                  symbol);
}

int generator_emit_int2char(Generator *generator, const char *destination,
                            const char *symbol)
{
    return emit_unary_instruction(generator, "INT2CHAR", destination, symbol);
}

int generator_emit_stri2int(Generator *generator, const char *destination,
                            const char *string_symbol,
                            const char *index_symbol)
{
    return emit_binary_instruction(generator, "STRI2INT", destination,
                                   string_symbol, index_symbol);
}

int generator_emit_float2str(Generator *generator, const char *destination,
                             const char *symbol)
{
    return emit_unary_instruction(generator, "FLOAT2STR", destination,
                                  symbol);
}

int generator_emit_int2str(Generator *generator, const char *destination,
                           const char *symbol)
{
    return emit_unary_instruction(generator, "INT2STR", destination, symbol);
}

/* AI-generated: Emits type inspection and string mutation instructions. */
int generator_emit_type(Generator *generator, const char *destination,
                        const char *symbol)
{
    return emit_unary_instruction(generator, "TYPE", destination, symbol);
}

int generator_emit_isint(Generator *generator, const char *destination,
                         const char *symbol)
{
    return emit_unary_instruction(generator, "ISINT", destination, symbol);
}

int generator_emit_setchar(Generator *generator, const char *destination,
                           const char *index_symbol,
                           const char *replacement_symbol)
{
    return emit_binary_instruction(generator, "SETCHAR", destination,
                                   index_symbol, replacement_symbol);
}

/* AI-generated: Emits the complete callable strLength builtin routine. */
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

/* AI-generated: Emits the complete callable toInt builtin routine. */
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

/* AI-generated: Emits the complete callable chr builtin routine. */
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

/* AI-generated: Emits a numeric input builtin with nil fallback handling. */
static int emit_builtin_read_numeric(Generator *generator,
                                     const char *entry_label,
                                     const char *nil_label,
                                     const char *end_label,
                                     const char *type,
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

/* AI-generated: Emits the complete callable readInt builtin routine. */
int generator_emit_builtin_readint(Generator *generator)
{
    return emit_builtin_read_numeric(
        generator, "%builtin_readInt", "%builtin_readInt_nil",
        "%builtin_readInt_end", "int", "int@0");
}

/* AI-generated: Emits the complete callable readDouble builtin routine. */
int generator_emit_builtin_readdouble(Generator *generator)
{
    return emit_builtin_read_numeric(
        generator, "%builtin_readDouble", "%builtin_readDouble_nil",
        "%builtin_readDouble_end", "float", "float@0x0p+0");
}

/* AI-generated: Emits the complete callable ord builtin routine. */
int generator_emit_builtin_ord(Generator *generator)
{
    if (generator_emit_label(generator, "%builtin_ord") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "length") != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_defvar(generator, "LF", "is_valid") != 0 ||
        generator_emit_strlen(generator, "LF@length", "LF@arg0") != 0 ||
        generator_emit_lt(generator, "LF@is_valid", "LF@arg1", "int@0") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_ord_invalid",
                                "LF@is_valid", "bool@true") != 0 ||
        generator_emit_lt(generator, "LF@is_valid", "LF@arg1",
                          "LF@length") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_ord_invalid",
                                "LF@is_valid", "bool@false") != 0 ||
        generator_emit_stri2int(generator, "LF@result", "LF@arg0",
                                "LF@arg1") != 0 ||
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

/* AI-generated: Emits the complete callable subStr builtin routine. */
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
        generator_emit_lt(generator, "LF@condition", "LF@arg1", "int@0") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_lt(generator, "LF@condition", "LF@arg2", "int@0") !=
            0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_gt(generator, "LF@condition", "LF@arg1",
                          "LF@arg2") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_lt(generator, "LF@condition", "LF@arg1",
                          "LF@length") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@false") != 0 ||
        generator_emit_gt(generator, "LF@condition", "LF@arg2",
                          "LF@length") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_error",
                                "LF@condition", "bool@true") != 0 ||
        generator_emit_move(generator, "LF@result", "string@") != 0 ||
        generator_emit_move(generator, "LF@index", "LF@arg1") != 0 ||
        generator_emit_label(generator, "%builtin_subStr_loop") != 0 ||
        generator_emit_lt(generator, "LF@condition", "LF@index",
                          "LF@arg2") != 0 ||
        generator_emit_jumpifeq(generator, "%builtin_subStr_end",
                                "LF@condition", "bool@false") != 0 ||
        generator_emit_getchar(generator, "LF@character", "LF@arg0",
                               "LF@index") != 0 ||
        generator_emit_concat(generator, "LF@result", "LF@result",
                              "LF@character") != 0 ||
        generator_emit_add(generator, "LF@index", "LF@index", "int@1") !=
            0 ||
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

/* AI-generated: Emits the complete callable readLine builtin routine. */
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

int generator_emit_write_string(Generator *generator, const char *value,
                                size_t length)
{
    if (generator == NULL || generator->output == NULL || value == NULL ||
        generator->failed || fputs("WRITE string@", generator->output) == EOF) {
        if (generator != NULL) {
            generator->failed = 1;
        }
        return -1;
    }
    if (write_string_payload(generator, value, length) != 0 ||
        fputc('\n', generator->output) == EOF) {
        generator->failed = 1;
        return -1;
    }
    return 0;
}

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

int generator_emit_string_constant(Generator *generator, const char *value,
                                   size_t length)
{
    if (generator == NULL || generator->output == NULL || value == NULL ||
        generator->failed) {
        return -1;
    }
    if (fputs("string@", generator->output) == EOF) {
        generator->failed = 1;
        return -1;
    }
    return write_string_payload(generator, value, length);
}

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

int generator_emit_add(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "ADD", destination, left, right);
}

int generator_emit_sub(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "SUB", destination, left, right);
}

int generator_emit_mul(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "MUL", destination, left, right);
}

int generator_emit_idiv(Generator *generator, const char *destination,
                        const char *left, const char *right)
{
    return emit_binary_instruction(generator, "IDIV", destination, left,
                                   right);
}

int generator_emit_div(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "DIV", destination, left, right);
}

int generator_emit_int2float(Generator *generator, const char *destination,
                             const char *source)
{
    if (!valid_variable(destination) || !valid_symbol(source)) {
        return -1;
    }
    return write_line(generator, "INT2FLOAT %s %s", destination, source);
}

int generator_emit_lt(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "LT", destination, left, right);
}

int generator_emit_gt(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "GT", destination, left, right);
}

int generator_emit_eq(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "EQ", destination, left, right);
}

int generator_emit_not(Generator *generator, const char *destination,
                       const char *source)
{
    return emit_unary_instruction(generator, "NOT", destination, source);
}

int generator_emit_and(Generator *generator, const char *destination,
                       const char *left, const char *right)
{
    return emit_binary_instruction(generator, "AND", destination, left, right);
}

int generator_emit_or(Generator *generator, const char *destination,
                      const char *left, const char *right)
{
    return emit_binary_instruction(generator, "OR", destination, left, right);
}

int generator_emit_label(Generator *generator, const char *label)
{
    return emit_jump_instruction(generator, "LABEL", label);
}

int generator_emit_jump(Generator *generator, const char *label)
{
    return emit_jump_instruction(generator, "JUMP", label);
}

int generator_emit_jumpifeq(Generator *generator, const char *label,
                            const char *left, const char *right)
{
    return emit_conditional_jump(generator, "JUMPIFEQ", label, left, right);
}

int generator_emit_jumpifneq(Generator *generator, const char *label,
                             const char *left, const char *right)
{
    return emit_conditional_jump(generator, "JUMPIFNEQ", label, left, right);
}

/* AI-generated: Simple helpers for structured control-flow tests. */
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

int generator_emit_if_else(Generator *generator, const char *else_label,
                           const char *end_label)
{
    if (generator_emit_jump(generator, end_label) != 0) {
        return -1;
    }
    return generator_emit_label(generator, else_label);
}

int generator_emit_if_end(Generator *generator, const char *end_label)
{
    return generator_emit_label(generator, end_label);
}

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

int generator_emit_while_condition(Generator *generator,
                                   const char *condition,
                                   const char *end_label)
{
    return generator_emit_jumpifeq(generator, end_label, condition,
                                   "bool@false");
}

int generator_emit_while_end(Generator *generator, const char *start_label,
                             const char *end_label)
{
    if (generator_emit_jump(generator, start_label) != 0) {
        return -1;
    }
    return generator_emit_label(generator, end_label);
}

int generator_emit_createframe(Generator *generator)
{
    return write_line(generator, "CREATEFRAME");
}

int generator_emit_pushframe(Generator *generator)
{
    return write_line(generator, "PUSHFRAME");
}

int generator_emit_popframe(Generator *generator)
{
    return write_line(generator, "POPFRAME");
}

int generator_emit_call(Generator *generator, const char *label)
{
    return emit_jump_instruction(generator, "CALL", label);
}

int generator_emit_return(Generator *generator)
{
    return write_line(generator, "RETURN");
}

int generator_emit_pushs(Generator *generator, const char *symbol)
{
    if (!valid_symbol(symbol)) {
        return -1;
    }
    return write_line(generator, "PUSHS %s", symbol);
}

int generator_emit_pops(Generator *generator, const char *destination)
{
    if (!valid_variable(destination)) {
        return -1;
    }
    return write_line(generator, "POPS %s", destination);
}

int generator_make_temporary(Generator *generator, char *buffer,
                             size_t buffer_size)
{
    if (generator == NULL || generator->failed) {
        return -1;
    }
    return make_name("%tmp", generator->temporary_counter++, buffer,
                     buffer_size);
}

int generator_make_label(Generator *generator, char *buffer, size_t buffer_size)
{
    if (generator == NULL || generator->failed) {
        return -1;
    }
    return make_name("%label", generator->label_counter++, buffer,
                     buffer_size);
}
