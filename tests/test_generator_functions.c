/*
 * Ověřuje generování uživatelských funkcí a jejich volání.
 * Testuje předávání dvou celočíselných argumentů,
 * návratovou hodnotu funkce a její uložení do proměnné.
 * Vygenerovaný IFJcode26 porovnává s očekávaným výstupem.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování uživatelských funkcí a
 * jejich volání. Testuje předávání dvou celočíselných argumentů, návratovou
 * hodnotu funkce a její uložení do proměnné. Vygenerovaný IFJcode26
 * porovnává s očekávaným výstupem. použij třeba generator_init,
 * generator_emit_program, generator_destroy.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>

int main(void)
{
    static const char expected[] = ".IFJcode26\n"
                                   "CREATEFRAME\n"
                                   "CALL %main\n"
                                   "EXIT int@0\n"
                                   "LABEL %first\n"
                                   "PUSHFRAME\n"
                                   "PUSHS LF@a\n"
                                   "POPFRAME\n"
                                   "RETURN\n"
                                   "LABEL %main\n"
                                   "PUSHFRAME\n"
                                   "DEFVAR LF@res\n"
                                   "CREATEFRAME\n"
                                   "DEFVAR TF@a\n"
                                   "MOVE TF@a int@7\n"
                                   "DEFVAR TF@b\n"
                                   "MOVE TF@b int@9\n"
                                   "CALL %first\n"
                                   "POPS LF@res\n"
                                   "POPFRAME\n"
                                   "RETURN\n";

    AstNode a = {0};
    AstNode returned = {0};
    AstNode first_body = {0};
    AstNode first_fn = {0};
    AstNode arg7 = {0};
    AstNode arg9 = {0};
    AstNode call = {0};
    AstNode decl = {0};
    AstNode main_body = {0};
    AstNode main_fn = {0};
    AstNode program = {0};

    AstNode *first_statements[] = {&returned};
    AstNode *main_statements[] = {&decl};
    AstNode *args[] = {&arg7, &arg9};
    AstNode *functions[] = {&first_fn, &main_fn};

    FunctionParam params[] = {{"a", TYPE_INT}, {"b", TYPE_INT}};

    Generator generator;
    FILE *file = tmpfile();

    /* Připraví návratovou hodnotu funkce first. */
    a.kind = AST_IDENTIFIER;
    a.as.identifier = "a";

    returned.kind = AST_RETURN;
    returned.as.return_stmt.value = &a;

    /* Sestaví funkci first se dvěma celočíselnými parametry. */
    first_body.kind = AST_BLOCK;
    first_body.as.block.statements = first_statements;
    first_body.as.block.count = 1;

    first_fn.kind = AST_FUNCTION;
    first_fn.as.function.name = "first";
    first_fn.as.function.return_type = TYPE_INT;
    first_fn.as.function.params = params;
    first_fn.as.function.param_count = 2;
    first_fn.as.function.body = &first_body;

    /* Připraví argumenty 7 a 9 pro volání funkce first. */
    arg7.kind = AST_INT;
    arg7.as.int_literal = 7;

    arg9.kind = AST_INT;
    arg9.as.int_literal = 9;

    call.kind = AST_CALL;
    call.as.call.name = "first";
    call.as.call.arguments = args;
    call.as.call.count = 2;

    /* Připraví deklaraci proměnné res s návratovou hodnotou funkce. */
    decl.kind = AST_VAR_DECL;
    decl.as.var_decl.name = "res";
    decl.as.var_decl.declared_type = TYPE_INT;
    decl.as.var_decl.initializer = &call;

    /* Sestaví funkci main a celý testovaný program. */
    main_body.kind = AST_BLOCK;
    main_body.as.block.statements = main_statements;
    main_body.as.block.count = 1;

    main_fn.kind = AST_FUNCTION;
    main_fn.as.function.name = "main";
    main_fn.as.function.is_main = true;
    main_fn.as.function.return_type = TYPE_UNIT;
    main_fn.as.function.body = &main_body;

    program.kind = AST_PROGRAM;
    program.as.program.functions = functions;
    program.as.program.count = 2;

    /* Vygeneruje program a porovná jej s očekávaným výstupem. */
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_program(&generator, &program) != 0) {
        generator_test_fail("generovani funkce selhalo");
    }

    generator_test_expect_text(file, expected);
    generator_destroy(&generator);

    if (fclose(file) != 0) {
        generator_test_fail("fclose selhal");
    }

    puts("test_generator_functions: OK");
    return 0;
}
