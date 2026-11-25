#!/usr/bin/env bash

# ============================================================
# Integrační testy překladače IFJ26
# ============================================================
# Testují celý překladač:
# Scanner -> Parser -> AST -> Sémantická analýza -> Generátor
#
# Ověřují:
# - návratové kódy překladače,
# - přítomnost vybraných instrukcí IFJcode26,
# - správné přijetí a odmítnutí zdrojových programů.
#
# Poznámka:
# Testy neprovádějí výsledný IFJcode26 v interpretu.
# ============================================================

set -u

# Přesun do kořenového adresáře projektu.
cd "$(dirname "$0")/.." || exit 1

# Kontrola existence přeloženého překladače.
if [ ! -x ./ifj26 ]; then
    echo "CHYBA: Překladač ifj26 neexistuje."
    echo "Nejdříve spusť: make"
    exit 1
fi

# Dočasný adresář pro výstup a chybová hlášení.
tmp_dir=$(mktemp -d) || exit 1
trap 'rm -rf "$tmp_dir"' EXIT

# Počítadla testů.
passed=0
failed=0
total=0

# ============================================================
# Funkce pro spuštění jednoho integračního testu
# ============================================================
# Parametry:
#   $1 - název testu
#   $2 - očekávaný návratový kód
#   $3 - očekávaná instrukce (nepovinná)
#
# Zdrojový program IFJ26 se předává přes heredoc.
# ============================================================

run_test() {
    local name="$1"
    local expected_code="$2"
    local expected_text="${3:-}"
    local actual_code

    total=$((total + 1))

    # Spuštění překladače.
    ./ifj26 > "$tmp_dir/output" \
            2> "$tmp_dir/error"
    actual_code=$?

    # Kontrola návratového kódu.
    if [ "$actual_code" -ne "$expected_code" ]; then
        echo "FAIL: $name"
        echo "  Očekávaný kód: $expected_code"
        echo "  Skutečný kód: $actual_code"
        cat "$tmp_dir/error"
        failed=$((failed + 1))
        return
    fi

    # Kontrola požadované instrukce v generovaném kódu.
    if [ -n "$expected_text" ] &&
       ! grep -Fq -- "$expected_text" "$tmp_dir/output"; then
        echo "FAIL: $name"
        echo "  Chybí instrukce: $expected_text"
        cat "$tmp_dir/output"
        failed=$((failed + 1))
        return
    fi

    echo "PASS: $name"
    passed=$((passed + 1))
}

# ============================================================
# TESTY SPRÁVNÝCH PROGRAMŮ
# ============================================================

# TEST 1: Deklarace nemodifikovatelné proměnné
# Ověřuje inicializaci proměnné typu Int a generování instrukce MOVE.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Deklarace proměnné“, má vrátit kód 0.
# zkontroluj i výstup MOVE LF@x int@1.
run_test "1 - Deklarace proměnné" 0 "MOVE LF@x int@1" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 1
IFJ


# TEST 2: Výpis řetězcového literálu
# Ověřuje generování instrukce WRITE pro hodnotu String.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Výpis řetězce“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@ahoj.
run_test "2 - Výpis řetězce" 0 "WRITE string@ahoj" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print("ahoj")
IFJ


# TEST 3: Výpis hodnoty proměnné
# Ověřuje předání lokální proměnné vestavěné funkci print.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Výpis proměnné“, má vrátit kód 0.
# zkontroluj i výstup WRITE LF@x.
run_test "3 - Výpis proměnné" 0 "WRITE LF@x" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 42
    print(x)
IFJ


# TEST 4: Aritmetický výraz
# Ověřuje generování celočíselného sčítání instrukcí ADD.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Aritmetika“, má vrátit kód 0.
# zkontroluj i výstup ADD LF@x int@1 int@2.
run_test "4 - Aritmetika" 0 "ADD LF@x int@1 int@2" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 1 + 2
    print(x)
IFJ


# TEST 5: Podmíněný příkaz if/else
# Ověřuje generování podmíněných skoků a obou větví.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Podmínka if/else“, má vrátit kód 0.
# zkontroluj i výstup JUMPIFEQ.
run_test "5 - Podmínka if/else" 0 "JUMPIFEQ" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 10
    if x > 5 then
        print("vetsi")
    else
        print("mensi")
IFJ


# TEST 6: Cyklus while
# Ověřuje porovnávání, opakování cyklu a změnu proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Cyklus while“, má vrátit kód 0.
# zkontroluj i výstup LT LF@.
run_test "6 - Cyklus while" 0 "LT LF@" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var x = 0
    while x < 3 do
        print(x)
        x = x + 1
IFJ


# TEST 7: Uživatelsky definovaná funkce
# Ověřuje předání parametrů, volání funkce a převzetí výsledku.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Uživatelská funkce“, má vrátit kód 0.
# zkontroluj i výstup CALL %secti.
run_test "7 - Uživatelská funkce" 0 "CALL %secti" <<'IFJ'
import ifj26.*

def secti(a: Int, b: Int): Int =
    a + b

@main
def main(): Unit =
    val vysledek = secti(3, 4)
    print(vysledek)
IFJ


# TEST 8: Rekurzivní volání funkce
# Ověřuje překlad faktoriálu s explicitními návratovými hodnotami.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Rekurzivní funkce“, má vrátit kód 0.
# zkontroluj i výstup CALL %faktorial.
run_test "8 - Rekurzivní funkce" 0 "CALL %faktorial" <<'IFJ'
import ifj26.*

def faktorial(n: Int): Int =
    if n <= 1 then
        return 1
    else
        val predchozi = n - 1
        val mezivysledek = faktorial(predchozi)
        return n * mezivysledek

@main
def main(): Unit =
    val vysledek = faktorial(5)
    print(vysledek)
IFJ


# ============================================================
# TESTY CHYBOVÝCH STAVŮ
# ============================================================

# TEST 9: Duplicitní deklarace proměnné
# Ověřuje sémantickou chybu 4 při opakované deklaraci.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Duplicitní deklarace“, má vrátit kód 4.
run_test "9 - Duplicitní deklarace" 4 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 1
    val x = 2
IFJ


# TEST 10: Použití nedefinované proměnné
# Ověřuje sémantickou chybu 3 při neznámém identifikátoru.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nedefinovaná proměnná“, má vrátit kód 3.
run_test "10 - Nedefinovaná proměnná" 3 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print(neznama)
IFJ


# TEST 11: Neuzavřený řetězcový literál
# Ověřuje lexikální chybu 1 při chybějící uvozovce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Neuzavřený řetězec“, má vrátit kód 1.
run_test "11 - Neuzavřený řetězec" 1 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = "abc
IFJ


# TEST 12: Nesprávný návratový typ
# Ověřuje typovou chybu 6 při vrácení String místo Int.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nesprávný návratový typ“, má vrátit kód 6.
run_test "12 - Nesprávný návratový typ" 6 <<'IFJ'
import ifj26.*

def test(): Int =
    return "ahoj"

@main
def main(): Unit =
    val x = test()
    print(x)
IFJ


# ============================================================
# TESTY DATOVÉHO TYPU UNIT
# ============================================================

# TEST 13: Výpis proměnné typu Unit
# Ověřuje reprezentaci a výpis hodnoty Unit.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Výpis hodnoty Unit“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@().
run_test "13 - Výpis hodnoty Unit" 0 "WRITE string@()" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x: Unit = ()
    print(x)
IFJ


# TEST 14: Přímý výpis literálu Unit
# Ověřuje předání hodnoty () funkci print.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „print(())“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@().
run_test "14 - print(())" 0 "WRITE string@()" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print(())
IFJ


# TEST 15: Návrat bez hodnoty
# Ověřuje příkaz return ve funkci s návratovým typem Unit.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „return ve funkci Unit“, má vrátit kód 0.
# zkontroluj i výstup RETURN.
run_test "15 - return ve funkci Unit" 0 "RETURN" <<'IFJ'
import ifj26.*

def pozdrav(): Unit =
    print("ahoj")
    return

@main
def main(): Unit =
    pozdrav()
IFJ


# TEST 16: Explicitní návrat Unit
# Ověřuje příkaz return () ve funkci typu Unit.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „return () ve funkci Unit“, má vrátit kód 0.
# zkontroluj i výstup RETURN.
run_test "16 - return () ve funkci Unit" 0 "RETURN" <<'IFJ'
import ifj26.*

def ukonci(): Unit =
    return ()

@main
def main(): Unit =
    ukonci()
IFJ


# TEST 17: Předání proměnné typu Unit
# Ověřuje předání hodnoty Unit uživatelské funkci.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unit jako parametr“, má vrátit kód 0.
# zkontroluj i výstup CALL %vypis.
run_test "17 - Unit jako parametr" 0 "CALL %vypis" <<'IFJ'
import ifj26.*

def vypis(x: Unit): Unit =
    print(x)

@main
def main(): Unit =
    val hodnota: Unit = ()
    vypis(hodnota)
IFJ


# TEST 18: Předání literálu Unit
# Ověřuje použití literálu () jako argumentu funkce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unit literal jako argument“, má vrátit kód 0.
# zkontroluj i výstup CALL %vypis.
run_test "18 - Unit literal jako argument" 0 "CALL %vypis" <<'IFJ'
import ifj26.*

def vypis(x: Unit): Unit =
    print(x)

@main
def main(): Unit =
    vypis(())
IFJ

# ============================================================
# TESTY FUNKCÍ, TYPŮ A SÉMANTICKÝCH CHYB
# ============================================================

# TEST 19: Návrat z obou větví podmínky
# Ověřuje explicitní return ve větvích if a else.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Return v obou větvích if/else“, má vrátit kód 0.
# zkontroluj i výstup CALL %maximum.
run_test "19 - Return v obou větvích if/else" 0 "CALL %maximum" <<'IFJ'
import ifj26.*

def maximum(a: Int, b: Int): Int =
    if a > b then
        return a
    else
        return b

@main
def main(): Unit =
    val vysledek = maximum(10, 20)
    print(vysledek)
IFJ


# TEST 20: Implicitní konverze Int na Double
# Ověřuje generování instrukce INT2FLOAT.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konverze Int na Double“, má vrátit kód 0.
# zkontroluj i výstup INT2FLOAT.
run_test "20 - Konverze Int na Double" 0 "INT2FLOAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x: Double = 42
    print(x)
IFJ


# TEST 21: Nepovolená konverze Double na Int
# Ověřuje typovou chybu 6 při nekompatibilní inicializaci.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nepovolená konverze Double na Int“, má vrátit kód 6.
run_test "21 - Nepovolená konverze Double na Int" 6 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x: Int = 3.14
    print(x)
IFJ


# TEST 22: Nesprávný počet argumentů
# Ověřuje sémantickou chybu 5 při chybném volání funkce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nesprávný počet argumentů“, má vrátit kód 5.
run_test "22 - Nesprávný počet argumentů" 5 <<'IFJ'
import ifj26.*

def secti(a: Int, b: Int): Int =
    a + b

@main
def main(): Unit =
    val x = secti(10)
    print(x)
IFJ


# TEST 23: Přiřazení do nemodifikovatelné proměnné
# Ověřuje sémantickou chybu 7 při změně hodnoty val.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Přiřazení do val“, má vrátit kód 7.
run_test "23 - Přiřazení do val" 7 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 10
    x = 20
IFJ

# ============================================================
# TESTY VESTAVĚNÝCH FUNKCÍ
# ============================================================

# TEST 24: Vestavěná funkce readInt
# Ověřuje generování instrukcí pro načtení celého čísla.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce readInt“, má vrátit kód 0.
# zkontroluj i výstup READ.
run_test "24 - Vestavěná funkce readInt" 0 "READ" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = readInt()
    print(x)
IFJ


# TEST 25: Vestavěná funkce readDouble
# Ověřuje generování instrukcí pro načtení desetinného čísla.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce readDouble“, má vrátit kód 0.
# zkontroluj i výstup READ.
run_test "25 - Vestavěná funkce readDouble" 0 "READ" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = readDouble()
    print(x)
IFJ


# TEST 26: Vestavěná funkce toInt
# Ověřuje generování převodu Double na Int.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce toInt“, má vrátit kód 0.
# zkontroluj i výstup FLOAT2INT.
run_test "26 - Vestavěná funkce toInt" 0 "FLOAT2INT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = toInt(3.75)
    print(x)
IFJ


# TEST 27: Vestavěná funkce strLength
# Ověřuje generování instrukce STRLEN.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce strLength“, má vrátit kód 0.
# zkontroluj i výstup STRLEN.
run_test "27 - Vestavěná funkce strLength" 0 "STRLEN" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val delka = strLength("ahoj")
    print(delka)
IFJ


# TEST 28: Vestavěná funkce chr
# Ověřuje generování převodu číselného kódu na znak.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce chr“, má vrátit kód 0.
# zkontroluj i výstup INT2CHAR.
run_test "28 - Vestavěná funkce chr" 0 "INT2CHAR" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val znak = chr(65)
    print(znak)
IFJ

# ============================================================
# TESTY VESTAVĚNÝCH FUNKCÍ A ŘETĚZCŮ
# ============================================================

# TEST 29: Vestavěná funkce toStr
# Ověřuje generování převodu hodnoty Int na String.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce toStr“, má vrátit kód 0.
# zkontroluj i výstup INT2STR.
run_test "29 - Vestavěná funkce toStr" 0 "INT2STR" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = toStr(123)
    print(text)
IFJ


# TEST 30: Vestavěná funkce subStr
# Ověřuje generování instrukcí pro získání podřetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce subStr“, má vrátit kód 0.
# zkontroluj i výstup GETCHAR.
run_test "30 - Vestavěná funkce subStr" 0 "GETCHAR" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = subStr("abcdef", 1, 4)
    print(text)
IFJ


# TEST 31: Vestavěná funkce ord
# Ověřuje generování převodu znaku na číselný kód.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce ord“, má vrátit kód 0.
# zkontroluj i výstup STRI2INT.
run_test "31 - Vestavěná funkce ord" 0 "STRI2INT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val kod = ord("ABC", 1)
    print(kod)
IFJ


# TEST 32: Vestavěná funkce readLine
# Ověřuje generování instrukcí pro načtení řetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vestavěná funkce readLine“, má vrátit kód 0.
# zkontroluj i výstup READ.
run_test "32 - Vestavěná funkce readLine" 0 "READ" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = readLine()
    print(text)
IFJ


# TEST 33: Konkatenace dvou řetězců
# Ověřuje generování instrukce CONCAT.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace řetězců“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "33 - Konkatenace řetězců" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val prvni = "Ahoj"
    val druhy = " svete"
    val vysledek = prvni + druhy
    print(vysledek)
IFJ

# ============================================================
# TESTY SLOŽITĚJŠÍCH ŘETĚZCOVÝCH VÝRAZŮ
# ============================================================

# TEST 34: Konkatenace řetězcových literálů
# Ověřuje spojení dvou literálů typu String.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace literálů“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "34 - Konkatenace literálů" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = "Ahoj" + " svete"
    print(text)
IFJ


# TEST 35: Konkatenace tří řetězců
# Ověřuje zpracování vnořeného operátoru sčítání řetězců.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace tří řetězců“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "35 - Konkatenace tří řetězců" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = "A" + "B" + "C"
    print(text)
IFJ


# TEST 36: Konkatenace s proměnnou
# Ověřuje spojení řetězcového literálu a identifikátoru.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace s proměnnou“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "36 - Konkatenace s proměnnou" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val jmeno = "Filip"
    val zprava = "Ahoj " + jmeno
    print(zprava)
IFJ


# TEST 37: Konkatenace ve větvi podmínky
# Ověřuje generování řetězcového výrazu uvnitř if/else.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace v if/else“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "37 - Konkatenace v if/else" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 5
    if x > 0 then
        val text = "kladne " + "cislo"
        print(text)
    else
        print("zaporne")
IFJ


# TEST 38: Neplatná konkatenace String a Int
# Ověřuje typovou chybu 6 při spojování nekompatibilních typů.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Neplatná konkatenace String a Int“, má vrátit kód 6.
run_test "38 - Neplatná konkatenace String a Int" 6 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = "Cislo: " + 42
    print(text)
IFJ

# ============================================================
# TESTY VNOŘENÝCH ŘETĚZCOVÝCH VÝRAZŮ
# ============================================================

# TEST 39: Pravostranně vnořená konkatenace
# Ověřuje překlad řetězcového výrazu se závorkami vpravo.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Pravostranne vnorena konkatenace“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "39 - Pravostranne vnorena konkatenace" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = "A" + ("B" + "C")
    print(text)
IFJ


# TEST 40: Konkatenace čtyř řetězců
# Ověřuje překlad víceúrovňového řetězcového výrazu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace ctyr retezcu“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "40 - Konkatenace ctyr retezcu" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = "A" + "B" + "C" + "D"
    print(text)
IFJ


# TEST 41: Přiřazení konkatenace
# Ověřuje generování CONCAT při změně hodnoty proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Prirazeni konkatenace“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "41 - Prirazeni konkatenace" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "A"
    text = text + "B"
    print(text)
IFJ


# TEST 42: Konkatenace uvnitř cyklu
# Ověřuje generování řetězcového výrazu v těle while.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace ve while“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "42 - Konkatenace ve while" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = ""
    var i = 0
    while i < 3 do
        text = text + "A"
        i = i + 1
    print(text)
IFJ


# TEST 43: Konkatenace dvou podvýrazů
# Ověřuje spojení dvou závorkovaných řetězcových výrazů.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace dvou podvyrazu“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "43 - Konkatenace dvou podvyrazu" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = ("A" + "B") + ("C" + "D")
    print(text)
IFJ

# ============================================================
# TESTY PŘIŘAZOVÁNÍ, ŘETĚZCŮ A ROZSAHŮ PLATNOSTI
# ============================================================

# TEST 44: Opakované použití proměnné
# Ověřuje překlad konkatenace se stejným identifikátorem.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Opakovana promenna v konkatenaci“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "44 - Opakovana promenna v konkatenaci" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = "A"
    val vysledek = text + text
    print(vysledek)
IFJ


# TEST 45: Konkatenace do stejné proměnné
# Ověřuje přiřazení řetězcového výrazu do původní proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Konkatenace do stejne promenne“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "45 - Konkatenace do stejne promenne" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "A"
    text = text + "B"
    print(text)
IFJ


# TEST 46: Cílová proměnná v pravém operandu
# Ověřuje překlad přiřazení s původní hodnotou napravo.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Cilova promenna vpravo“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "46 - Cilova promenna vpravo" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "B"
    text = "A" + text
    print(text)
IFJ


# TEST 47: Opakované použití cílové proměnné
# Ověřuje překlad přiřazení ve tvaru text = text + text.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Cilova promenna dvakrat“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "47 - Cilova promenna dvakrat" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "A"
    text = text + text
    print(text)
IFJ


# TEST 48: Složitější přiřazení řetězce
# Ověřuje překlad konkatenace se třemi operandy.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vnorene prirazeni retezce“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "48 - Vnorene prirazeni retezce" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "B"
    text = "A" + text + "C"
    print(text)
IFJ


# TEST 49: Opakované přiřazení v cyklu
# Ověřuje překlad konkatenace do stejné proměnné ve while.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Opakovane prirazeni ve while“, má vrátit kód 0.
# zkontroluj i výstup CONCAT.
run_test "49 - Opakovane prirazeni ve while" 0 "CONCAT" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "A"
    var i = 0
    while i < 3 do
        text = text + text
        i = i + 1
    print(text)
IFJ


# TEST 50: Stínění proměnné v podmínce
# Ověřuje dvě různé proměnné se stejným názvem.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Stineni promenne v if“, má vrátit kód 0.
# zkontroluj i výstup WRITE.
run_test "50 - Stineni promenne v if" 0 "WRITE" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 10
    if x > 0 then
        val x = 20
        print(x)
    else
        print(x)
IFJ


# TEST 51: Proměnná mimo rozsah platnosti
# Ověřuje sémantickou chybu 3 při použití lokální proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Promenna mimo scope“, má vrátit kód 3.
run_test "51 - Promenna mimo scope" 3 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    if 1 < 2 then
        val x = 10
    else
        val x = 20
    print(x)
IFJ


# TEST 52: Přiřazení do parametru
# Ověřuje sémantickou chybu 7 při změně parametru funkce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Prirazeni do parametru“, má vrátit kód 7.
run_test "52 - Prirazeni do parametru" 7 <<'IFJ'
import ifj26.*

def test(x: Int): Unit =
    x = 10

@main
def main(): Unit =
    test(5)
IFJ


# TEST 53: Dopředné volání funkce
# Ověřuje volání funkce definované později v programu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Dopredne volani funkce“, má vrátit kód 0.
# zkontroluj i výstup CALL %secti.
run_test "53 - Dopredne volani funkce" 0 "CALL %secti" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val vysledek = secti(2, 3)
    print(vysledek)

def secti(a: Int, b: Int): Int =
    a + b
IFJ

# ============================================================
# TESTY LEXIKÁLNÍ A SYNTAKTICKÉ ANALÝZY
# ============================================================

# TEST 54: Chybějící povinný prolog
# Ověřuje syntaktickou chybu 2 při chybějícím importu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Chybejici prolog“, má vrátit kód 2.
run_test "54 - Chybejici prolog" 2 <<'IFJ'
@main
def main(): Unit =
    print("ahoj")
IFJ


# TEST 55: Chybějící vstupní funkce
# Ověřuje chybu 3 při nepřítomnosti funkce označené @main.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Chybejici main“, má vrátit kód 3.
run_test "55 - Chybejici main" 3 <<'IFJ'
import ifj26.*

def pomocna(): Int =
    return 42
IFJ


# TEST 56: Duplicitní vstupní funkce
# Ověřuje chybu 4 při výskytu dvou anotací @main.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Dve vstupni funkce“, má vrátit kód 4.
run_test "56 - Dve vstupni funkce" 4 <<'IFJ'
import ifj26.*

@main
def prvni(): Unit =
    print("A")

@main
def druha(): Unit =
    print("B")
IFJ


# TEST 57: Tabulátor v odsazení
# Ověřuje lexikální chybu 1 při nepovoleném odsazení.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Tabulator v odsazeni“, má vrátit kód 1.
run_test "57 - Tabulator v odsazeni" 1 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
	print("ahoj")
IFJ


# TEST 58: Neuzavřený blokový komentář
# Ověřuje lexikální chybu 1 při chybějícím ukončení komentáře.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Neuzavreny blokovy komentar“, má vrátit kód 1.
run_test "58 - Neuzavreny blokovy komentar" 1 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    /* komentar bez konce
IFJ


# TEST 59: Vnořené blokové komentáře
# Ověřuje správné zpracování vnořených komentářů.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vnorene blokove komentare“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@OK.
run_test "59 - Vnorene blokove komentare" 0 "WRITE string@OK" <<'IFJ'
import ifj26.*

/* vnejsi /* vnitrni */ konec */

@main
def main(): Unit =
    print("OK")
IFJ


# TEST 60: Neplatná escape sekvence
# Ověřuje lexikální chybu 1 při nepodporovaném escape znaku.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Neplatna escape sekvence“, má vrátit kód 1.
run_test "60 - Neplatna escape sekvence" 1 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print("A\qB")
IFJ


# TEST 61: Víceřádkový řetězec
# Ověřuje překlad řetězce zapsaného trojitými uvozovkami.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vic radkovy retezec“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@.
run_test "61 - Vic radkovy retezec" 0 "WRITE string@" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print("""Ahoj
svete""")
IFJ


# TEST 62: Chybějící větev else
# Ověřuje syntaktickou chybu 2 v základním IFJ26.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Chybejici else“, má vrátit kód 2.
run_test "62 - Chybejici else" 2 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    if 1 < 2 then
        print("ano")
IFJ


# TEST 63: Výraz jako argument funkce
# Ověřuje odmítnutí nepovoleného složeného argumentu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vyraz jako argument funkce“, má vrátit kód 2.
run_test "63 - Vyraz jako argument funkce" 2 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print(1 + 2)
IFJ

# ============================================================
# TESTY HRANIČNÍCH PŘÍPADŮ SCANNERU
# ============================================================

# TEST 64: Celočíselný literál s podtržítky
# Ověřuje správné zpracování oddělovačů číslic.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Cislo s podtrzitky“, má vrátit kód 0.
# zkontroluj i výstup int@1000000.
run_test "64 - Cislo s podtrzitky" 0 "int@1000000" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 1_000_000
    print(x)
IFJ


# TEST 65: Celočíselný literál s úvodní nulou
# Ověřuje lexikální chybu 1 při neplatném zápisu čísla.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Cislo s uvodni nulou“, má vrátit kód 1.
run_test "65 - Cislo s uvodni nulou" 1 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 0123
    print(x)
IFJ


# TEST 66: Desetinný literál s exponentem
# Ověřuje překlad desetinného čísla v exponenciálním zápisu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Desetinne cislo s exponentem“, má vrátit kód 0.
# zkontroluj i výstup float@.
run_test "66 - Desetinne cislo s exponentem" 0 "float@" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 1.25e2
    print(x)
IFJ


# TEST 67: Neplatný exponent
# Ověřuje lexikální chybu 1 při neúplném exponentu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Neplatny exponent“, má vrátit kód 1.
run_test "67 - Neplatny exponent" 1 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 1.2e+
    print(x)
IFJ


# TEST 68: Escape sekvence konce řádku
# Ověřuje zakódování znaku nového řádku do IFJcode26.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Escape sekvence newline“, má vrátit kód 0.
run_test "68 - Escape sekvence newline" 0 '\010' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print("A\nB")
IFJ


# TEST 69: Escape sekvence uvozovky
# Ověřuje zpracování escapované dvojité uvozovky.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Escape uvozovky“, má vrátit kód 0.
run_test "69 - Escape uvozovky" 0 'string@A"B' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print("A\"B")
IFJ


# TEST 70: Řádkový komentář
# Ověřuje ignorování komentáře při lexikální analýze.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Radkovy komentar“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@OK.
run_test "70 - Radkovy komentar" 0 "WRITE string@OK" <<'IFJ'
import ifj26.*

// Tento komentar se ignoruje.
@main
def main(): Unit =
    print("OK")
IFJ


# TEST 71: Blokový komentář mezi tokeny
# Ověřuje zpracování komentáře uvnitř volání funkce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Blokovy komentar mezi tokeny“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@OK.
run_test "71 - Blokovy komentar mezi tokeny" 0 "WRITE string@OK" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print/* komentar */("OK")
IFJ


# TEST 72: Nesprávné odsazení bloku
# Ověřuje syntaktickou chybu 2 při chybějícím odsazení.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Chybne odsazeni bloku“, má vrátit kód 2.
run_test "72 - Chybne odsazeni bloku" 2 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
print("ahoj")
IFJ


# TEST 73: Nepovolený znak ve zdrojovém kódu
# Ověřuje lexikální chybu 1 při neplatném znaku.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nepovoleny znak“, má vrátit kód 1.
run_test "73 - Nepovoleny znak" 1 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    print("OK")
    $
IFJ

# ============================================================
# TESTY FUNKCÍ, NÁVRATOVÝCH HODNOT A SÉMANTIKY
# ============================================================

# TEST 74: Implicitní návrat celočíselné hodnoty
# Ověřuje použití posledního výrazu jako návratové hodnoty.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Implicitni navrat Int“, má vrátit kód 0.
# zkontroluj i výstup CALL %dvojnasobek.
run_test "74 - Implicitni navrat Int" 0 "CALL %dvojnasobek" <<'IFJ'
import ifj26.*

def dvojnasobek(x: Int): Int =
    x * 2

@main
def main(): Unit =
    val vysledek = dvojnasobek(5)
    print(vysledek)
IFJ


# TEST 75: Explicitní návrat řetězce
# Ověřuje generování návratové hodnoty String.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Explicitni return String“, má vrátit kód 0.
# zkontroluj i výstup PUSHS string@ahoj.
run_test "75 - Explicitni return String" 0 "PUSHS string@ahoj" <<'IFJ'
import ifj26.*

def pozdrav(): String =
    return "ahoj"

@main
def main(): Unit =
    val text = pozdrav()
    print(text)
IFJ


# TEST 76: Přímá rekurze
# Ověřuje rekurzivní volání funkce s explicitními návraty.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Prima rekurze“, má vrátit kód 0.
# zkontroluj i výstup CALL %soucet.
run_test "76 - Prima rekurze" 0 "CALL %soucet" <<'IFJ'
import ifj26.*

def soucet(n: Int): Int =
    if n <= 0 then
        return 0
    else
        val predchozi = n - 1
        val cast = soucet(predchozi)
        return n + cast

@main
def main(): Unit =
    val vysledek = soucet(4)
    print(vysledek)
IFJ


# TEST 77: Nesprávný typ argumentu
# Ověřuje sémantickou chybu 5 při předání String místo Int.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nespravny typ argumentu“, má vrátit kód 5.
run_test "77 - Nespravny typ argumentu" 5 <<'IFJ'
import ifj26.*

def vypocet(x: Int): Int =
    return x

@main
def main(): Unit =
    val vysledek = vypocet("ahoj")
    print(vysledek)
IFJ


# TEST 78: Redefinice funkce
# Ověřuje sémantickou chybu 4 při duplicitním názvu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Redefinice funkce“, má vrátit kód 4.
run_test "78 - Redefinice funkce" 4 <<'IFJ'
import ifj26.*

def test(): Int =
    return 1

def test(): Int =
    return 2

@main
def main(): Unit =
    print("OK")
IFJ


# TEST 79: Nesprávný návratový typ main
# Ověřuje chybu 6 při návratovém typu odlišném od Unit.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nespravny typ main“, má vrátit kód 6.
run_test "79 - Nespravny typ main" 6 <<'IFJ'
import ifj26.*

@main
def main(): Int =
    return 42
IFJ


# TEST 80: Parametr funkce @main
# Vstupni funkce nesmi mit zadny parametr.
# TEST 80: Parametr vstupní funkce
# Ověřuje chybu 5 při deklaraci parametru funkce @main.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Parametr ve funkci main“, má vrátit kód 5.
run_test "80 - Parametr ve funkci main" 5 <<'IFJ'
import ifj26.*

@main
def main(x: Int): Unit =
    print(x)
IFJ


# TEST 81: Použití nedefinované funkce
# Ověřuje sémantickou chybu 3 při neznámém volání.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Nedefinovana funkce“, má vrátit kód 3.
run_test "81 - Nedefinovana funkce" 3 <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    neexistuje()
IFJ


# TEST 82: Konverze argumentu Int na Double
# Ověřuje generování instrukce INT2FLOAT při volání funkce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Int jako argument Double“, má vrátit kód 0.
# zkontroluj i výstup INT2FLOAT.
run_test "82 - Int jako argument Double" 0 "INT2FLOAT" <<'IFJ'
import ifj26.*

def zdvojnasob(x: Double): Double =
    x * 2.0

@main
def main(): Unit =
    val vysledek = zdvojnasob(5)
    print(vysledek)
IFJ


# TEST 83: Návratová hodnota Unit
# Ověřuje explicitní return () a volání funkce typu Unit.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Navratova hodnota Unit“, má vrátit kód 0.
# zkontroluj i výstup CALL %ukonci.
run_test "83 - Navratova hodnota Unit" 0 "CALL %ukonci" <<'IFJ'
import ifj26.*

def ukonci(): Unit =
    return ()

@main
def main(): Unit =
    ukonci()
IFJ

# ============================================================
# TESTY KOMBINACÍ KONSTRUKCÍ A HRANIČNÍCH PŘÍPADŮ
# ============================================================

# TEST 84: Vnořené podmínky if/else
# Ověřuje generování podmíněných skoků ve více úrovních.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vnorene podminky“, má vrátit kód 0.
# zkontroluj i výstup JUMPIFEQ.
run_test "84 - Vnorene podminky" 0 "JUMPIFEQ" <<'IFJ'
import ifj26.*

def klasifikace(x: Int): Int =
    if x > 0 then
        if x > 10 then
            return 2
        else
            return 1
    else
        return 0

@main
def main(): Unit =
    val vysledek = klasifikace(15)
    print(vysledek)
IFJ


# TEST 85: Vnořené cykly while
# Ověřuje generování a oddělení dvou úrovní cyklů.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vnorene cykly while“, má vrátit kód 0.
# zkontroluj i výstup JUMPIFEQ.
run_test "85 - Vnorene cykly while" 0 "JUMPIFEQ" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var i = 0
    while i < 2 do
        var j = 0
        while j < 3 do
            print(i)
            print(j)
            j = j + 1
        i = i + 1
IFJ


# TEST 86: Podmínka uvnitř cyklu
# Ověřuje řízení toku pomocí if/else v těle while.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Podminka uvnitr cyklu“, má vrátit kód 0.
# zkontroluj i výstup JUMPIFEQ.
run_test "86 - Podminka uvnitr cyklu" 0 "JUMPIFEQ" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var i = 0
    while i < 4 do
        if i < 2 then
            print("A")
        else
            print("B")
        i = i + 1
IFJ


# TEST 87: Vnořené rozsahy platnosti
# Ověřuje stínění proměnných ve více úrovních bloků.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vnorene scope“, má vrátit kód 0.
# zkontroluj i výstup WRITE.
run_test "87 - Vnorene scope" 0 "WRITE" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 10
    if x > 0 then
        val x = 20
        if x > 15 then
            val x = 30
            print(x)
        else
            print(x)
    else
        print(x)
IFJ


# TEST 88: Návrat z funkce uvnitř cyklu
# Ověřuje explicitní return v těle while.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Return uvnitr while“, má vrátit kód 0.
# zkontroluj i výstup RETURN.
run_test "88 - Return uvnitr while" 0 "RETURN" <<'IFJ'
import ifj26.*

def najdi(): Int =
    while 1 < 2 do
        return 42
    return 0

@main
def main(): Unit =
    val vysledek = najdi()
    print(vysledek)
IFJ


# TEST 89: Prázdný řetězec
# Ověřuje generování hodnoty prázdného literálu String.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Prazdny retezec“, má vrátit kód 0.
# zkontroluj i výstup string@.
run_test "89 - Prazdny retezec" 0 "string@" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val text = ""
    print(text)
IFJ


# TEST 90: Více příkazů na jednom řádku
# Ověřuje podporu oddělování příkazů středníkem.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vice prikazu na jednom radku“, má vrátit kód 0.
# zkontroluj i výstup WRITE LF@.
run_test "90 - Vice prikazu na jednom radku" 0 "WRITE LF@" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val a = 1; val b = 2; print(a); print(b)
IFJ


# TEST 91: Unární minus
# Ověřuje generování záporné hodnoty instrukcí SUB.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unarni minus“, má vrátit kód 0.
# zkontroluj i výstup SUB LF@x int@0 int@5.
run_test "91 - Unarni minus" 0 "SUB LF@x int@0 int@5" <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = -5
    print(x)
IFJ


# TEST 92: Vzájemná rekurze
# Ověřuje dopředné volání mezi dvěma rekurzivními funkcemi.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Vzajemna rekurze“, má vrátit kód 0.
# zkontroluj i výstup CALL %suda.
run_test "92 - Vzajemna rekurze" 0 "CALL %suda" <<'IFJ'
import ifj26.*

def suda(n: Int): Int =
    if n == 0 then
        return 1
    else
        val predchozi = n - 1
        return licha(predchozi)

def licha(n: Int): Int =
    if n == 0 then
        return 0
    else
        val predchozi = n - 1
        return suda(predchozi)

@main
def main(): Unit =
    val vysledek = suda(4)
    print(vysledek)
IFJ


# TEST 93: Aritmetika v uživatelské funkci
# Ověřuje složený aritmetický výraz a implicitní návrat.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Aritmetika ve funkci“, má vrátit kód 0.
# zkontroluj i výstup MUL.
run_test "93 - Aritmetika ve funkci" 0 "MUL" <<'IFJ'
import ifj26.*

def vypocet(a: Int, b: Int): Int =
    val soucet = a + b
    soucet * 2

@main
def main(): Unit =
    val vysledek = vypocet(3, 4)
    print(vysledek)
IFJ

# TEST 94: Samostatný literál Unit je platný příkaz.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Samostatny Unit“, má vrátit kód 0.
# zkontroluj i výstup POPFRAME.
run_test "94 - Samostatny Unit" 0 "POPFRAME" <<'IFJ'
import ifj26.*
@main def main(): Unit =
    ()
IFJ

# TEST 95: Samostatné číslo nesmí způsobit interní chybu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Samostatny literal“, má vrátit kód 0.
# zkontroluj i výstup POPFRAME.
run_test "95 - Samostatny literal" 0 "POPFRAME" <<'IFJ'
import ifj26.*
@main def main(): Unit =
    42
IFJ

# TEST 96: Samostatný výraz se musí vykonat.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Samostatna aritmetika“, má vrátit kód 0.
# zkontroluj i výstup ADD.
run_test "96 - Samostatna aritmetika" 0 "ADD" <<'IFJ'
import ifj26.*
@main def main(): Unit =
    1 + 2
IFJ

# TEST 97: Unit je platný i ve vnořeném bloku.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unit v podmince“, má vrátit kód 0.
# zkontroluj i výstup JUMPIFEQ.
run_test "97 - Unit v podmince" 0 "JUMPIFEQ" <<'IFJ'
import ifj26.*
@main def main(): Unit =
    if 1 == 1 then
        ()
    else
        ()
IFJ

# TEST 98: Samostatný výraz v cyklu nesmí opakovaně deklarovat dočasné proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Samostatny vyraz v cyklu“, má vrátit kód 0.
# zkontroluj i výstup ADD.
run_test "98 - Samostatny vyraz v cyklu" 0 "ADD" <<'IFJ'
import ifj26.*
@main def main(): Unit =
    var i = 0
    while i < 2 do
        1 + 2
        i = i + 1
IFJ

# TEST 99: Explicitní Unit zahodí hodnotu uvedenou v return.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unit return literal“, má vrátit kód 0.
# zkontroluj i výstup RETURN.
run_test "99 - Unit return literal" 0 "RETURN" <<'IFJ'
import ifj26.*
def foo(): Unit =
    return 5
@main def main(): Unit =
    foo()
IFJ

# TEST 100: Před return v Unit funkci se vyhodnotí aritmetika.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unit return vyraz“, má vrátit kód 0.
# zkontroluj i výstup ADD.
run_test "100 - Unit return vyraz" 0 "ADD" <<'IFJ'
import ifj26.*
def foo(): Unit =
    return 1 + 2
@main def main(): Unit =
    foo()
IFJ

# TEST 101: Volání ve výrazu return musí zachovat vedlejší efekty.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unit return print“, má vrátit kód 0.
# zkontroluj i výstup WRITE string@X.
run_test "101 - Unit return print" 0 "WRITE string@X" <<'IFJ'
import ifj26.*
def foo(): Unit =
    return print("X")
@main def main(): Unit =
    foo()
IFJ

# TEST 102: Return z vnořené větve zachová vyhodnocení výrazu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Unit return v if“, má vrátit kód 0.
# zkontroluj i výstup ADD.
run_test "102 - Unit return v if" 0 "ADD" <<'IFJ'
import ifj26.*
def foo(): Unit =
    if 1 == 1 then
        return 1 + 2
    else
        return 5
@main def main(): Unit =
    foo()
IFJ

# TEST 103: Odvozený návratový typ Int musí být dostupný generátoru.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Odvozeny Int“, má vrátit kód 0.
# zkontroluj i výstup CALL %foo.
run_test "103 - Odvozeny Int" 0 "CALL %foo" <<'IFJ'
import ifj26.*
def foo() = 5
@main def main(): Unit =
    val x = foo()
    print(x)
IFJ

# TEST 104: Odvozený Unit z poslední podmínky nesmí způsobit interní chybu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Odvozeny Unit z if“, má vrátit kód 0.
# zkontroluj i výstup CALL %foo.
run_test "104 - Odvozeny Unit z if" 0 "CALL %foo" <<'IFJ'
import ifj26.*
def foo() =
    if 1 == 1 then
        ()
    else
        ()
@main def main(): Unit =
    foo()
IFJ

# TEST 105: Odvozený typ String z posledního výrazu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Odvozeny String“, má vrátit kód 0.
# zkontroluj i výstup CALL %foo.
run_test "105 - Odvozeny String" 0 "CALL %foo" <<'IFJ'
import ifj26.*
def foo() =
    val x = "A"
    x + "B"
@main def main(): Unit =
    val x = foo()
    print(x)
IFJ

# AI (ChatGPT): prompt "ok" – pokracovani kontroly syntaxe a semantiky podle IFJ26.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Odvozeny Unit vstupni funkce“, má vrátit kód 0.
run_test "106 - Odvozeny Unit vstupni funkce" 0 <<'IFJ'
import ifj26.*
@main def run() = ()
IFJ

# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Odvozeny Int vstupni funkce“, má vrátit kód 6.
run_test "107 - Odvozeny Int vstupni funkce" 6 <<'IFJ'
import ifj26.*
@main def run() = 42
IFJ

# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Return bez typu vstupni funkce“, má vrátit kód 6.
run_test "108 - Return bez typu vstupni funkce" 6 <<'IFJ'
import ifj26.*
@main def run() =
    return ()
IFJ

# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Odvozeny Unit z dopredneho volani“, má vrátit kód 0.
run_test "109 - Odvozeny Unit z dopredneho volani" 0 <<'IFJ'
import ifj26.*
@main def run() = helper()
def helper() = print("OK")
IFJ

# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Koncove carky na vice radcich“, má vrátit kód 0.
run_test "110 - Koncove carky na vice radcich" 0 <<'IFJ'
import ifj26.*
def f(
    x: Int,
    ): Int = x
@main def run(): Unit =
    val x = f(
        7,
        )
    print(x)
IFJ

# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# udělej integrační test „Koncova carka na stejnem radku“, má vrátit kód 2.
run_test "111 - Koncova carka na stejnem radku" 2 <<'IFJ'
import ifj26.*
def f(x: Int,): Int = x
@main def run(): Unit = ()
IFJ

# ============================================================
# ZÁVĚREČNÝ VÝPIS VÝSLEDKŮ
# ============================================================

echo ""
echo "=================================="
echo "VÝSLEDEK: $passed/$total"
echo "NEÚSPĚŠNÉ TESTY: $failed"
echo "=================================="

# Neúspěšné testy způsobí návratový kód 1.
if [ "$failed" -ne 0 ]; then
    exit 1
fi

echo "VŠECHNY INTEGRAČNÍ TESTY PROŠLY!"
exit 0
