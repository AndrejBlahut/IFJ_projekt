/*
 * Ověřuje generování návratové hodnoty z aritmetického výrazu.
 * Testuje funkci se dvěma celočíselnými parametry a příkazem return.
 * Kontroluje správné vygenerování instrukce ADD a uložení výsledku
 * na zásobník pomocí instrukce PUSHS.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav test generátoru v C: Ověřuje generování návratové hodnoty z
 * aritmetického výrazu. Testuje funkci se dvěma celočíselnými parametry a
 * příkazem return. Kontroluje správné vygenerování instrukce ADD a uložení
 * výsledku na zásobník pomocí instrukce PUSHS. použij třeba generator_init,
 * generator_emit_program, generator_destroy.
 */
#include "../generator.h"
#include "generator_test_common.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    /* Připraví uzly AST pro funkce, aritmetický výraz a návratovou hodnotu. */
    AstNode a = {0}, b = {0}, sum = {0};
    AstNode ret = {0}, funbody = {0}, fn = {0};
    AstNode mainbody = {0}, mainfn = {0}, program = {0};

    AstNode *funstmts[] = {&ret};
    AstNode *functions[] = {&fn, &mainfn};

    /* Definuje dva celočíselné parametry funkce sum. */
    FunctionParam params[] = {{"a", TYPE_INT}, {"b", TYPE_INT}};

    Generator generator;
    FILE *file = tmpfile();

    char output[4096];
    size_t length;

    /* Připraví identifikátory parametrů a a b. */
    a.kind = AST_IDENTIFIER;
    a.as.identifier = "a";

    b.kind = AST_IDENTIFIER;
    b.as.identifier = "b";

    /* Sestaví aritmetický výraz a + b. */
    sum.kind = AST_BINARY;
    sum.as.binary.op = AST_OP_ADD;
    sum.as.binary.left = &a;
    sum.as.binary.right = &b;

    /* Vytvoří příkaz return s výsledkem součtu. */
    ret.kind = AST_RETURN;
    ret.as.return_stmt.value = &sum;

    /* Připraví tělo funkce obsahující příkaz return. */
    funbody.kind = AST_BLOCK;
    funbody.as.block.count = 1;
    funbody.as.block.statements = funstmts;

    /* Definuje funkci sum se dvěma parametry a návratovým typem Int. */
    fn.kind = AST_FUNCTION;
    fn.as.function.name = "sum";
    fn.as.function.return_type = TYPE_INT;
    fn.as.function.params = params;
    fn.as.function.param_count = 2;
    fn.as.function.body = &funbody;

    /* Připraví prázdnou hlavní funkci main. */
    mainbody.kind = AST_BLOCK;

    mainfn.kind = AST_FUNCTION;
    mainfn.as.function.name = "main";
    mainfn.as.function.is_main = true;
    mainfn.as.function.return_type = TYPE_UNIT;
    mainfn.as.function.body = &mainbody;

    /* Sestaví program obsahující funkce sum a main. */
    program.kind = AST_PROGRAM;
    program.as.program.count = 2;
    program.as.program.functions = functions;

    /* Vygeneruje IFJcode26 z připraveného AST. */
    if (file == NULL || generator_init(&generator, file) != 0 ||
        generator_emit_program(&generator, &program) != 0) {
        generator_test_fail("return a+b se nepodarilo vygenerovat");
    }

    generator_destroy(&generator);

    /* Připraví výstupní soubor ke čtení vygenerovaného kódu. */
    if (fflush(file) != 0 || fseek(file, 0, SEEK_SET) != 0) {
        generator_test_fail("nepodarilo se precist vystup");
    }

    /* Načte vygenerovaný program do paměti. */
    length = fread(output, 1, sizeof(output) - 1, file);
    output[length] = '\0';

    fclose(file);

    /*
     * Ověří, že generátor vytvořil instrukci ADD pro součet
     * parametrů a následně instrukci PUSHS pro předání
     * vypočtené návratové hodnoty na zásobník.
     */
    if (strstr(output, "ADD LF@%tmp0 LF@a LF@b\n") == NULL ||
        strstr(output, "PUSHS LF@%tmp0\n") == NULL) {
        generator_test_fail("return nevklada soucet na zasobnik");
    }

    puts("test_generator_return_expr: OK");
    return 0;
}
