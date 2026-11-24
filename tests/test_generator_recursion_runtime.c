/*
 * Ověřuje generování rekurzivního volání funkce countdown.
 * Testuje předávání argumentů, podmínky a návratové hodnoty.
 * Kontroluje aritmetické operace při rekurzi a vytváří
 * výsledný IFJcode26 pro následné spuštění v interpretu.
 */
#include "../generator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Ověří podmínku a při jejím nesplnění ukončí test s chybou. */
static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "ERROR: %s\n", message);
        exit(1);
    }
}

int main(void)
{
    /*
     * Testovaný program:
     *
     * countdown(n):
     *     if n > 0 {
     *         var previous = countdown(n - 1)
     *         return previous + 1
     *     }
     *     return 0
     *
     * main:
     *     var result = countdown(4)
     */

    AstNode program = {0};

    AstNode fn_main = {0};
    AstNode body_main = {0};
    AstNode main_call = {0};
    AstNode main_result = {0};
    AstNode main_four = {0};

    AstNode fn_countdown = {0};
    AstNode body_countdown = {0};

    AstNode condition = {0};
    AstNode condition_n = {0};
    AstNode condition_zero = {0};

    AstNode if_node = {0};
    AstNode if_body = {0};

    AstNode recursive_call = {0};
    AstNode recursive_argument = {0};
    AstNode recursive_n = {0};
    AstNode recursive_one = {0};

    AstNode previous_decl = {0};
    AstNode return_previous = {0};
    AstNode previous_identifier = {0};
    AstNode return_one = {0};
    AstNode plus = {0};

    AstNode final_return = {0};
    AstNode final_zero = {0};

    AstNode *functions[] = {
        &fn_countdown,
        &fn_main
    };

    FunctionParam parameters[] = {
        {"n", TYPE_INT}
    };

    AstNode *main_arguments[] = {
        &main_four
    };

    AstNode *recursive_arguments[] = {
        &recursive_argument
    };

    AstNode *main_statements[] = {
        &main_result
    };

    AstNode *if_statements[] = {
        &previous_decl,
        &return_previous
    };

    AstNode *countdown_statements[] = {
        &if_node,
        &final_return
    };

    Generator generator;
    FILE *temporary;
    FILE *output_file;

    char buffer[32768];
    size_t length;

    const char *main_label;
    const char *main_end;

    const char *write_instruction =
        "WRITE LF@result\n";

    const char *output_path =
        "build/tests/generated_recursion.ifjcode26";

    /* Připraví vstupní hodnotu pro volání countdown(4). */
    main_four.kind = AST_INT;
    main_four.as.int_literal = 4;

    main_call.kind = AST_CALL;
    main_call.as.call.name = "countdown";
    main_call.as.call.arguments = main_arguments;
    main_call.as.call.count = 1;

    main_result.kind = AST_VAR_DECL;
    main_result.as.var_decl.name = "result";
    main_result.as.var_decl.declared_type = TYPE_INT;
    main_result.as.var_decl.is_mutable = true;
    main_result.as.var_decl.initializer = &main_call;

    body_main.kind = AST_BLOCK;
    body_main.as.block.statements = main_statements;
    body_main.as.block.count = 1;

    fn_main.kind = AST_FUNCTION;
    fn_main.as.function.name = "main";
    fn_main.as.function.is_main = true;
    fn_main.as.function.return_type = TYPE_UNIT;
    fn_main.as.function.body = &body_main;

    /* Připraví podmínku n > 0 pro rekurzivní volání. */
    condition_n.kind = AST_IDENTIFIER;
    condition_n.as.identifier = "n";

    condition_zero.kind = AST_INT;
    condition_zero.as.int_literal = 0;

    condition.kind = AST_BINARY;
    condition.as.binary.op = AST_OP_GREATER;
    condition.as.binary.left = &condition_n;
    condition.as.binary.right = &condition_zero;

    /* Připraví argument rekurzivního volání n - 1. */
    recursive_n.kind = AST_IDENTIFIER;
    recursive_n.as.identifier = "n";

    recursive_one.kind = AST_INT;
    recursive_one.as.int_literal = 1;

    recursive_argument.kind = AST_BINARY;
    recursive_argument.as.binary.op = AST_OP_SUBTRACT;
    recursive_argument.as.binary.left = &recursive_n;
    recursive_argument.as.binary.right = &recursive_one;

    /* Sestaví rekurzivní volání countdown(n - 1). */
    recursive_call.kind = AST_CALL;
    recursive_call.as.call.name = "countdown";
    recursive_call.as.call.arguments = recursive_arguments;
    recursive_call.as.call.count = 1;

    /* Připraví deklaraci previous = countdown(n - 1). */
    previous_decl.kind = AST_VAR_DECL;
    previous_decl.as.var_decl.name = "previous";
    previous_decl.as.var_decl.declared_type = TYPE_INT;
    previous_decl.as.var_decl.is_mutable = true;
    previous_decl.as.var_decl.initializer = &recursive_call;

    /* Připraví návratový výraz previous + 1. */
    previous_identifier.kind = AST_IDENTIFIER;
    previous_identifier.as.identifier = "previous";

    return_one.kind = AST_INT;
    return_one.as.int_literal = 1;

    plus.kind = AST_BINARY;
    plus.as.binary.op = AST_OP_ADD;
    plus.as.binary.left = &previous_identifier;
    plus.as.binary.right = &return_one;

    return_previous.kind = AST_RETURN;
    return_previous.as.return_stmt.value = &plus;

    /* Sestaví větev if pro pokračování rekurze. */
    if_body.kind = AST_BLOCK;
    if_body.as.block.statements = if_statements;
    if_body.as.block.count = 2;

    if_node.kind = AST_IF;
    if_node.as.if_stmt.condition = &condition;
    if_node.as.if_stmt.then_block = &if_body;
    if_node.as.if_stmt.else_block = NULL;

    /* Připraví základní případ rekurze s návratovou hodnotou 0. */
    final_zero.kind = AST_INT;
    final_zero.as.int_literal = 0;

    final_return.kind = AST_RETURN;
    final_return.as.return_stmt.value = &final_zero;

    /* Sestaví tělo rekurzivní funkce countdown. */
    body_countdown.kind = AST_BLOCK;
    body_countdown.as.block.statements =
        countdown_statements;
    body_countdown.as.block.count = 2;

    fn_countdown.kind = AST_FUNCTION;
    fn_countdown.as.function.name = "countdown";
    fn_countdown.as.function.params = parameters;
    fn_countdown.as.function.param_count = 1;
    fn_countdown.as.function.return_type = TYPE_INT;
    fn_countdown.as.function.body = &body_countdown;

    /* Sestaví AST celého programu se dvěma funkcemi. */
    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 2;

    /* Vygeneruje cílový program do dočasného souboru. */
    temporary = tmpfile();
    check(temporary != NULL, "tmpfile selhal");

    check(
        generator_init(&generator, temporary) == 0,
        "generator_init selhal"
    );

    check(
        generator_emit_program(
            &generator, &program) == 0,
        "generator_emit_program selhal"
    );

    generator_destroy(&generator);

    /* Načte vygenerovaný program pro následnou kontrolu. */
    check(
        fflush(temporary) == 0,
        "fflush selhal"
    );

    check(
        fseek(temporary, 0, SEEK_SET) == 0,
        "fseek selhal"
    );

    length = fread(
        buffer, 1, sizeof(buffer) - 1, temporary
    );

    check(
        !ferror(temporary),
        "chyba cteni"
    );

    check(
        length < sizeof(buffer) - 1 ||
        fgetc(temporary) == EOF,
        "prilis dlouhy vystup"
    );

    buffer[length] = '\0';

    check(
        fclose(temporary) == 0,
        "fclose selhal"
    );

    /* Ověří přítomnost instrukcí potřebných pro rekurzi. */
    check(
        strstr(buffer, "CALL %countdown\n") != NULL,
        "chybi volani countdown"
    );

    check(
        strstr(buffer, "SUB LF@") != NULL,
        "chybi vypocet n - 1"
    );

    check(
        strstr(buffer, "ADD LF@") != NULL,
        "chybi vypocet previous + 1"
    );

    /*
     * Vloží instrukci WRITE před konec funkce main,
     * aby bylo možné ověřit výsledek v interpretu.
     */
    main_label = strstr(
        buffer, "LABEL %main\n"
    );

    check(
        main_label != NULL,
        "chybi main"
    );

    main_end = strstr(
        main_label, "POPFRAME\nRETURN\n"
    );

    check(
        main_end != NULL,
        "chybi konec main"
    );

    /* Uloží upravený program do souboru IFJcode26. */
    output_file = fopen(output_path, "wb");

    check(
        output_file != NULL,
        "nelze vytvorit vystupni soubor"
    );

    check(
        fwrite(
            buffer, 1,
            (size_t)(main_end - buffer),
            output_file
        ) == (size_t)(main_end - buffer),
        "chyba zapisu programu"
    );

    check(
        fputs(write_instruction, output_file) >= 0,
        "chyba zapisu WRITE"
    );

    check(
        fputs(main_end, output_file) >= 0,
        "chyba zapisu konce"
    );

    check(
        fclose(output_file) == 0,
        "chyba uzavreni vystupu"
    );

    puts("test_generator_recursion_runtime: OK");
    puts("Vystup: build/tests/generated_recursion.ifjcode26");

    return 0;
}
