/*
 * Ověřuje generování programu s vestavěnými vstupními funkcemi.
 * Testuje volání readLine, readInt a readDouble včetně vnořeného
 * převodu toInt(readDouble()).
 * Kontroluje přítomnost potřebných volání a připravuje
 * vygenerovaný IFJcode26 pro spuštění v interpretu.
 */
#include "../generator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ověří podmínku a při jejím nesplnění ukončí test s chybou. */
static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr,
                "test_generator_builtin_input_runtime: %s\n",
                message);
        exit(1);
    }
}

/* Inicializuje uzel AST představující volání funkce. */
static void init_call(
    AstNode *node,
    char *name,
    AstNode **arguments,
    size_t count)
{
    node->kind = AST_CALL;
    node->as.call.name = name;
    node->as.call.arguments = arguments;
    node->as.call.count = count;
}

/* Inicializuje deklaraci proměnné s určeným typem a hodnotou. */
static void init_decl(
    AstNode *node,
    char *name,
    DataType type,
    AstNode *value)
{
    node->kind = AST_VAR_DECL;
    node->as.var_decl.name = name;
    node->as.var_decl.declared_type = type;
    node->as.var_decl.is_mutable = true;
    node->as.var_decl.initializer = value;
}

int main(void)
{
    AstNode program = {0};
    AstNode main_function = {0};
    AstNode main_body = {0};

    AstNode read_line = {0};
    AstNode read_int = {0};
    AstNode read_double = {0};
    AstNode to_int = {0};

    AstNode decl_line = {0};
    AstNode decl_number = {0};
    AstNode decl_converted = {0};

    AstNode *to_int_args[] = {
        &read_double
    };

    AstNode *statements[] = {
        &decl_line,
        &decl_number,
        &decl_converted
    };

    AstNode *functions[] = {
        &main_function
    };

    Generator generator;
    FILE *temporary;
    FILE *output_file;

    char output[32768];
    size_t length;

    const char *main_label;
    const char *main_end;

    const char *path =
        "build/tests/generated_builtin_input.ifjcode26";

    const char *writes =
        "WRITE LF@line\n"
        "WRITE string@\\124\n"
        "WRITE LF@number\n"
        "WRITE string@\\124\n"
        "WRITE LF@converted\n";

    /*
     * Sestaví AST testovaného programu:
     *
     * var line: String = readLine()
     * var number: Int = readInt()
     * var converted: Int = toInt(readDouble())
     */
    init_call(
        &read_line, "readLine", NULL, 0);

    init_call(
        &read_int, "readInt", NULL, 0);

    init_call(
        &read_double, "readDouble", NULL, 0);

    init_call(
        &to_int, "toInt", to_int_args, 1);

    /* Připraví deklarace proměnných s výsledky volání. */
    init_decl(
        &decl_line,
        "line",
        TYPE_STRING,
        &read_line
    );

    init_decl(
        &decl_number,
        "number",
        TYPE_INT,
        &read_int
    );

    init_decl(
        &decl_converted,
        "converted",
        TYPE_INT,
        &to_int
    );

    /* Sestaví tělo funkce main ze tří deklarací proměnných. */
    main_body.kind = AST_BLOCK;
    main_body.as.block.statements = statements;
    main_body.as.block.count = 3;

    main_function.kind = AST_FUNCTION;
    main_function.as.function.name = "main";
    main_function.as.function.is_main = true;
    main_function.as.function.return_type = TYPE_UNIT;
    main_function.as.function.body = &main_body;

    /* Sestaví celý program obsahující funkci main. */
    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 1;

    /* Vygeneruje program v jazyce IFJcode26 do dočasného souboru. */
    temporary = tmpfile();
    check(temporary != NULL, "tmpfile selhal");

    check(
        generator_init(&generator, temporary) == 0,
        "generator_init selhal"
    );

    {
        int result = generator_emit_program(
            &generator, &program);

        generator_destroy(&generator);

        check(
            result == 0,
            "generator_emit_program selhal"
        );
    }

    /* Načte vygenerovaný program do paměti pro následné kontroly. */
    check(
        fflush(temporary) == 0 &&
        fseek(temporary, 0, SEEK_SET) == 0,
        "nelze cist vystup"
    );

    length = fread(
        output,
        1,
        sizeof(output) - 1,
        temporary
    );

    check(
        !ferror(temporary),
        "chyba pri cteni vystupu"
    );

    check(
        length < sizeof(output) - 1 ||
        fgetc(temporary) == EOF,
        "vystup je prilis dlouhy"
    );

    output[length] = '\0';

    check(
        fclose(temporary) == 0,
        "fclose selhal"
    );

    /*
     * Ověří přítomnost všech tří vstupních funkcí
     * a vnořeného volání funkce toInt.
     */
    check(
        strstr(
            output, "CALL %builtin_readLine\n") != NULL,
        "chybi readLine"
    );

    check(
        strstr(
            output, "CALL %builtin_readInt\n") != NULL,
        "chybi readInt"
    );

    check(
        strstr(
            output, "CALL %builtin_readDouble\n") != NULL,
        "chybi readDouble"
    );

    check(
        strstr(
            output, "CALL %builtin_toInt\n") != NULL,
        "chybi toInt"
    );

    /* Vyhledá začátek a konec vygenerované funkce main. */
    main_label = strstr(
        output, "LABEL %main\n"
    );

    check(
        main_label != NULL,
        "chybi funkce main"
    );

    main_end = strstr(
        main_label, "POPFRAME\nRETURN\n"
    );

    check(
        main_end != NULL,
        "chybi konec main"
    );

    /*
     * Pro běhový test vloží před konec funkce main
     * instrukce WRITE pro výpis všech tří výsledků.
     * Jednotlivé hodnoty oddělí znakem '|'.
     */
    output_file = fopen(path, "wb");

    check(
        output_file != NULL,
        "nelze vytvorit vystupni soubor"
    );

    {
        size_t prefix_length =
            (size_t)(main_end - output);

        check(
            fwrite(
                output,
                1,
                prefix_length,
                output_file
            ) == prefix_length,
            "chyba zapisu programu"
        );
    }

    check(
        fputs(writes, output_file) >= 0,
        "chyba zapisu WRITE"
    );

    check(
        fputs(main_end, output_file) >= 0,
        "chyba zapisu konce programu"
    );

    check(
        fclose(output_file) == 0,
        "chyba uzavreni souboru"
    );

    puts("test_generator_builtin_input_runtime: OK");
    puts(
        "Vystup: "
        "build/tests/generated_builtin_input.ifjcode26"
    );

    return 0;
}
