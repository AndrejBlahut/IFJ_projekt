/*
 * Ověřuje sémantickou kontrolu volání funkcí.
 * Testuje správný počet a datové typy předaných argumentů.
 * Kontroluje povolenou implicitní konverzi Int na Double
 * a odmítnutí neplatného počtu argumentů, nekompatibilních
 * datových typů a volání nedefinované funkce.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje sémantickou kontrolu
 * volání funkcí. Testuje správný počet a datové typy předaných argumentů.
 * Kontroluje povolenou implicitní konverzi Int na Double a odmítnutí
 * neplatného počtu argumentů, nekompatibilních datových typů a volání
 * nedefinované funkce. použij třeba scope_create, scope_insert,
 * semantic_check_function_call.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Scope *scope = scope_create(NULL);
    assert(scope != NULL);

    /* Připraví parametry funkce soucet s typy Int a Double. */
    FunctionParam params[] = {{.name = "a", .type = TYPE_INT},
                              {.name = "b", .type = TYPE_DOUBLE}};

    /* Vytvoří symbol funkce s návratovým typem Double. */
    Symbol function = {.kind = SYMBOL_FUNCTION,
                       .params = params,
                       .param_count = 2,
                       .return_type = TYPE_DOUBLE,
                       .is_main = false};

    assert(scope_insert(scope, "soucet", &function) == SYMTABLE_OK);

    /* Ověří platné volání funkce se správnými typy argumentů. */
    DataType args_ok[] = {TYPE_INT, TYPE_DOUBLE};

    assert(semantic_check_function_call(scope, "soucet", args_ok, 2) ==
           SEMANTIC_OK);

    /* Ověří povolenou implicitní konverzi Int na Double. */
    DataType args_conversion[] = {TYPE_INT, TYPE_INT};

    assert(semantic_check_function_call(scope, "soucet", args_conversion, 2) ==
           SEMANTIC_OK);

    /* Ověří odmítnutí volání s nedostatečným počtem argumentů. */
    DataType args_few[] = {TYPE_INT};

    assert(semantic_check_function_call(scope, "soucet", args_few, 1) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří odmítnutí argumentu s nekompatibilním typem String. */
    DataType args_wrong[] = {TYPE_STRING, TYPE_DOUBLE};

    assert(semantic_check_function_call(scope, "soucet", args_wrong, 2) ==
           SEMANTIC_ARGUMENT_ERROR);

    /* Ověří chybu při volání nedefinované funkce. */
    assert(semantic_check_function_call(scope, "neexistuje", args_ok, 2) ==
           SEMANTIC_UNDEFINED);

    scope_free(scope);

    printf("Vsechny testy volani funkci prosly!\n");

    return 0;
}
