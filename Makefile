# Překladač a nastavení kompilace
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -I.
LDFLAGS =

# Zdrojové soubory překladače
SOURCES = main.c scanner.c token.c parser.c ast.c \
          semantic.c symtable.c generator.c generator_program.c

HEADERS = scanner.h token.h parser.h ast.h \
          semantic.h symtable.h generator.h

TARGET = ifj26

# Společné soubory pro testy generátoru
GENERATOR_TEST_COMMON = tests/generator_test_common.c \
                        tests/generator_test_common.h

GENERATOR_SOURCES = generator.c generator_program.c

# Testy scanneru se sestavují společně přes test_runner.c
SCANNER_TEST_SOURCES = scanner.c token.c \
                       tests/test_runner.c \
                       tests/test_identifiers.c \
                       tests/test_numbers.c \
                       tests/test_strings.c \
                       tests/test_indentation.c

SCANNER_TEST_HEADERS = scanner.h token.h tests/test_utils.h

SCANNER_TEST_BIN = build/tests/test_scanner

# Samostatný integrační test scanneru a parseru
SCANNER_INTEGRATION_SOURCES = scanner.c token.c parser.c ast.c \
                              semantic.c symtable.c \
                              generator.c generator_program.c \
                              tests/test_integration.c

SCANNER_INTEGRATION_BIN = build/tests/test_integration

# Ostatní modulové testy
EXCLUDED_TESTS = tests/test_runner.c \
                 tests/test_identifiers.c \
                 tests/test_numbers.c \
                 tests/test_strings.c \
                 tests/test_indentation.c \
                 tests/test_integration.c

TEST_SOURCES = $(filter-out $(EXCLUDED_TESTS),$(wildcard tests/test_*.c))
TEST_NAMES = $(basename $(notdir $(TEST_SOURCES)))
TEST_BINS = $(addprefix build/tests/,$(TEST_NAMES))

# Všechny spustitelné modulové testy
ALL_TEST_BINS = $(TEST_BINS) \
                $(SCANNER_TEST_BIN) \
                $(SCANNER_INTEGRATION_BIN)

.PHONY: all test test-modules clean clean-tests asan

# Sestavení překladače
all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LDFLAGS)

# Vytvoření adresáře pro testy
build/tests:
	mkdir -p build/tests

# Sestavení testů generátoru
build/tests/test_generator_%: tests/test_generator_%.c $(GENERATOR_SOURCES) generator.h $(GENERATOR_TEST_COMMON) | build/tests
	$(CC) $(CFLAGS) $(GENERATOR_SOURCES) tests/generator_test_common.c $< -o $@ $(LDFLAGS)

# Sestavení ostatních modulových testů
build/tests/%: tests/%.c symtable.c semantic.c ast.c symtable.h semantic.h ast.h | build/tests
	$(CC) $(CFLAGS) symtable.c semantic.c ast.c $< -o $@ $(LDFLAGS)

# Sestavení společného runneru scanneru
$(SCANNER_TEST_BIN): $(SCANNER_TEST_SOURCES) $(SCANNER_TEST_HEADERS) | build/tests
	$(CC) $(CFLAGS) $(SCANNER_TEST_SOURCES) -o $@ $(LDFLAGS)

# Sestavení integračního testu scanneru a parseru
$(SCANNER_INTEGRATION_BIN): $(SCANNER_INTEGRATION_SOURCES) $(HEADERS) | build/tests
	$(CC) $(CFLAGS) $(SCANNER_INTEGRATION_SOURCES) -o $@ $(LDFLAGS)

# Spuštění všech modulových testů
test-modules: $(ALL_TEST_BINS)
	@passed=0; total=0; \
	for test in $(ALL_TEST_BINS); do \
		total=$$((total + 1)); \
		echo "Spoustim $$test"; \
		if ./$$test; then \
			passed=$$((passed + 1)); \
		else \
			echo "CHYBA: $$test neprosel!"; \
		fi; \
	done; \
	echo ""; \
	echo "=================================="; \
	echo "   VYSLEDEK TESTOVANI: $$passed/$$total"; \
	if [ $$passed -eq $$total ]; then \
		echo "   VSECHNY TESTY PROSLY!"; \
	else \
		echo "   NEKTERE TESTY NEPROSLY!"; \
	fi; \
	echo "=================================="; \
	[ $$passed -eq $$total ]

# Spuštění modulových a integračních testů
test: $(TARGET)
	@tmp=$$(mktemp -d) || exit 1; \
	trap 'rm -rf "$$tmp"' EXIT; \
	echo "=================================="; \
	echo "MODULOVE TESTY"; \
	echo "=================================="; \
	$(MAKE) --no-print-directory test-modules > "$$tmp/module" 2>&1; \
	module_status=$$?; \
	cat "$$tmp/module"; \
	echo ""; \
	echo "=================================="; \
	echo "INTEGRACNI TESTY"; \
	echo "=================================="; \
	bash tests/integration.sh > "$$tmp/integration" 2>&1; \
	integration_status=$$?; \
	cat "$$tmp/integration"; \
	module=$$(grep -Eo '[0-9]+/[0-9]+' "$$tmp/module" | tail -n 1); \
	integration=$$(grep -Eo '[0-9]+/[0-9]+' "$$tmp/integration" | tail -n 1); \
	if [ -z "$$module" ] || [ -z "$$integration" ]; then \
		echo "CHYBA: Nepodarilo se nacist vysledky testu."; \
		exit 1; \
	fi; \
	mp=$${module%/*}; \
	mt=$${module#*/}; \
	ip=$${integration%/*}; \
	it=$${integration#*/}; \
	echo ""; \
	echo "=================================="; \
	echo "CELKOVY VYSLEDEK"; \
	echo "=================================="; \
	echo "Modulove testy:      $$module"; \
	echo "Integracni testy:    $$integration"; \
	echo "CELKEM:              $$((mp + ip))/$$((mt + it))"; \
	echo "=================================="; \
	if [ "$$module_status" -ne 0 ] || \
	   [ "$$integration_status" -ne 0 ] || \
	   [ "$$mp" -ne "$$mt" ] || \
	   [ "$$ip" -ne "$$it" ]; then \
		echo "NEKTERE TESTY NEPROSLY!"; \
		exit 1; \
	fi; \
	echo "VSECHNY TESTY PROSLY!"

# Odstranění překladače a sestavených testů
clean:
	rm -f $(TARGET)
	rm -rf build/tests

# Odstranění pouze sestavených testů
clean-tests:
	rm -rf build/tests

# Spuštění modulových testů s kontrolou paměti
asan:
	$(MAKE) --no-print-directory clean-tests
	$(MAKE) --no-print-directory test-modules \
		CFLAGS="$(CFLAGS) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined"
