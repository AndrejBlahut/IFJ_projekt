/*
 * Ověřuje generování vestavěných funkcí jazyka IFJcode26.
 * Testuje strLength, toInt, chr, readInt, readDouble, ord,
 * subStr a readLine včetně hraničních a neplatných vstupů.
 * Kontroluje také rekurzi, cyklus while a jedinečnost názvů.
 * Umožňuje export programů pro spuštění v interpretu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování vestavěných funkcí jazyka
 * IFJcode26. Testuje strLength, toInt, chr, readInt, readDouble, ord, subStr
 * a readLine včetně hraničních a neplatných vstupů. Kontroluje také rekurzi,
 * cyklus while a jedinečnost názvů. Umožňuje export programů pro spuštění v
 * interpretu. použij třeba generator_emit_header, generator_emit_defvar,
 * generator_emit_createframe.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <string.h>

/* Sestaví program pro funkci strLength. */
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

/* Uloží program strLength do souboru. */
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

/* Sestaví program pro převod Double na Int. */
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

/* Uloží program toInt do souboru. */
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

/* Sestaví program pro převod čísla na znak. */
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

/* Uloží program chr do souboru. */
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

/* Sestaví program pro čtení celého čísla. */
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

/* Uloží program readInt do souboru. */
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

/* Sestaví program pro čtení desetinného čísla. */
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

/* Uloží program readDouble do souboru. */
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

/* Testuje funkci ord s platnými i neplatnými indexy. */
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

/* Uloží program ord do souboru. */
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

/* Připraví vstupní hodnoty pro scénář subStr. */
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

/* Ověří platnost zadaného scénáře subStr. */
static int is_substr_scenario(const char *scenario)
{
    const char *value;
    long long start;
    long long end;

    return get_substr_scenario(scenario, &value, &start, &end) == 0;
}

/* Sestaví program pro vybraný scénář subStr. */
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

/* Uloží program subStr do souboru. */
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

/* Sestaví program pro čtení řetězce. */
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

/* Uloží program readLine do souboru. */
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

/* Sestaví program pro rekurzivní výpočet faktoriálu. */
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
        generator_emit_jumpifeq(generator, "factorial_base", "LF@n", "int@0") !=
            0 ||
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

/* Uloží program faktoriálu do souboru. */
static int export_factorial_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0')
        return -1;
    file = fopen(path, "w");
    if (file == NULL)
        return -1;
    result = generator_init(&generator, file);
    if (result == 0)
        result = emit_factorial_program(&generator);
    if (fclose(file) != 0)
        result = -1;
    return result;
}

/* Sestaví program s cyklem while. */
static int emit_while_program(Generator *generator)
{
    char start_label[32];
    char end_label[32];

    if (generator == NULL || generator_emit_header(generator) != 0 ||
        generator_emit_defvar(generator, "GF", "i") != 0 ||
        generator_emit_defvar(generator, "GF", "condition") != 0 ||
        generator_emit_move(generator, "GF@i", "int@0") != 0 ||
        generator_emit_while_begin(generator, start_label, sizeof(start_label),
                                   end_label, sizeof(end_label)) != 0 ||
        generator_emit_lt(generator, "GF@condition", "GF@i", "int@3") != 0 ||
        generator_emit_while_condition(generator, "GF@condition", end_label) !=
            0 ||
        generator_emit_write(generator, "GF@i") != 0 ||
        generator_emit_add(generator, "GF@i", "GF@i", "int@1") != 0 ||
        generator_emit_while_end(generator, start_label, end_label) != 0 ||
        generator_emit_exit(generator, "int@0") != 0) {
        return -1;
    }
    return 0;
}

/* Uloží program s cyklem while do souboru. */
static int export_while_program(const char *path)
{
    FILE *file;
    Generator generator;
    int result;

    if (path == NULL || path[0] == '\0')
        return -1;
    file = fopen(path, "w");
    if (file == NULL)
        return -1;
    result = generator_init(&generator, file);
    if (result == 0)
        result = emit_while_program(&generator);
    if (fclose(file) != 0)
        result = -1;
    return result;
}

/* Spustí testy vestavěných funkcí a případný export. */
int main(int argc, char **argv)
{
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
    static const char toint_program_expected[] = ".IFJcode26\n"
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
    static const char chr_program_expected[] = ".IFJcode26\n"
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
    static const char readline_program_expected[] = ".IFJcode26\n"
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

    char temporary[32];
    char label[32];
    static const char *substr_scenarios[] = {
        "basic",           "full",        "empty_middle",
        "empty_start",     "empty_input", "negative_start",
        "negative_end",    "reversed",    "start_at_length",
        "end_past_length",
    };
    size_t scenario_index;
    FILE *file = tmpfile();
    Generator generator;

    if (argc != 1 &&
        !((argc == 3 && (strcmp(argv[1], "--export-factorial") == 0 ||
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
        generator_test_fail("pouziti: test_generator_builtins "
                            "[--export-factorial|--export-while|"
                            "--export-strlength|--export-toint|--export-chr|"
                            "--export-readint|--export-readdouble|"
                            "--export-ord|--export-readline CESTA] "
                            "[--export-substr CESTA SCENAR]");
    }

    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_strlength_program(&generator) != 0) {
        generator_test_fail("synteticky program strLength selhal");
    }
    generator_test_expect_text(file, strlength_program_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }
    generator_test_expect_failure(generator_emit_builtin_strlen(NULL),
                                  "NULL generator strLength byl prijat");

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_toint_program(&generator) != 0) {
        generator_test_fail("synteticky program toInt selhal");
    }
    generator_test_expect_text(file, toint_program_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_chr_program(&generator) != 0) {
        generator_test_fail("synteticky program chr selhal");
    }
    generator_test_expect_text(file, chr_program_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    generator_test_expect_failure(generator_emit_builtin_toint(NULL),
                                  "NULL generator toInt byl prijat");
    generator_test_expect_failure(generator_emit_builtin_chr(NULL),
                                  "NULL generator chr byl prijat");

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_readint_program(&generator) != 0) {
        generator_test_fail("synteticky program readInt selhal");
    }
    generator_test_expect_text(file, readint_program_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_readdouble_program(&generator) != 0) {
        generator_test_fail("synteticky program readDouble selhal");
    }
    generator_test_expect_text(file, readdouble_program_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    generator_test_expect_failure(generator_emit_builtin_readint(NULL),
                                  "NULL generator readInt byl prijat");
    generator_test_expect_failure(generator_emit_builtin_readdouble(NULL),
                                  "NULL generator readDouble byl prijat");

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_ord_program(&generator) != 0) {
        generator_test_fail("synteticky program ord selhal");
    }
    generator_test_expect_text(file, ord_program_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }
    generator_test_expect_failure(generator_emit_builtin_ord(NULL),
                                  "NULL generator ord byl prijat");

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_builtin_substr(&generator) != 0) {
        generator_test_fail("generovani rutiny subStr selhalo");
    }
    generator_test_expect_text(file, substr_routine_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }
    generator_test_expect_failure(generator_emit_builtin_substr(NULL),
                                  "NULL generator subStr byl prijat");

    for (scenario_index = 0; scenario_index < sizeof(substr_scenarios) /
                                                  sizeof(substr_scenarios[0]);
         ++scenario_index) {
        file = tmpfile();
        if (file == NULL || generator_init(&generator, file) != 0 ||
            emit_substr_program(&generator, substr_scenarios[scenario_index]) !=
                0 ||
            fseek(file, 0, SEEK_END) != 0 || ftell(file) <= 0) {
            generator_test_fail("synteticky program subStr selhal");
        }
        if (fclose(file) != 0) {
            generator_test_fail("fclose selhal");
        }
    }

    file = tmpfile();
    if (file == NULL || generator_init(&generator, file) != 0 ||
        emit_readline_program(&generator) != 0) {
        generator_test_fail("synteticky program readLine selhal");
    }
    generator_test_expect_text(file, readline_program_expected);
    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }
    generator_test_expect_failure(generator_emit_builtin_readline(NULL),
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
        generator_test_fail("generovani unikatnich jmen selhalo");
    }

    if (argc == 3) {
        if (strcmp(argv[1], "--export-factorial") == 0 &&
            export_factorial_program(argv[2]) != 0) {
            generator_test_fail("export rekurzivniho faktorialu selhal");
        }
        if (strcmp(argv[1], "--export-while") == 0 &&
            export_while_program(argv[2]) != 0) {
            generator_test_fail("export while selhal");
        }
        if (strcmp(argv[1], "--export-strlength") == 0 &&
            export_strlength_program(argv[2]) != 0) {
            generator_test_fail("export strLength selhal");
        }
        if (strcmp(argv[1], "--export-toint") == 0 &&
            export_toint_program(argv[2]) != 0) {
            generator_test_fail("export toInt selhal");
        }
        if (strcmp(argv[1], "--export-chr") == 0 &&
            export_chr_program(argv[2]) != 0) {
            generator_test_fail("export chr selhal");
        }
        if (strcmp(argv[1], "--export-readint") == 0 &&
            export_readint_program(argv[2]) != 0) {
            generator_test_fail("export readInt selhal");
        }
        if (strcmp(argv[1], "--export-readdouble") == 0 &&
            export_readdouble_program(argv[2]) != 0) {
            generator_test_fail("export readDouble selhal");
        }
        if (strcmp(argv[1], "--export-ord") == 0 &&
            export_ord_program(argv[2]) != 0) {
            generator_test_fail("export ord selhal");
        }
        if (strcmp(argv[1], "--export-readline") == 0 &&
            export_readline_program(argv[2]) != 0) {
            generator_test_fail("export readLine selhal");
        }
        if (strcmp(argv[1], "--export-factorial") != 0 &&
            strcmp(argv[1], "--export-while") != 0 &&
            strcmp(argv[1], "--export-strlength") != 0 &&
            strcmp(argv[1], "--export-toint") != 0 &&
            strcmp(argv[1], "--export-chr") != 0 &&
            strcmp(argv[1], "--export-readint") != 0 &&
            strcmp(argv[1], "--export-readdouble") != 0 &&
            strcmp(argv[1], "--export-ord") != 0 &&
            strcmp(argv[1], "--export-readline") != 0) {
            generator_test_fail("neplatny exportni argument");
        }
    } else if (argc == 4 && strcmp(argv[1], "--export-substr") == 0) {
        if (export_substr_program(argv[2], argv[3]) != 0) {
            generator_test_fail("export subStr selhal");
        }
    } else if (argc != 1) {
        generator_test_fail("neplatne argumenty testu");
    }

    puts("test_generator_builtins: OK");
    return 0;
}
