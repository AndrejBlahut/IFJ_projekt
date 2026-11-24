# Hlavní Makefile překladače IFJ26.
# Zajišťuje sestavení překladače, spuštění modulových
# a integračních testů a kontrolu pomocí sanitizérů.

# Nastavení překladače a parametrů kompilace.
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -I.
LDFLAGS =

# Zdrojové soubory jednotlivých částí překladače.
SOURCES = main.c scanner.c token.c parser.c ast.c \
          semantic.c symtable.c generator.c generator_program.c

# Hlavičkové soubory používané při sestavení.
HEADERS = scanner.h token.h parser.h ast.h \
          semantic.h symtable.h generator.h

# Název výsledného spustitelného překladače.
TARGET = ifj26

# Automaticky vyhledá všechny modulové testy v adresáři tests.
TEST_SOURCES = $(wildcard tests/test_*.c)
TEST_NAMES = $(basename $(notdir $(TEST_SOURCES)))
TEST_BINS = $(addprefix build/tests/,$(TEST_NAMES))

# Společné soubory používané při testování generátoru.
GENERATOR_TEST_COMMON = tests/generator_test_common.c \
                        tests/generator_test_common.h

# Zdrojové soubory potřebné pro testování generátoru.
GENERATOR_SOURCES = generator.c generator_program.c

# Označení cílů, které nepředstavují skutečné soubory.
.PHONY: all test test-modules clean clean-tests asan

# Výchozí cíl sestaví celý překladač.
all: $(TARGET)

# Přeloží zdrojové soubory do spustitelného programu ifj26.
$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LDFLAGS)

# Vytvoří adresář pro spustitelné modulové testy.
build/tests:
	mkdir -p build/tests

# Sestaví jednotlivé testy generátoru.
# Připojuje také společné pomocné funkce pro jejich ověřování.
build/tests/test_generator_%: tests/test_generator_%.c $(GENERATOR_SOURCES) generator.h $(GENERATOR_TEST_COMMON) | build/tests
	$(CC) $(CFLAGS) $(GENERATOR_SOURCES) tests/generator_test_common.c $< -o $@ $(LDFLAGS)

# Sestaví ostatní modulové testy s potřebnými zdrojovými soubory.
build/tests/%: tests/%.c symtable.c semantic.c ast.c symtable.h semantic.h ast.h | build/tests
	$(CC) $(CFLAGS) symtable.c semantic.c ast.c $< -o $@ $(LDFLAGS)

# Spustí všechny modulové testy a spočítá úspěšné výsledky.
# Při neúspěchu alespoň jednoho testu vrátí chybový kód.
test-modules: $(TEST_BINS)
	@passed=0; total=0; \
	for test in $(TEST_BINS); do \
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

# Spustí modulové a integrační testy celého překladače.
# Výstupy ukládá do dočasného adresáře a následně je vypíše.
# Na konci zobrazí společný počet úspěšných a všech testů.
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

# Odstraní spustitelný překladač a sestavené modulové testy.
clean:
	rm -f $(TARGET)
	rm -rf build/tests

# Odstraní pouze sestavené modulové testy.
clean-tests:
	rm -rf build/tests

# Sestaví a spustí modulové testy se sanitizéry.
# AddressSanitizer kontroluje chyby při práci s pamětí.
# UndefinedBehaviorSanitizer pomáhá odhalovat nedefinované chování.
asan:
	$(MAKE) --no-print-directory clean-tests
	$(MAKE) --no-print-directory test-modules \
		CFLAGS="$(CFLAGS) -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined"
