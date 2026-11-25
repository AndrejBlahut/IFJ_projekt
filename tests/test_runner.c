/*
 * Spouští jednotlivé skupiny testů lexikální analýzy.
 * Vypisuje celkový počet úspěšných a neúspěšných testů
 * a podle výsledku nastavuje návratový kód.
 */
/*
 * AI – evidence k ověření autorem souboru.
 * Rekonstruované zadání podle kódu (nikoli doložený původní prompt):
 * Připrav spouštěč testů: Spouští jednotlivé skupiny testů lexikální
 * analýzy. Vypisuje celkový počet úspěšných a neúspěšných testů a podle
 * výsledku nastavuje návratový kód.
 */
#include "test_utils.h"

int tests_passed = 0;
int tests_failed = 0;

void run_number_tests(void);
void run_string_tests(void);
void run_indentation_tests(void);
void run_identifier_tests(void);

int main(void)
{
    /* Spustí všechny skupiny testů scanneru. */
    run_identifier_tests();
    run_number_tests();
    run_string_tests();
    run_indentation_tests();

    /* Vypíše souhrn výsledků. */
    printf("\n========================================\n");
    printf("CELKEM: %d uspesnych, %d neuspesnych\n", tests_passed,
           tests_failed);
    printf("========================================\n");

    return tests_failed > 0 ? 1 : 0;
}
