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

int main(void)
{
    static const char expected[] =
        ".IFJcode26\n"
        "DEFVAR GF@result\n"
        "MOVE GF@result int@2\n"
        "WRITE GF@result\n"
        "WRITE string@\\010\n"
        "EXIT int@0\n";
    static const char escape_input[] = {'A', '\n', '#', '\\', '\t', '\0'};
    static const char escape_expected[] = "string@A\\010\\035\\092\\009\\000";
    char temporary[32];
    char label[32];
    FILE *file = tmpfile();
    Generator generator;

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
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_string_constant(&generator, escape_input,
                                       sizeof(escape_input)) != 0) {
        fail("generovani escapovaneho retezce selhalo");
    }
    expect_text(file, escape_expected);
    if (fclose(file) != 0) {
        fail("fclose selhal");
    }

    if (generator_make_temporary(&generator, temporary, sizeof(temporary)) !=
            0 ||
        generator_make_temporary(&generator, temporary, sizeof(temporary)) !=
            0 ||
        strcmp(temporary, "%tmp1") != 0 ||
        generator_make_label(&generator, label, sizeof(label)) != 0 ||
        strcmp(label, "%label0") != 0) {
        fail("generovani unikatnich jmen selhalo");
    }

    puts("test_generator: OK");
    return EXIT_SUCCESS;
}
