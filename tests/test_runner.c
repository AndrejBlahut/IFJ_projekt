#include "test_utils.h"

int tests_passed = 0;
int tests_failed = 0;

void run_number_tests(void);
void run_string_tests(void);
void run_indentation_tests(void);
void run_identifier_tests(void);

int main(void) {
    run_identifier_tests();
    run_number_tests();
    run_string_tests();
    run_indentation_tests();

    printf("\n========================================\n");
    printf("CELKEM: %d uspesnych, %d neuspesnych\n", tests_passed, tests_failed);
    printf("========================================\n");

    return tests_failed > 0 ? 1 : 0;
}
