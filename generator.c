#include "generator.h"

#include <stdarg.h>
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

static int valid_variable(const char *variable)
{
    const char *separator;

    if (!valid_token(variable)) {
        return 0;
    }
    separator = strchr(variable, '@');
    if (separator == NULL || separator == variable || separator[1] == '\0') {
        return 0;
    }
    if (strncmp(variable, "GF@", 3) != 0 &&
        strncmp(variable, "LF@", 3) != 0 &&
        strncmp(variable, "TF@", 3) != 0) {
        return 0;
    }
    return strchr(separator + 1, '@') == NULL;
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

    if (frame == NULL || name == NULL ||
        (strcmp(frame, "GF") != 0 && strcmp(frame, "LF") != 0 &&
         strcmp(frame, "TF") != 0)) {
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
    if (!valid_variable(destination) || !valid_token(source)) {
        return -1;
    }
    return write_line(generator, "MOVE %s %s", destination, source);
}

int generator_emit_write(Generator *generator, const char *symbol)
{
    if (!valid_token(symbol)) {
        return -1;
    }
    return write_line(generator, "WRITE %s", symbol);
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
    if (!valid_token(symbol)) {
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
