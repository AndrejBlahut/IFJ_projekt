/*
 * Ověřuje generování vestavěných funkcí přímo z AST.
 * Testuje volání strLength, chr, ord, subStr a toInt,
 * předávání argumentů a ukládání návratových hodnot.
 * Kontroluje přítomnost volání a připravuje výsledný
 * IFJcode26 pro následné spuštění v interpretu.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování vestavěných funkcí přímo z
 * AST. Testuje volání strLength, chr, ord, subStr a toInt, předávání
 * argumentů a ukládání návratových hodnot. Kontroluje přítomnost volání a
 * připravuje výsledný IFJcode26 pro následné spuštění v interpretu. Použij
 * např. generator_init, generator_emit_program, generator_destroy.
 */
#include "../generator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ověří podmínku a při jejím nesplnění ukončí test s chybou. */
static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "test_generator_builtin_ast_runtime: %s\n", message);
        exit(1);
    }
}

/* Inicializuje uzel AST představující volání funkce. */
static void init_call(AstNode *node, char *name, AstNode **arguments,
                      size_t count)
{
    node->kind = AST_CALL;
    node->as.call.name = name;
    node->as.call.arguments = arguments;
    node->as.call.count = count;
}

/* Inicializuje deklaraci proměnné s určeným typem a hodnotou. */
static void init_decl(AstNode *node, char *name, DataType type, AstNode *value)
{
    node->kind = AST_VAR_DECL;
    node->as.var_decl.name = name;
    node->as.var_decl.declared_type = type;
    node->as.var_decl.initializer = value;
}

int main(void)
{
    AstNode text = {0};
    AstNode letters = {0};
    AstNode index = {0};
    AstNode start = {0};
    AstNode end = {0};
    AstNode character_code = {0};
    AstNode double_value = {0};

    AstNode calls[5] = {{0}};
    AstNode declarations[5] = {{0}};
    AstNode block = {0};
    AstNode main_function = {0};
    AstNode program = {0};

    AstNode *length_args[] = {&text};
    AstNode *chr_args[] = {&character_code};
    AstNode *ord_args[] = {&letters, &index};
    AstNode *substring_args[] = {&text, &start, &end};
    AstNode *toint_args[] = {&double_value};

    AstNode *statements[] = {&declarations[0], &declarations[1],
                             &declarations[2], &declarations[3],
                             &declarations[4]};

    AstNode *functions[] = {&main_function};

    Generator generator;
    FILE *temporary = tmpfile();
    FILE *output_file;

    char output[32768];
    size_t count;

    const char *main_label;
    const char *main_end;

    const char *path = "build/tests/generated_builtin_ast.ifjcode26";

    /*
     * Pro běhový test se do main přidají instrukce WRITE.
     * Výstup má podobu: length|letter|ordinal|substring|converted
     */
    const char *writes = "WRITE LF@length\n"
                         "WRITE string@\\124\n"
                         "WRITE LF@letter\n"
                         "WRITE string@\\124\n"
                         "WRITE LF@ordinal\n"
                         "WRITE string@\\124\n"
                         "WRITE LF@substring\n"
                         "WRITE string@\\124\n"
                         "WRITE LF@converted\n";

    check(temporary != NULL, "tmpfile selhal");

    /* Připraví řetězcové a číselné literály pro testovaná volání. */
    text.kind = AST_STRING;
    text.as.string_literal.data = "ahoj";
    text.as.string_literal.length = 4;

    letters.kind = AST_STRING;
    letters.as.string_literal.data = "ABC";
    letters.as.string_literal.length = 3;

    index.kind = AST_INT;
    index.as.int_literal = 1;

    start.kind = AST_INT;
    start.as.int_literal = 1;

    end.kind = AST_INT;
    end.as.int_literal = 3;

    character_code.kind = AST_INT;
    character_code.as.int_literal = 65;

    double_value.kind = AST_DOUBLE;
    double_value.as.double_literal = 3.9;

    /*
     * Sestaví volání vestavěných funkcí s očekávanými výsledky:
     *
     * strLength("ahoj") = 4
     * chr(65) = "A"
     * ord("ABC", 1) = 66
     * subStr("ahoj", 1, 3) = "ho"
     * toInt(3.9) = 3
     */
    init_call(&calls[0], "strLength", length_args, 1);

    init_call(&calls[1], "chr", chr_args, 1);

    init_call(&calls[2], "ord", ord_args, 2);

    init_call(&calls[3], "subStr", substring_args, 3);

    init_call(&calls[4], "toInt", toint_args, 1);

    /* Připraví deklarace proměnných pro uložení výsledků funkcí. */
    init_decl(&declarations[0], "length", TYPE_INT, &calls[0]);

    init_decl(&declarations[1], "letter", TYPE_STRING, &calls[1]);

    init_decl(&declarations[2], "ordinal", TYPE_INT, &calls[2]);

    init_decl(&declarations[3], "substring", TYPE_STRING, &calls[3]);

    init_decl(&declarations[4], "converted", TYPE_INT, &calls[4]);

    /* Sestaví funkci main s pěti deklaracemi proměnných. */
    block.kind = AST_BLOCK;
    block.as.block.statements = statements;
    block.as.block.count = 5;

    main_function.kind = AST_FUNCTION;
    main_function.as.function.name = "main";
    main_function.as.function.is_main = true;
    main_function.as.function.return_type = TYPE_UNIT;
    main_function.as.function.body = &block;

    /* Sestaví celý program obsahující funkci main. */
    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 1;

    /* Vygeneruje program v jazyce IFJcode26 z připraveného AST. */
    check(generator_init(&generator, temporary) == 0, "generator_init selhal");

    {
        int result = generator_emit_program(&generator, &program);

        generator_destroy(&generator);

        check(result == 0, "generator_emit_program selhal");
    }

    /* Načte vygenerovaný program do paměti pro další kontroly. */
    check(fflush(temporary) == 0 && fseek(temporary, 0, SEEK_SET) == 0,
          "nelze cist vystup");

    count = fread(output, 1, sizeof(output) - 1, temporary);

    check(!ferror(temporary), "chyba cteni vystupu");

    check(count < sizeof(output) - 1 || fgetc(temporary) == EOF,
          "vystup je prilis dlouhy");

    output[count] = '\0';

    check(fclose(temporary) == 0, "fclose selhal");

    /* Ověří přítomnost volání všech pěti vestavěných funkcí. */
    check(strstr(output, "CALL %builtin_strLength\n") != NULL &&
              strstr(output, "CALL %builtin_chr\n") != NULL &&
              strstr(output, "CALL %builtin_ord\n") != NULL &&
              strstr(output, "CALL %builtin_subStr\n") != NULL &&
              strstr(output, "CALL %builtin_toInt\n") != NULL,
          "chybi volani nektere vestavene funkce");

    /* Vyhledá začátek a konec vygenerované funkce main. */
    main_label = strstr(output, "LABEL %main\n");

    check(main_label != NULL, "chybi main");

    main_end = strstr(main_label, "POPFRAME\nRETURN\n");

    check(main_end != NULL, "chybi konec main");

    /*
     * Uloží program pro následné spuštění v interpretu.
     * Před konec funkce main vloží pouze instrukce WRITE,
     * které vypíší výsledky jednotlivých vestavěných funkcí.
     */
    output_file = fopen(path, "wb");

    check(output_file != NULL, "nelze vytvorit IFJcode26");

    check(fwrite(output, 1, (size_t)(main_end - output), output_file) ==
              (size_t)(main_end - output),
          "chyba zapisu uvodu");

    check(fputs(writes, output_file) >= 0, "chyba zapisu WRITE");

    check(fputs(main_end, output_file) >= 0, "chyba zapisu zbytku");

    check(fclose(output_file) == 0, "chyba uzavreni vystupu");

    puts("test_generator_builtin_ast_runtime: OK");
    puts("Vystup: "
         "build/tests/generated_builtin_ast.ifjcode26");

    return 0;
}
