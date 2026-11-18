#include "../generator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fail(const char *message)
{
    fprintf(stderr, "test_generator: %s\n", message);
    exit(EXIT_FAILURE);
}

static void expect_text(FILE *file, const char *expected)
{
    char buffer[1024];
    size_t length;

    if (fseek(file, 0, SEEK_SET) != 0) {
        fail("fseek selhal");
    }
    length = fread(buffer, 1, sizeof(buffer) - 1, file);
    if (ferror(file)) {
        fail("fread selhal");
    }
    buffer[length] = '\0';
    if (strcmp(buffer, expected) != 0) {
        fprintf(stderr, "Ocekavano:\n%s\nZiskano:\n%s\n", expected, buffer);
        fail("vygenerovany text neodpovida");
    }
}

static void expect_failure(int result, const char *message)
{
    if (result == 0) {
        fail(message);
    }
}

/* AI-generated: Builds the recursive factorial program for tests and export. */
static int emit_factorial_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "n") != 0 ||
        generator_emit_move(generator, "TF@n", "int@5") != 0 ||
        generator_emit_call(generator, "factorial") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_label(generator, "factorial") != 0 ||
        generator_emit_pushframe(generator) != 0 ||
        generator_emit_defvar(generator, "LF", "result") != 0 ||
        generator_emit_defvar(generator, "LF", "next_n") != 0 ||
        generator_emit_defvar(generator, "LF", "recursive_result") != 0 ||
        generator_emit_jumpifeq(generator, "factorial_base", "LF@n",
                                "int@0") != 0 ||
        generator_emit_sub(generator, "LF@next_n", "LF@n", "int@1") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "n") != 0 ||
        generator_emit_move(generator, "TF@n", "LF@next_n") != 0 ||
        generator_emit_call(generator, "factorial") != 0 ||
        generator_emit_pops(generator, "LF@recursive_result") != 0 ||
        generator_emit_mul(generator, "LF@result", "LF@n",
                           "LF@recursive_result") != 0 ||
        generator_emit_jump(generator, "factorial_end") != 0 ||
        generator_emit_label(generator, "factorial_base") != 0 ||
        generator_emit_move(generator, "LF@result", "int@1") != 0 ||
        generator_emit_label(generator, "factorial_end") != 0 ||
        generator_emit_pushs(generator, "LF@result") != 0 ||
        generator_emit_popframe(generator) != 0 ||
        generator_emit_return(generator) != 0) {
        return -1;
    }

    return 0;
}

/* AI-generated: Exports the generated factorial program to a requested path. */
static int export_factorial_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_factorial_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds a small while program for tests and export. */
static int emit_while_program(Generator *generator)
{
    char start_label[32];
    char end_label[32];

    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "i") != 0 ||
        generator_emit_defvar(generator, "GF", "condition") != 0 ||
        generator_emit_move(generator, "GF@i", "int@0") != 0 ||
        generator_emit_while_begin(generator, start_label,
                                    sizeof(start_label), end_label,
                                    sizeof(end_label)) != 0 ||
        generator_emit_lt(generator, "GF@condition", "GF@i", "int@3") !=
            0 ||
        generator_emit_while_condition(generator, "GF@condition",
                                       end_label) != 0 ||
        generator_emit_write(generator, "GF@i") != 0 ||
        generator_emit_add(generator, "GF@i", "GF@i", "int@1") != 0 ||
        generator_emit_while_end(generator, start_label, end_label) != 0 ||
        generator_emit_exit(generator, "int@0") != 0) {
        return -1;
    }

    return 0;
}

/* AI-generated: Exports the generated while program to a requested path. */
static int export_while_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_while_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds a complete strLength call and builtin routine. */
static int emit_strlength_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_move(generator, "TF@arg0", "string@hello") != 0 ||
        generator_emit_call(generator, "%builtin_strLength") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_strlen(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports the generated strLength program to a requested path. */
static int export_strlength_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_strlength_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds a complete toInt call and builtin routine. */
static int emit_toint_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_move(generator, "TF@arg0", "float@0x1.cp+1") != 0 ||
        generator_emit_call(generator, "%builtin_toInt") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_toint(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports the generated toInt program to a requested path. */
static int export_toint_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_toint_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds a complete chr call and builtin routine. */
static int emit_chr_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_move(generator, "TF@arg0", "int@65") != 0 ||
        generator_emit_call(generator, "%builtin_chr") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_chr(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports the generated chr program to a requested path. */
static int export_chr_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_chr_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds a complete readInt call and builtin routine. */
static int emit_readint_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_call(generator, "%builtin_readInt") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_readint(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports the generated readInt program to a requested path. */
static int export_readint_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_readint_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds a complete readDouble call and builtin routine. */
static int emit_readdouble_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_call(generator, "%builtin_readDouble") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_readdouble(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports the generated readDouble program to a requested path. */
static int export_readdouble_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_readdouble_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds calls covering valid and invalid ord indexes. */
static int emit_ord_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_defvar(generator, "TF", "arg1") != 0 ||
        generator_emit_move(generator, "TF@arg0", "string@ABC") != 0 ||
        generator_emit_move(generator, "TF@arg1", "int@1") != 0 ||
        generator_emit_call(generator, "%builtin_ord") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_defvar(generator, "TF", "arg1") != 0 ||
        generator_emit_move(generator, "TF@arg0", "string@ABC") != 0 ||
        generator_emit_move(generator, "TF@arg1", "int@-1") != 0 ||
        generator_emit_call(generator, "%builtin_ord") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_defvar(generator, "TF", "arg1") != 0 ||
        generator_emit_move(generator, "TF@arg0", "string@ABC") != 0 ||
        generator_emit_move(generator, "TF@arg1", "int@3") != 0 ||
        generator_emit_call(generator, "%builtin_ord") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_defvar(generator, "TF", "arg1") != 0 ||
        generator_emit_move(generator, "TF@arg0", "string@") != 0 ||
        generator_emit_move(generator, "TF@arg1", "int@0") != 0 ||
        generator_emit_call(generator, "%builtin_ord") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_ord(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports the generated ord program to a requested path. */
static int export_ord_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_ord_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Resolves a named subStr runtime scenario. */
static int get_substr_scenario(const char *scenario, const char **value,
                               long long *start, long long *end)
{
    if (scenario == NULL || value == NULL || start == NULL || end == NULL) {
        return -1;
    }
    if (strcmp(scenario, "basic") == 0) {
        *value = "string@abcdef";
        *start = 1;
        *end = 4;
    } else if (strcmp(scenario, "full") == 0) {
        *value = "string@abcdef";
        *start = 0;
        *end = 6;
    } else if (strcmp(scenario, "empty_middle") == 0) {
        *value = "string@abcdef";
        *start = 2;
        *end = 2;
    } else if (strcmp(scenario, "empty_start") == 0) {
        *value = "string@abcdef";
        *start = 0;
        *end = 0;
    } else if (strcmp(scenario, "empty_input") == 0) {
        *value = "string@";
        *start = 0;
        *end = 0;
    } else if (strcmp(scenario, "negative_start") == 0) {
        *value = "string@abc";
        *start = -1;
        *end = 2;
    } else if (strcmp(scenario, "negative_end") == 0) {
        *value = "string@abc";
        *start = 0;
        *end = -1;
    } else if (strcmp(scenario, "reversed") == 0) {
        *value = "string@abc";
        *start = 2;
        *end = 1;
    } else if (strcmp(scenario, "start_at_length") == 0) {
        *value = "string@abc";
        *start = 3;
        *end = 3;
    } else if (strcmp(scenario, "end_past_length") == 0) {
        *value = "string@abc";
        *start = 0;
        *end = 4;
    } else {
        return -1;
    }
    return 0;
}

/* AI-generated: Checks whether a subStr export scenario is supported. */
static int is_substr_scenario(const char *scenario)
{
    const char *value;
    long long start;
    long long end;

    return get_substr_scenario(scenario, &value, &start, &end) == 0;
}

/* AI-generated: Builds a complete subStr call for one named scenario. */
static int emit_substr_program(Generator *generator, const char *scenario)
{
    const char *value;
    long long start;
    long long end;
    char start_literal[64];
    char end_literal[64];

    if (generator == NULL ||
        get_substr_scenario(scenario, &value, &start, &end) != 0 ||
        generator_format_int_literal(start_literal, sizeof(start_literal),
                                     start) != 0 ||
        generator_format_int_literal(end_literal, sizeof(end_literal), end) !=
            0 ||
        generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_defvar(generator, "TF", "arg0") != 0 ||
        generator_emit_defvar(generator, "TF", "arg1") != 0 ||
        generator_emit_defvar(generator, "TF", "arg2") != 0 ||
        generator_emit_move(generator, "TF@arg0", value) != 0 ||
        generator_emit_move(generator, "TF@arg1", start_literal) != 0 ||
        generator_emit_move(generator, "TF@arg2", end_literal) != 0 ||
        generator_emit_call(generator, "%builtin_subStr") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_substr(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports one generated subStr scenario to a requested path. */
static int export_substr_program(const char *path, const char *scenario)
{
    const char *value;
    long long start;
    long long end;
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0' ||
        get_substr_scenario(scenario, &value, &start, &end) != 0) {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_substr_program(&generator, scenario);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

/* AI-generated: Builds a complete readLine call and builtin routine. */
static int emit_readline_program(Generator *generator)
{
    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "result") != 0 ||
        generator_emit_createframe(generator) != 0 ||
        generator_emit_call(generator, "%builtin_readLine") != 0 ||
        generator_emit_pops(generator, "GF@result") != 0 ||
        generator_emit_write(generator, "GF@result") != 0 ||
        generator_emit_exit(generator, "int@0") != 0 ||
        generator_emit_builtin_readline(generator) != 0) {
        return -1;
    }
    return 0;
}

/* AI-generated: Exports the generated readLine program to a requested path. */
static int export_readline_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0') {
        return -1;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        return -1;
    }

    result = generator_init(&generator, file);
    if (result == 0) {
        result = emit_readline_program(&generator);
    }
    if (fclose(file) != 0) {
        result = -1;
    }

    return result;
}

int main(int argc, char **argv)
{
    static const char expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "MOVE GF@result int@2\n"
        "WRITE GF@result\n"
        "WRITE string@\\010\n"
        "EXIT int@0\n";
    static const char read_expected[] =
        "READ GF@a int\n"
        "READ LF@b float\n"
        "READ TF@c string\n"
        "READ GF@flag bool\n";
    static const char string_instruction_expected[] =
        "STRLEN GF@length string@hello\n"
        "CONCAT LF@result string@hello string@world\n"
        "GETCHAR TF@character string@abc int@1\n"
        "STRLEN GF@length LF@text\n"
        "CONCAT LF@result LF@left TF@right\n"
        "GETCHAR TF@character LF@text GF@index\n";
    static const char conversion_expected[] =
        "FLOAT2INT GF@number float@0x1.8p+1\n"
        "INT2CHAR LF@character int@65\n"
        "STRI2INT GF@code string@abc int@1\n"
        "FLOAT2STR TF@text float@0x1.4p+1\n"
        "INT2STR GF@text int@123\n"
        "FLOAT2INT LF@number LF@source\n"
        "INT2CHAR TF@character TF@code\n"
        "STRI2INT GF@code LF@text GF@index\n"
        "FLOAT2STR TF@text GF@number\n"
        "INT2STR GF@text LF@number\n";
    static const char type_string_expected[] =
        "TYPE GF@type int@42\n"
        "ISINT LF@is_int float@0x1.0p+0\n"
        "SETCHAR TF@text int@1 string@X\n"
        "TYPE GF@type LF@value\n"
        "ISINT LF@is_int GF@number\n"
        "SETCHAR TF@text GF@index LF@replacement\n";
    static const char escape_input[] = {'A', '\n', '#', '\\', '\t', '\0'};
    static const char escape_expected[] = "string@A\\010\\035\\092\\009\\000";
    static const char arithmetic_expected[] =
        "DEFVAR LF@result\n"
        "ADD LF@result int@1 int@-2\n"
        "SUB LF@result int@1 int@-2\n"
        "MUL LF@result int@1 int@-2\n"
        "IDIV LF@result int@1 int@-2\n"
        "DIV LF@result float@0x1.4p+1 float@0x1.0p+0\n"
        "INT2FLOAT LF@result int@-5\n";
    static const char logical_expected[] =
        "DEFVAR LF@result\n"
        "LT LF@result int@1 int@2\n"
        "GT LF@result string@b string@a\n"
        "EQ LF@result bool@true bool@false\n"
        "NOT LF@result bool@true\n"
        "AND LF@result bool@true bool@false\n"
        "OR LF@result bool@false bool@true\n";
    static const char jump_expected[] =
        "LABEL branch_start\n"
        "JUMP branch_end\n"
        "JUMPIFEQ branch_equal int@1 int@1\n"
        "JUMPIFNEQ branch_start bool@true bool@false\n"
        "LABEL branch_equal\n"
        "LABEL branch_end\n";
    static const char frame_call_expected[] =
        "CREATEFRAME\n"
        "CALL function_body\n"
        "PUSHFRAME\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char stack_expected[] =
        "PUSHS int@42\n"
        "POPS LF@result\n"
        "PUSHS float@0x1.4p+1\n"
        "PUSHS string@hello\n"
        "PUSHS nil@nil\n"
        "POPS GF@global\n"
        "POPS LF@local\n"
        "POPS TF@temporary\n";
    static const char stack_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "MOVE TF@arg0 int@41\n"
        "CALL increment\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL increment\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "ADD LF@result LF@arg0 int@1\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char factorial_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@n\n"
        "MOVE TF@n int@5\n"
        "CALL factorial\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL factorial\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "DEFVAR LF@next_n\n"
        "DEFVAR LF@recursive_result\n"
        "JUMPIFEQ factorial_base LF@n int@0\n"
        "SUB LF@next_n LF@n int@1\n"
        "CREATEFRAME\n"
        "DEFVAR TF@n\n"
        "MOVE TF@n LF@next_n\n"
        "CALL factorial\n"
        "POPS LF@recursive_result\n"
        "MUL LF@result LF@n LF@recursive_result\n"
        "JUMP factorial_end\n"
        "LABEL factorial_base\n"
        "MOVE LF@result int@1\n"
        "LABEL factorial_end\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char if_else_expected[] =
        "JUMPIFEQ %label0 bool@true bool@false\n"
        "WRITE string@then\n"
        "JUMP %label1\n"
        "LABEL %label0\n"
        "WRITE string@else\n"
        "LABEL %label1\n";
    static const char while_expected[] =
        "LABEL %label0\n"
        "JUMPIFEQ %label1 bool@true bool@false\n"
        "JUMP %label0\n"
        "LABEL %label1\n";
    static const char while_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@i\n"
        "DEFVAR GF@condition\n"
        "MOVE GF@i int@0\n"
        "LABEL %label0\n"
        "LT GF@condition GF@i int@3\n"
        "JUMPIFEQ %label1 GF@condition bool@false\n"
        "WRITE GF@i\n"
        "ADD GF@i GF@i int@1\n"
        "JUMP %label0\n"
        "LABEL %label1\n"
        "EXIT int@0\n";
    static const char strlength_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "MOVE TF@arg0 string@hello\n"
        "CALL %builtin_strLength\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL %builtin_strLength\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "STRLEN LF@result LF@arg0\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char toint_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "MOVE TF@arg0 float@0x1.cp+1\n"
        "CALL %builtin_toInt\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL %builtin_toInt\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "FLOAT2INT LF@result LF@arg0\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char chr_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "MOVE TF@arg0 int@65\n"
        "CALL %builtin_chr\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL %builtin_chr\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "INT2CHAR LF@result LF@arg0\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char readint_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "CALL %builtin_readInt\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL %builtin_readInt\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "DEFVAR LF@read_value\n"
        "DEFVAR LF@read_type\n"
        "READ LF@read_value int\n"
        "TYPE LF@read_type LF@read_value\n"
        "JUMPIFEQ %builtin_readInt_nil LF@read_type string@nil\n"
        "MOVE LF@result LF@read_value\n"
        "JUMP %builtin_readInt_end\n"
        "LABEL %builtin_readInt_nil\n"
        "MOVE LF@result int@0\n"
        "LABEL %builtin_readInt_end\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char readdouble_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "CALL %builtin_readDouble\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL %builtin_readDouble\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "DEFVAR LF@read_value\n"
        "DEFVAR LF@read_type\n"
        "READ LF@read_value float\n"
        "TYPE LF@read_type LF@read_value\n"
        "JUMPIFEQ %builtin_readDouble_nil LF@read_type string@nil\n"
        "MOVE LF@result LF@read_value\n"
        "JUMP %builtin_readDouble_end\n"
        "LABEL %builtin_readDouble_nil\n"
        "MOVE LF@result float@0x0p+0\n"
        "LABEL %builtin_readDouble_end\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char ord_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "DEFVAR TF@arg1\n"
        "MOVE TF@arg0 string@ABC\n"
        "MOVE TF@arg1 int@1\n"
        "CALL %builtin_ord\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "DEFVAR TF@arg1\n"
        "MOVE TF@arg0 string@ABC\n"
        "MOVE TF@arg1 int@-1\n"
        "CALL %builtin_ord\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "DEFVAR TF@arg1\n"
        "MOVE TF@arg0 string@ABC\n"
        "MOVE TF@arg1 int@3\n"
        "CALL %builtin_ord\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "CREATEFRAME\n"
        "DEFVAR TF@arg0\n"
        "DEFVAR TF@arg1\n"
        "MOVE TF@arg0 string@\n"
        "MOVE TF@arg1 int@0\n"
        "CALL %builtin_ord\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL %builtin_ord\n"
        "PUSHFRAME\n"
        "DEFVAR LF@length\n"
        "DEFVAR LF@result\n"
        "DEFVAR LF@is_valid\n"
        "STRLEN LF@length LF@arg0\n"
        "LT LF@is_valid LF@arg1 int@0\n"
        "JUMPIFEQ %builtin_ord_invalid LF@is_valid bool@true\n"
        "LT LF@is_valid LF@arg1 LF@length\n"
        "JUMPIFEQ %builtin_ord_invalid LF@is_valid bool@false\n"
        "STRI2INT LF@result LF@arg0 LF@arg1\n"
        "JUMP %builtin_ord_end\n"
        "LABEL %builtin_ord_invalid\n"
        "MOVE LF@result int@-1\n"
        "LABEL %builtin_ord_end\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    static const char substr_routine_expected[] =
        "LABEL %builtin_subStr\n"
        "PUSHFRAME\n"
        "DEFVAR LF@length\n"
        "DEFVAR LF@result\n"
        "DEFVAR LF@index\n"
        "DEFVAR LF@character\n"
        "DEFVAR LF@condition\n"
        "STRLEN LF@length LF@arg0\n"
        "LT LF@condition LF@arg1 int@0\n"
        "JUMPIFEQ %builtin_subStr_error LF@condition bool@true\n"
        "LT LF@condition LF@arg2 int@0\n"
        "JUMPIFEQ %builtin_subStr_error LF@condition bool@true\n"
        "GT LF@condition LF@arg1 LF@arg2\n"
        "JUMPIFEQ %builtin_subStr_error LF@condition bool@true\n"
        "LT LF@condition LF@arg1 LF@length\n"
        "JUMPIFEQ %builtin_subStr_error LF@condition bool@false\n"
        "GT LF@condition LF@arg2 LF@length\n"
        "JUMPIFEQ %builtin_subStr_error LF@condition bool@true\n"
        "MOVE LF@result string@\n"
        "MOVE LF@index LF@arg1\n"
        "LABEL %builtin_subStr_loop\n"
        "LT LF@condition LF@index LF@arg2\n"
        "JUMPIFEQ %builtin_subStr_end LF@condition bool@false\n"
        "GETCHAR LF@character LF@arg0 LF@index\n"
        "CONCAT LF@result LF@result LF@character\n"
        "ADD LF@index LF@index int@1\n"
        "JUMP %builtin_subStr_loop\n"
        "LABEL %builtin_subStr_end\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n"
        "LABEL %builtin_subStr_error\n"
        "EXIT int@40\n";
    static const char readline_program_expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "CREATEFRAME\n"
        "CALL %builtin_readLine\n"
        "POPS GF@result\n"
        "WRITE GF@result\n"
        "EXIT int@0\n"
        "LABEL %builtin_readLine\n"
        "PUSHFRAME\n"
        "DEFVAR LF@result\n"
        "READ LF@result string\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    char int_literal[64];
    char float_literal[64];
    char temporary[32];
    char label[32];
    static const char *substr_scenarios[] = {
        "basic",          "full",          "empty_middle",
        "empty_start",    "empty_input",   "negative_start",
        "negative_end",   "reversed",      "start_at_length",
        "end_past_length",
    };
    size_t scenario_index;
    FILE *file = tmpfile();
    Generator generator;

    if (argc != 1 &&
        !((argc == 3 &&
           (strcmp(argv[1], "--export-factorial") == 0 ||
            strcmp(argv[1], "--export-while") == 0 ||
            strcmp(argv[1], "--export-strlength") == 0 ||
            strcmp(argv[1], "--export-toint") == 0 ||
            strcmp(argv[1], "--export-chr") == 0 ||
            strcmp(argv[1], "--export-readint") == 0 ||
            strcmp(argv[1], "--export-readdouble") == 0 ||
            strcmp(argv[1], "--export-ord") == 0 ||
            strcmp(argv[1], "--export-readline") == 0)) ||
          (argc == 4 && strcmp(argv[1], "--export-substr") == 0 &&
           is_substr_scenario(argv[3])))) {
        fail("pouziti: test_generator "
             "[--export-factorial|--export-while|--export-strlength|"
             "--export-toint|--export-chr|--export-readint|"
             "--export-readdouble|--export-ord|--export-readline CESTA] "
             "[--export-substr CESTA SCENAR]");
    }

    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_header(&generator) != 0 ||
        generator_emit_defvar(&generator, "GF", "result") != 0 ||
        generator_emit_move(&generator, "GF@result", "int@2") != 0 ||
        generator_emit_write(&generator, "GF@result") != 0 ||
        generator_emit_write_string(&generator, "\n", 1) != 0 ||
        generator_emit_exit(&generator, "int@0") != 0) {
        fail("generovani programu selhalo");
    }
    expect_text(file, expected);

    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0) {
        fail("tmpfile nebo inicializace selhaly");
    }
    expect_failure(generator_emit_type(&generator, NULL, "int@42"),
                   "NULL cil TYPE byl prijat");
    expect_failure(generator_emit_type(&generator, "GF@type", NULL),
                   "NULL symbol TYPE byl prijat");
    expect_failure(generator_emit_isint(&generator, NULL, "int@42"),
                   "NULL cil ISINT byl prijat");
    expect_failure(generator_emit_isint(&generator, "LF@is_int", NULL),
                   "NULL symbol ISINT byl prijat");
    expect_failure(generator_emit_setchar(&generator, NULL, "int@1",
                                          "string@X"),
                   "NULL cil SETCHAR byl prijat");
    expect_failure(generator_emit_setchar(&generator, "TF@text", NULL,
                                          "string@X"),
                   "NULL index SETCHAR byl prijat");
    expect_failure(generator_emit_setchar(&generator, "TF@text", "int@1",
                                          NULL),
                   "NULL nahrada SETCHAR byla prijata");
    expect_failure(generator_emit_type(&generator, "invalid", "int@42"),
                   "neplatny cil TYPE byl prijat");
    expect_failure(generator_emit_isint(&generator, "LF@is_int",
                                        "unknown@value"),
                   "neplatny symbol ISINT byl prijat");
    expect_failure(generator_emit_setchar(&generator, "TF@text", "bad",
                                          "string@X"),
                   "neplatny index SETCHAR byl prijat");
    expect_text(file, "");
    if (generator_emit_type(&generator, "GF@type", "int@42") != 0 ||
        generator_emit_isint(&generator, "LF@is_int",
                             "float@0x1.0p+0") != 0 ||
        generator_emit_setchar(&generator, "TF@text", "int@1",
                               "string@X") != 0 ||
        generator_emit_type(&generator, "GF@type", "LF@value") != 0 ||
        generator_emit_isint(&generator, "LF@is_int", "GF@number") != 0 ||
        generator_emit_setchar(&generator, "TF@text", "GF@index",
                               "LF@replacement") != 0) {
        fail("generovani typovych a znakovych instrukci selhalo");
    }
    expect_text(file, type_string_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0) {
        fail("tmpfile nebo inicializace selhaly");
    }
    expect_failure(generator_emit_float2int(&generator, NULL, "float@1.0"),
                   "NULL cil FLOAT2INT byl prijat");
    expect_failure(generator_emit_float2int(&generator, "GF@number", NULL),
                   "NULL symbol FLOAT2INT byl prijat");
    expect_failure(generator_emit_int2char(&generator, "bad", "int@65"),
                   "neplatny cil INT2CHAR byl prijat");
    expect_failure(generator_emit_int2char(&generator, "LF@character",
                                           "unknown@value"),
                   "neplatny symbol INT2CHAR byl prijat");
    expect_failure(generator_emit_stri2int(&generator, NULL, "string@abc",
                                           "int@1"),
                   "NULL cil STRI2INT byl prijat");
    expect_failure(generator_emit_stri2int(&generator, "GF@code", NULL,
                                           "int@1"),
                   "NULL retezec STRI2INT byl prijat");
    expect_failure(generator_emit_stri2int(&generator, "GF@code", "string@abc",
                                           NULL),
                   "NULL index STRI2INT byl prijat");
    expect_failure(generator_emit_float2str(&generator, "TF@text",
                                            "invalid"),
                   "neplatny symbol FLOAT2STR byl prijat");
    expect_failure(generator_emit_int2str(&generator, "invalid", "int@123"),
                   "neplatny cil INT2STR byl prijat");
    expect_text(file, "");
    if (generator_emit_float2int(&generator, "GF@number",
                                 "float@0x1.8p+1") != 0 ||
        generator_emit_int2char(&generator, "LF@character", "int@65") != 0 ||
        generator_emit_stri2int(&generator, "GF@code", "string@abc",
                                "int@1") != 0 ||
        generator_emit_float2str(&generator, "TF@text",
                                 "float@0x1.4p+1") != 0 ||
        generator_emit_int2str(&generator, "GF@text", "int@123") != 0 ||
        generator_emit_float2int(&generator, "LF@number", "LF@source") != 0 ||
        generator_emit_int2char(&generator, "TF@character", "TF@code") !=
            0 ||
        generator_emit_stri2int(&generator, "GF@code", "LF@text",
                                "GF@index") != 0 ||
        generator_emit_float2str(&generator, "TF@text", "GF@number") != 0 ||
        generator_emit_int2str(&generator, "GF@text", "LF@number") != 0) {
        fail("generovani konverznich instrukci selhalo");
    }
    expect_text(file, conversion_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0) {
        fail("tmpfile nebo inicializace selhaly");
    }
    expect_failure(generator_emit_strlen(&generator, NULL, "string@hello"),
                   "NULL cil STRLEN byl prijat");
    expect_failure(generator_emit_strlen(&generator, "GF@length", NULL),
                   "NULL symbol STRLEN byl prijat");
    expect_failure(generator_emit_concat(&generator, NULL, "string@a",
                                         "string@b"),
                   "NULL cil CONCAT byl prijat");
    expect_failure(generator_emit_concat(&generator, "LF@result", NULL,
                                         "string@b"),
                   "NULL levy symbol CONCAT byl prijat");
    expect_failure(generator_emit_concat(&generator, "LF@result", "string@a",
                                         NULL),
                   "NULL pravy symbol CONCAT byl prijat");
    expect_failure(generator_emit_getchar(&generator, NULL, "string@abc",
                                          "int@1"),
                   "NULL cil GETCHAR byl prijat");
    expect_failure(generator_emit_getchar(&generator, "TF@character", NULL,
                                          "int@1"),
                   "NULL retezec GETCHAR byl prijat");
    expect_failure(generator_emit_getchar(&generator, "TF@character",
                                          "string@abc", NULL),
                   "NULL index GETCHAR byl prijat");
    expect_failure(generator_emit_strlen(&generator, "invalid", "string@a"),
                   "neplatny cil STRLEN byl prijat");
    expect_failure(generator_emit_concat(&generator, "LF@result", "bad",
                                         "string@b"),
                   "neplatny levy symbol CONCAT byl prijat");
    expect_failure(generator_emit_getchar(&generator, "TF@character",
                                          "string@abc", "unknown@value"),
                   "neplatny index GETCHAR byl prijat");
    expect_text(file, "");
    if (generator_emit_strlen(&generator, "GF@length", "string@hello") != 0 ||
        generator_emit_concat(&generator, "LF@result", "string@hello",
                              "string@world") != 0 ||
        generator_emit_getchar(&generator, "TF@character", "string@abc",
                               "int@1") != 0 ||
        generator_emit_strlen(&generator, "GF@length", "LF@text") != 0 ||
        generator_emit_concat(&generator, "LF@result", "LF@left",
                              "TF@right") != 0 ||
        generator_emit_getchar(&generator, "TF@character", "LF@text",
                               "GF@index") != 0) {
        fail("generovani retezovych instrukci selhalo");
    }
    expect_text(file, string_instruction_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0) {
        fail("tmpfile nebo inicializace selhaly");
    }
    expect_failure(generator_emit_read(&generator, NULL, "int"),
                   "NULL cil READ byl prijat");
    expect_failure(generator_emit_read(&generator, "GF@a", NULL),
                   "NULL typ READ byl prijat");
    expect_failure(generator_emit_read(&generator, "bad", "int"),
                   "neplatny cil READ byl prijat");
    expect_failure(generator_emit_read(&generator, "GF@a", ""),
                   "prazdny typ READ byl prijat");
    expect_failure(generator_emit_read(&generator, "GF@a", "Int"),
                   "typ Int byl prijat");
    expect_failure(generator_emit_read(&generator, "GF@a", "Double"),
                   "typ Double byl prijat");
    expect_failure(generator_emit_read(&generator, "GF@a", "integer"),
                   "typ integer byl prijat");
    expect_failure(generator_emit_read(&generator, "GF@a", "nil"),
                   "typ nil byl prijat");
    expect_text(file, "");
    if (generator_emit_read(&generator, "GF@a", "int") != 0 ||
        generator_emit_read(&generator, "LF@b", "float") != 0 ||
        generator_emit_read(&generator, "TF@c", "string") != 0 ||
        generator_emit_read(&generator, "GF@flag", "bool") != 0) {
        fail("generovani READ selhalo");
    }
    expect_text(file, read_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_if_begin(&generator, "bool@true", temporary,
                                sizeof(temporary), label, sizeof(label)) != 0 ||
        generator_emit_write_string(&generator, "then", 4) != 0 ||
        generator_emit_if_else(&generator, temporary, label) != 0 ||
        generator_emit_write_string(&generator, "else", 4) != 0 ||
        generator_emit_if_end(&generator, label) != 0) {
        fail("generovani if/else selhalo");
    }
    expect_text(file, if_else_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_while_begin(&generator, temporary, sizeof(temporary),
                                   label, sizeof(label)) != 0 ||
        generator_emit_while_condition(&generator, "bool@true", label) != 0 ||
        generator_emit_while_end(&generator, temporary, label) != 0) {
        fail("generovani while selhalo");
    }
    expect_text(file, while_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0) {
        fail("tmpfile nebo inicializace selhaly");
    }
    {
        char first_else[32];
        char first_end[32];
        char second_start[32];
        char second_end[32];
        char third_else[32];
        char third_end[32];

        if (generator_emit_if_begin(&generator, "bool@true", first_else,
                                    sizeof(first_else), first_end,
                                    sizeof(first_end)) != 0 ||
            generator_emit_if_end(&generator, first_end) != 0 ||
            generator_emit_while_begin(&generator, second_start,
                                       sizeof(second_start), second_end,
                                       sizeof(second_end)) != 0 ||
            generator_emit_while_end(&generator, second_start, second_end) !=
                0 ||
            generator_emit_if_begin(&generator, "bool@false", third_else,
                                    sizeof(third_else), third_end,
                                    sizeof(third_end)) != 0 ||
            strcmp(first_else, first_end) == 0 ||
            strcmp(first_else, second_start) == 0 ||
            strcmp(first_else, second_end) == 0 ||
            strcmp(first_else, third_else) == 0 ||
            strcmp(first_else, third_end) == 0 ||
            strcmp(first_end, second_start) == 0 ||
            strcmp(first_end, second_end) == 0 ||
            strcmp(first_end, third_else) == 0 ||
            strcmp(first_end, third_end) == 0 ||
            strcmp(second_start, second_end) == 0 ||
            strcmp(second_start, third_else) == 0 ||
            strcmp(second_start, third_end) == 0 ||
            strcmp(second_end, third_else) == 0 ||
            strcmp(second_end, third_end) == 0 ||
            strcmp(third_else, third_end) == 0) {
            fail("navesti if/else a while nejsou unikatni");
        }
    }
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0) {
        fail("tmpfile nebo inicializace selhaly");
    }
    expect_failure(generator_emit_if_begin(&generator, "unknown@value",
                                           temporary, sizeof(temporary), label,
                                           sizeof(label)),
                   "neplatna podminka if byla prijata");
    if (generator_emit_while_begin(&generator, temporary, sizeof(temporary),
                                   label, sizeof(label)) != 0) {
        fail("platny zacatek while byl odmitnut");
    }
    expect_failure(generator_emit_while_condition(&generator, "unknown@value",
                                                  label),
                   "neplatna podminka while byla prijata");
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_while_program(&generator) != 0) {
        fail("synteticky program while selhal");
    }
    expect_text(file, while_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    if (generator_format_int_literal(int_literal, sizeof(int_literal), 0) !=
            0 ||
        strcmp(int_literal, "int@0") != 0 ||
        generator_format_int_literal(int_literal, sizeof(int_literal), -5) !=
            0 ||
        strcmp(int_literal, "int@-5") != 0 ||
        generator_format_int_literal(int_literal, sizeof(int_literal), 100) !=
            0 ||
        strcmp(int_literal, "int@100") != 0 ||
        generator_format_float_literal(float_literal, sizeof(float_literal),
                                       0.0) != 0 ||
        strcmp(float_literal, "float@0x0p+0") != 0 ||
        generator_format_float_literal(float_literal, sizeof(float_literal),
                                       -2.5) != 0 ||
        strcmp(float_literal, "float@-0x1.4p+1") != 0) {
        fail("formatovani ciselnych literalu selhalo");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_defvar(&generator, "LF", "result") != 0 ||
        generator_emit_add(&generator, "LF@result", "int@1", "int@-2") !=
            0 ||
        generator_emit_sub(&generator, "LF@result", "int@1", "int@-2") !=
            0 ||
        generator_emit_mul(&generator, "LF@result", "int@1", "int@-2") !=
            0 ||
        generator_emit_idiv(&generator, "LF@result", "int@1", "int@-2") !=
            0 ||
        generator_emit_div(&generator, "LF@result", "float@0x1.4p+1",
                           "float@0x1.0p+0") != 0 ||
        generator_emit_int2float(&generator, "LF@result", "int@-5") != 0) {
        fail("generovani aritmetickych instrukci selhalo");
    }
    expect_text(file, arithmetic_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_factorial_program(&generator) != 0) {
        fail("generovani rekurzivniho faktorialu selhalo");
    }
    expect_text(file, factorial_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_pushs(&generator, "int@42") != 0 ||
        generator_emit_pops(&generator, "LF@result") != 0 ||
        generator_emit_pushs(&generator, "float@0x1.4p+1") != 0 ||
        generator_emit_pushs(&generator, "string@hello") != 0 ||
        generator_emit_pushs(&generator, "nil@nil") != 0 ||
        generator_emit_pops(&generator, "GF@global") != 0 ||
        generator_emit_pops(&generator, "LF@local") != 0 ||
        generator_emit_pops(&generator, "TF@temporary") != 0) {
        fail("generovani zasobnikovych instrukci selhalo");
    }
    expect_text(file, stack_expected);
    expect_failure(generator_emit_pushs(&generator, "unknown@value"),
                   "neplatny operand PUSHS byl prijat");
    expect_failure(generator_emit_pops(&generator, "int@42"),
                   "neplatny cil POPS byl prijat");
    expect_failure(generator_emit_pops(&generator, "LF@bad.name"),
                   "neplatne jmeno POPS bylo prijato");
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_header(&generator) != 0 ||
        generator_emit_defvar(&generator, "GF", "result") != 0 ||
        generator_emit_createframe(&generator) != 0 ||
        generator_emit_defvar(&generator, "TF", "arg0") != 0 ||
        generator_emit_move(&generator, "TF@arg0", "int@41") != 0 ||
        generator_emit_call(&generator, "increment") != 0 ||
        generator_emit_pops(&generator, "GF@result") != 0 ||
        generator_emit_write(&generator, "GF@result") != 0 ||
        generator_emit_exit(&generator, "int@0") != 0 ||
        generator_emit_label(&generator, "increment") != 0 ||
        generator_emit_pushframe(&generator) != 0 ||
        generator_emit_defvar(&generator, "LF", "result") != 0 ||
        generator_emit_add(&generator, "LF@result", "LF@arg0", "int@1") !=
            0 ||
        generator_emit_pushs(&generator, "LF@result") != 0 ||
        generator_emit_popframe(&generator) != 0 ||
        generator_emit_return(&generator) != 0) {
        fail("synteticky program se zasobnikem selhal");
    }
    expect_text(file, stack_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_createframe(&generator) != 0 ||
        generator_emit_call(&generator, "function_body") != 0 ||
        generator_emit_pushframe(&generator) != 0 ||
        generator_emit_popframe(&generator) != 0 ||
        generator_emit_return(&generator) != 0) {
        fail("generovani ramcu a volani funkce selhalo");
    }
    expect_text(file, frame_call_expected);
    expect_failure(generator_emit_call(&generator, "GF@function"),
                   "dynamicky cil CALL byl prijat");
    expect_failure(generator_emit_call(&generator, "invalid.label"),
                   "neplatne navesti CALL bylo prijato");
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_label(&generator, "branch_start") != 0 ||
        generator_emit_jump(&generator, "branch_end") != 0 ||
        generator_emit_jumpifeq(&generator, "branch_equal", "int@1",
                                "int@1") != 0 ||
        generator_emit_jumpifneq(&generator, "branch_start", "bool@true",
                                 "bool@false") != 0 ||
        generator_emit_label(&generator, "branch_equal") != 0 ||
        generator_emit_label(&generator, "branch_end") != 0) {
        fail("generovani skokovych instrukci selhalo");
    }
    expect_text(file, jump_expected);
    expect_failure(generator_emit_label(&generator, "1invalid"),
                   "neplatne LABEL bylo prijato");
    expect_failure(generator_emit_jump(&generator, "GF@target"),
                   "dynamicky cil JUMP byl prijat");
    expect_failure(generator_emit_jumpifeq(&generator, "branch_start",
                                           "unknown@value", "int@1"),
                   "neplatny symbol JUMPIFEQ byl prijat");
    expect_failure(generator_emit_jumpifneq(&generator, "bad.label", "int@1",
                                            "int@2"),
                   "neplatne navesti JUMPIFNEQ bylo prijato");
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_defvar(&generator, "LF", "result") != 0 ||
        generator_emit_lt(&generator, "LF@result", "int@1", "int@2") !=
            0 ||
        generator_emit_gt(&generator, "LF@result", "string@b", "string@a") !=
            0 ||
        generator_emit_eq(&generator, "LF@result", "bool@true",
                          "bool@false") != 0 ||
        generator_emit_not(&generator, "LF@result", "bool@true") != 0 ||
        generator_emit_and(&generator, "LF@result", "bool@true",
                           "bool@false") != 0 ||
        generator_emit_or(&generator, "LF@result", "bool@false",
                          "bool@true") != 0) {
        fail("generovani relacnich a logickych instrukci selhalo");
    }
    expect_text(file, logical_expected);
    expect_failure(generator_emit_lt(&generator, "invalid", "int@1", "int@2"),
                   "neplatny cil LT byl prijat");
    expect_failure(generator_emit_gt(&generator, "LF@result", "bool@maybe",
                                     "bool@true"),
                   "neplatny operand GT byl prijat");
    expect_failure(generator_emit_eq(&generator, "LF@result", "unknown@x",
                                     "int@1"),
                   "neznamy operand EQ byl prijat");
    expect_failure(generator_emit_not(&generator, "LF@result", "bool@maybe"),
                   "neplatny operand NOT byl prijat");
    expect_failure(generator_emit_and(&generator, "LF@result", "bool@true",
                                      "invalid"),
                   "neplatny operand AND byl prijat");
    expect_failure(generator_emit_or(&generator, "LF@result", "invalid",
                                     "bool@false"),
                   "neplatny operand OR byl prijat");
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0) {
        fail("tmpfile nebo inicializace selhaly");
    }
    if (generator_emit_defvar(&generator, "LF", "local_2") != 0 ||
        generator_emit_defvar(&generator, "TF", "%temporary") != 0 ||
        generator_emit_move(&generator, "LF@local_2", "int@100") != 0 ||
        generator_emit_move(&generator, "LF@local_2", "int@-5") != 0 ||
        generator_emit_write(&generator, "int@100") != 0) {
        fail("platne operandy byly odmitnuty");
    }
    expect_failure(generator_emit_defvar(&generator, "XX", "valid"),
                   "neplatny ramec byl prijat");
    expect_failure(generator_emit_defvar(&generator, "GF", "1startsWithDigit"),
                   "neplatne prvni pismeno bylo prijato");
    expect_failure(generator_emit_defvar(&generator, "GF", "has.dot"),
                   "neplatny znak ve jmenu byl prijat");
    expect_failure(generator_emit_defvar(&generator, "GF", "has@separator"),
                   "druhy zavinac byl prijat");
    expect_failure(generator_emit_move(&generator, "LF@local_2", "int@abc"),
                   "neplatna cela konstanta byla prijata");
    expect_failure(generator_emit_write(&generator, "unknown@value"),
                   "neznamy typ symbolu byl prijat");
    expect_failure(generator_emit_write(&generator, "bool@maybe"),
                   "neplatna bool konstanta byla prijata");
    expect_failure(generator_emit_exit(&generator, "int@50"),
                   "neplatny kod EXIT byl prijat");
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_string_constant(&generator, escape_input,
                                       sizeof(escape_input)) != 0) {
        fail("generovani escapovaneho retezce selhalo");
    }
    expect_text(file, escape_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_strlength_program(&generator) != 0) {
        fail("synteticky program strLength selhal");
    }
    expect_text(file, strlength_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_toint_program(&generator) != 0) {
        fail("synteticky program toInt selhal");
    }
    expect_text(file, toint_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_chr_program(&generator) != 0) {
        fail("synteticky program chr selhal");
    }
    expect_text(file, chr_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    expect_failure(generator_emit_builtin_toint(NULL),
                   "NULL generator toInt byl prijat");
    expect_failure(generator_emit_builtin_chr(NULL),
                   "NULL generator chr byl prijat");

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_readint_program(&generator) != 0) {
        fail("synteticky program readInt selhal");
    }
    expect_text(file, readint_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_readdouble_program(&generator) != 0) {
        fail("synteticky program readDouble selhal");
    }
    expect_text(file, readdouble_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    expect_failure(generator_emit_builtin_readint(NULL),
                   "NULL generator readInt byl prijat");
    expect_failure(generator_emit_builtin_readdouble(NULL),
                   "NULL generator readDouble byl prijat");

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_ord_program(&generator) != 0) {
        fail("synteticky program ord selhal");
    }
    expect_text(file, ord_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }
    expect_failure(generator_emit_builtin_ord(NULL),
                   "NULL generator ord byl prijat");

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_builtin_substr(&generator) != 0) {
        fail("generovani rutiny subStr selhalo");
    }
    expect_text(file, substr_routine_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }
    expect_failure(generator_emit_builtin_substr(NULL),
                   "NULL generator subStr byl prijat");

    for (scenario_index = 0;
         scenario_index < sizeof(substr_scenarios) / sizeof(substr_scenarios[0]);
         ++scenario_index) {
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0 ||
            emit_substr_program(&generator, substr_scenarios[scenario_index]) !=
                0 ||
            fseek(file, 0, SEEK_END) != 0 || ftell(file) <= 0) {
            fail("synteticky program subStr selhal");
        }
        if (fclose(file) != 0) {
            fail("fclose selhal");
        }
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_readline_program(&generator) != 0) {
        fail("synteticky program readLine selhal");
    }
    expect_text(file, readline_program_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }
    expect_failure(generator_emit_builtin_readline(NULL),
                   "NULL generator readLine byl prijat");

    if (generator_make_temporary(&generator, temporary, sizeof(temporary)) !=
            0 ||
        generator_make_temporary(&generator, temporary, sizeof(temporary)) !=
            0 ||
        strcmp(temporary, "%tmp1") != 0 ||
        generator_make_label(&generator, label, sizeof(label)) != 0 ||
        strcmp(label, "%label0") != 0 ||
        generator_make_label(&generator, label, sizeof(label)) != 0 ||
        strcmp(label, "%label1") != 0) {
        fail("generovani unikatnich jmen selhalo");
    }

    if (argc == 3) {
        if (strcmp(argv[1], "--export-factorial") == 0 &&
            export_factorial_program(argv[2]) != 0) {
            fail("export rekurzivniho faktorialu selhal");
        }
        if (strcmp(argv[1], "--export-while") == 0 &&
            export_while_program(argv[2]) != 0) {
            fail("export while selhal");
        }
        if (strcmp(argv[1], "--export-strlength") == 0 &&
            export_strlength_program(argv[2]) != 0) {
            fail("export strLength selhal");
        }
        if (strcmp(argv[1], "--export-toint") == 0 &&
            export_toint_program(argv[2]) != 0) {
            fail("export toInt selhal");
        }
        if (strcmp(argv[1], "--export-chr") == 0 &&
            export_chr_program(argv[2]) != 0) {
            fail("export chr selhal");
        }
        if (strcmp(argv[1], "--export-readint") == 0 &&
            export_readint_program(argv[2]) != 0) {
            fail("export readInt selhal");
        }
        if (strcmp(argv[1], "--export-readdouble") == 0 &&
            export_readdouble_program(argv[2]) != 0) {
            fail("export readDouble selhal");
        }
        if (strcmp(argv[1], "--export-ord") == 0 &&
            export_ord_program(argv[2]) != 0) {
            fail("export ord selhal");
        }
    }
    if (argc == 4 && strcmp(argv[1], "--export-substr") == 0 &&
        export_substr_program(argv[2], argv[3]) != 0) {
        fail("export subStr selhal");
    }
    if (argc == 3 && strcmp(argv[1], "--export-readline") == 0 &&
        export_readline_program(argv[2]) != 0) {
        fail("export readLine selhal");
    }

    puts("test_generator: OK");
    return EXIT_SUCCESS;
}
