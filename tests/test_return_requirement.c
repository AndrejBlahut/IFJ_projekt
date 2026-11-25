/*
 * Ověřuje pravidla pro povinné uvedení návratového typu funkce.
 * Testuje kombinace explicitního návratového typu, příkazu return
 * a rekurzivního volání funkce.
 * Kontroluje správné přijetí platných kombinací a odmítnutí
 * funkcí, které vyžadují explicitní návratový typ.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * napiš mi test v C na tohle: Ověřuje pravidla pro povinné
 * uvedení návratového typu funkce. Testuje kombinace explicitního
 * návratového typu, příkazu return a rekurzivního volání funkce. Kontroluje
 * správné přijetí platných kombinací a odmítnutí funkcí, které vyžadují
 * explicitní návratový typ. použij třeba
 * semantic_check_function_return_requirement.
 */
#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    /* Funkce bez rekurze a příkazu return nepotřebuje explicitní typ. */
    assert(semantic_check_function_return_requirement(false, false, false) ==
           SEMANTIC_OK);

    /* Funkce s příkazem return a explicitním návratovým typem je platná. */
    assert(semantic_check_function_return_requirement(true, true, false) ==
           SEMANTIC_OK);

    /* Příkaz return bez explicitního návratového typu způsobí typovou chybu. */
    assert(semantic_check_function_return_requirement(false, true, false) ==
           SEMANTIC_TYPE_ERROR);

    /* Rekurze bez explicitního návratového typu způsobí typovou chybu. */
    assert(semantic_check_function_return_requirement(false, false, true) ==
           SEMANTIC_TYPE_ERROR);

    /* Rekurze s explicitním návratovým typem je povolena. */
    assert(semantic_check_function_return_requirement(true, false, true) ==
           SEMANTIC_OK);

    /* Kombinace rekurze a příkazu return s explicitním typem je platná. */
    assert(semantic_check_function_return_requirement(true, true, true) ==
           SEMANTIC_OK);

    printf("Vsechny testy pravidel navratoveho typu prosly!\n");

    return 0;
}
