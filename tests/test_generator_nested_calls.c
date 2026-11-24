/*
 * Ověřuje generování vnořených volání funkcí z AST.
 * Testuje předávání složených argumentů, pořadí volání
 * a správnou práci s dočasnými rámci.
 * Kontroluje také generování rekurzivního volání funkce
 * a připravuje IFJcode26 pro ověření v interpretu.
 */
#include "../generator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ověří podmínku a při jejím nesplnění ukončí test s chybou. */
static void check(int ok, const char *message)
{
    if (!ok) {
        fprintf(stderr,
                "test_generator_nested_calls: %s\n",
                message);
        exit(1);
    }
}

/*
 * Uloží skutečný výstup generátoru do souboru.
 * Před konec funkce main vloží pouze instrukci WRITE LF@result,
 * aby bylo možné ověřit výsledek v interpretu.
 */
static void save_interpreter_program(
    const char *output,
    const char *main_label)
{
    const char *end;
    const char *instruction = "WRITE LF@result\n";
    const char *path =
        "build/tests/generated_nested.ifjcode26";

    FILE *file;
    size_t prefix_length;
    size_t suffix_length;
    size_t instruction_length = strlen(instruction);

    check(
        output != NULL && main_label != NULL,
        "neplatny vystup generatoru"
    );

    end = strstr(main_label, "POPFRAME\nRETURN\n");

    check(
        end != NULL,
        "chybi konec funkce main"
    );

    prefix_length = (size_t)(end - output);
    suffix_length = strlen(end);

    file = fopen(path, "wb");

    check(
        file != NULL,
        "nelze otevrit vystupni soubor"
    );

    check(
        fwrite(output, 1, prefix_length, file)
            == prefix_length,
        "chyba zapisu zacatku programu"
    );

    check(
        fwrite(
            instruction, 1,
            instruction_length, file
        ) == instruction_length,
        "chyba zapisu instrukce WRITE"
    );

    check(
        fwrite(end, 1, suffix_length, file)
            == suffix_length,
        "chyba zapisu konce programu"
    );

    check(
        fclose(file) == 0,
        "chyba pri uzavirani souboru"
    );
}

int main(void)
{
    AstNode int1 = {0};
    AstNode int2 = {0};
    AstNode int3 = {0};
    AstNode addition = {0};

    AstNode inner_call = {0};
    AstNode outer_call = {0};
    AstNode result = {0};

    AstNode main_body = {0};
    AstNode main_fn = {0};

    AstNode inc_arg = {0};
    AstNode inc_one = {0};
    AstNode inc_plus = {0};
    AstNode inc_ret = {0};
    AstNode inc_body = {0};
    AstNode inc_fn = {0};

    AstNode combine_a = {0};
    AstNode combine_b = {0};
    AstNode combine_plus = {0};
    AstNode combine_ret = {0};
    AstNode combine_body = {0};
    AstNode combine_fn = {0};

    AstNode recurse_arg = {0};
    AstNode recurse_call = {0};
    AstNode recurse_ret = {0};
    AstNode recurse_body = {0};
    AstNode recurse_fn = {0};

    AstNode program = {0};

    AstNode *inner_args[] = {
        &int3
    };

    AstNode *outer_args[] = {
        &addition,
        &inner_call
    };

    AstNode *recurse_args[] = {
        &recurse_arg
    };

    AstNode *main_statements[] = {
        &result
    };

    AstNode *inc_statements[] = {
        &inc_ret
    };

    AstNode *combine_statements[] = {
        &combine_ret
    };

    AstNode *recurse_statements[] = {
        &recurse_ret
    };

    AstNode *functions[] = {
        &inc_fn,
        &combine_fn,
        &recurse_fn,
        &main_fn
    };

    FunctionParam inc_params[] = {
        {"n", TYPE_INT}
    };

    FunctionParam combine_params[] = {
        {"a", TYPE_INT},
        {"b", TYPE_INT}
    };

    FunctionParam recurse_params[] = {
        {"n", TYPE_INT}
    };

    Generator generator;
    FILE *file = tmpfile();

    char output[32768];
    size_t length;

    const char *main_label;
    const char *call_inc;
    const char *call_combine;
    const char *recurse_label;
    const char *second_createframe;

    check(
        file != NULL,
        "tmpfile selhal"
    );

    /* Připraví základní celočíselné literály. */
    int1.kind = AST_INT;
    int1.as.int_literal = 1;

    int2.kind = AST_INT;
    int2.as.int_literal = 2;

    int3.kind = AST_INT;
    int3.as.int_literal = 3;

    /* Připraví aritmetický výraz 1 + 2 pro první argument. */
    addition.kind = AST_BINARY;
    addition.as.binary.op = AST_OP_ADD;
    addition.as.binary.left = &int1;
    addition.as.binary.right = &int2;

    /* Sestaví vnitřní volání funkce inc(3). */
    inner_call.kind = AST_CALL;
    inner_call.as.call.name = "inc";
    inner_call.as.call.arguments = inner_args;
    inner_call.as.call.count = 1;

    /*
     * Sestaví vnější volání combine(1 + 2, inc(3)).
     * Druhý argument obsahuje vnořené volání jiné funkce.
     */
    outer_call.kind = AST_CALL;
    outer_call.as.call.name = "combine";
    outer_call.as.call.arguments = outer_args;
    outer_call.as.call.count = 2;

    /*
     * Funkce main uloží výsledek vnořeného volání:
     * var result: Int = combine(1 + 2, inc(3))
     */
    result.kind = AST_VAR_DECL;
    result.as.var_decl.name = "result";
    result.as.var_decl.declared_type = TYPE_INT;
    result.as.var_decl.is_mutable = true;
    result.as.var_decl.initializer = &outer_call;

    main_body.kind = AST_BLOCK;
    main_body.as.block.statements = main_statements;
    main_body.as.block.count = 1;

    main_fn.kind = AST_FUNCTION;
    main_fn.as.function.name = "main";
    main_fn.as.function.is_main = true;
    main_fn.as.function.return_type = TYPE_UNIT;
    main_fn.as.function.body = &main_body;

    /*
     * Sestaví funkci inc(n), která vrací hodnotu n + 1.
     * Slouží jako vnitřní volání ve funkci main.
     */
    inc_arg.kind = AST_IDENTIFIER;
    inc_arg.as.identifier = "n";

    inc_one.kind = AST_INT;
    inc_one.as.int_literal = 1;

    inc_plus.kind = AST_BINARY;
    inc_plus.as.binary.op = AST_OP_ADD;
    inc_plus.as.binary.left = &inc_arg;
    inc_plus.as.binary.right = &inc_one;

    inc_ret.kind = AST_RETURN;
    inc_ret.as.return_stmt.value = &inc_plus;

    inc_body.kind = AST_BLOCK;
    inc_body.as.block.statements = inc_statements;
    inc_body.as.block.count = 1;

    inc_fn.kind = AST_FUNCTION;
    inc_fn.as.function.name = "inc";
    inc_fn.as.function.return_type = TYPE_INT;
    inc_fn.as.function.params = inc_params;
    inc_fn.as.function.param_count = 1;
    inc_fn.as.function.body = &inc_body;

    /*
     * Sestaví funkci combine(a, b), která vrací součet a + b.
     * Funkce přijímá dva celočíselné argumenty.
     */
    combine_a.kind = AST_IDENTIFIER;
    combine_a.as.identifier = "a";

    combine_b.kind = AST_IDENTIFIER;
    combine_b.as.identifier = "b";

    combine_plus.kind = AST_BINARY;
    combine_plus.as.binary.op = AST_OP_ADD;
    combine_plus.as.binary.left = &combine_a;
    combine_plus.as.binary.right = &combine_b;

    combine_ret.kind = AST_RETURN;
    combine_ret.as.return_stmt.value = &combine_plus;

    combine_body.kind = AST_BLOCK;
    combine_body.as.block.statements = combine_statements;
    combine_body.as.block.count = 1;

    combine_fn.kind = AST_FUNCTION;
    combine_fn.as.function.name = "combine";
    combine_fn.as.function.return_type = TYPE_INT;
    combine_fn.as.function.params = combine_params;
    combine_fn.as.function.param_count = 2;
    combine_fn.as.function.body = &combine_body;

    /*
     * Připraví rekurzivní funkci recurse(n), která vrací recurse(n).
     * Funkce se za běhu nevolá, protože nemá ukončovací podmínku.
     * Testuje se pouze správné generování rekurzivní instrukce CALL.
     */
    recurse_arg.kind = AST_IDENTIFIER;
    recurse_arg.as.identifier = "n";

    recurse_call.kind = AST_CALL;
    recurse_call.as.call.name = "recurse";
    recurse_call.as.call.arguments = recurse_args;
    recurse_call.as.call.count = 1;

    recurse_ret.kind = AST_RETURN;
    recurse_ret.as.return_stmt.value = &recurse_call;

    recurse_body.kind = AST_BLOCK;
    recurse_body.as.block.statements = recurse_statements;
    recurse_body.as.block.count = 1;

    recurse_fn.kind = AST_FUNCTION;
    recurse_fn.as.function.name = "recurse";
    recurse_fn.as.function.return_type = TYPE_INT;
    recurse_fn.as.function.params = recurse_params;
    recurse_fn.as.function.param_count = 1;
    recurse_fn.as.function.body = &recurse_body;

    /* Sestaví AST celého programu se čtyřmi funkcemi. */
    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 4;

    /* Vygeneruje výsledný program v jazyce IFJcode26. */
    check(
        generator_init(&generator, file) == 0,
        "generator_init selhal"
    );

    check(
        generator_emit_program(
            &generator, &program
        ) == 0,
        "generator_emit_program selhal"
    );

    generator_destroy(&generator);

    /* Načte vygenerovaný program pro kontrolu instrukcí. */
    check(
        fflush(file) == 0 &&
        fseek(file, 0, SEEK_SET) == 0,
        "cteni vystupu selhalo"
    );

    length = fread(
        output, 1, sizeof(output) - 1, file
    );

    check(
        !ferror(file),
        "chyba pri cteni vystupu"
    );

    check(
        !(
            length == sizeof(output) - 1 &&
            fgetc(file) != EOF
        ),
        "vystup je prilis dlouhy"
    );

    output[length] = '\0';

    check(
        fclose(file) == 0,
        "fclose selhal"
    );

    /* Ověří hlavičku programu a přítomnost funkce main. */
    check(
        strstr(output, ".IFJcode26\n") != NULL,
        "chybi hlavicka IFJcode26"
    );

    main_label = strstr(
        output, "LABEL %main\n"
    );

    check(
        main_label != NULL,
        "chybi LABEL %main"
    );

    /* Ověří správné pořadí vnitřního a vnějšího volání. */
    call_inc = strstr(
        main_label, "CALL %inc\n"
    );

    call_combine = strstr(
        main_label, "CALL %combine\n"
    );

    check(
        call_inc != NULL &&
        call_combine != NULL &&
        call_inc < call_combine,
        "spatne poradi vnorenych volani"
    );

    /* Ověří výpočet složeného argumentu a předání obou hodnot. */
    check(
        strstr(main_label, "ADD LF@") != NULL,
        "chybi vypocet slozeneho argumentu"
    );

    check(
        strstr(main_label, "MOVE TF@a LF@") != NULL,
        "chybi prvni argument combine"
    );

    check(
        strstr(main_label, "MOVE TF@b LF@") != NULL,
        "chybi druhy argument combine"
    );

    /*
     * Nový dočasný rámec pro combine musí vzniknout
     * až po návratu z vnitřního volání inc.
     */
    second_createframe = strstr(
        call_inc, "CREATEFRAME\n"
    );

    check(
        second_createframe != NULL &&
        second_createframe < call_combine,
        "chybne poradi CREATEFRAME"
    );

    /* Ověří přítomnost rekurzivního volání ve funkci recurse. */
    recurse_label = strstr(
        output, "LABEL %recurse\n"
    );

    check(
        recurse_label != NULL &&
        strstr(
            recurse_label, "CALL %recurse\n"
        ) != NULL,
        "chybi rekurzivni CALL"
    );

    /*
     * Uloží IFJcode26 pro následné spuštění v interpretu.
     * Do funkce main přidá pouze instrukci WRITE LF@result,
     * aby bylo možné ověřit výslednou hodnotu.
     */
    save_interpreter_program(
        output, main_label
    );

    puts("test_generator_nested_calls: OK");
    puts(
        "IFJcode26 ulozen do "
        "build/tests/generated_nested.ifjcode26"
    );

    return 0;
}
