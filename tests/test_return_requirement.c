#include "semantic.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    // Funkce bez rekurze a return nepotrebuje explicitni typ.
    assert(semantic_check_function_return_requirement(
        false, false, false
    ) == SEMANTIC_OK);

    // Funkce s return a explicitnim typem.
    assert(semantic_check_function_return_requirement(
        true, true, false
    ) == SEMANTIC_OK);

    // Return bez explicitniho navratoveho typu.
    assert(semantic_check_function_return_requirement(
        false, true, false
    ) == SEMANTIC_TYPE_ERROR);

    // Rekurze bez explicitniho navratoveho typu.
    assert(semantic_check_function_return_requirement(
        false, false, true
    ) == SEMANTIC_TYPE_ERROR);

    // Rekurze s explicitnim navratovym typem.
    assert(semantic_check_function_return_requirement(
        true, false, true
    ) == SEMANTIC_OK);

    // Rekurze a return s explicitnim typem.
    assert(semantic_check_function_return_requirement(
        true, true, true
    ) == SEMANTIC_OK);

    printf("Vsechny testy pravidel navratoveho typu prosly!\n");

    return 0;
}
