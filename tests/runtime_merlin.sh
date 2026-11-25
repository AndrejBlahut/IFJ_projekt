#!/usr/bin/env bash
# Runtime testy IFJcode26: překlad lokálně, spuštění na Merlinu.
set -euo pipefail

cd "$(dirname "$0")/.."

REMOTE_USER="${IFJ_REMOTE_USER:-xjerabf00}"
JUMP_HOST="${IFJ_JUMP_HOST:-eva.fit.vut.cz}"
TARGET_HOST="${IFJ_TARGET_HOST:-merlin.fit.vut.cz}"
REMOTE="${REMOTE_USER}@${TARGET_HOST}"
JUMP="${REMOTE_USER}@${JUMP_HOST}"

if [ ! -x ./ifj26 ]; then
    echo 'CHYBA: Chybí ./ifj26. Spusť nejdřív make.' >&2
    exit 1
fi

for cmd in ssh scp tar mktemp; do
    command -v "$cmd" >/dev/null || { echo "CHYBA: Chybí $cmd" >&2; exit 1; }
done

workdir=$(mktemp -d)
trap 'rm -rf "$workdir"' EXIT
mkdir -p "$workdir/runtime"

add_case() {
    local name="$1" expected="$2"
    local source="$workdir/runtime/$name.ifj26"
    local compiled="$workdir/runtime/$name.ifjcode26"
    printf '%s' "$expected" > "$workdir/runtime/$name.expected"
    cat > "$source"
    if ! ./ifj26 < "$source" > "$compiled" 2> "$workdir/runtime/$name.compile_error"; then
        echo "FAIL: překlad případu $name" >&2
        cat "$workdir/runtime/$name.compile_error" >&2
        exit 1
    fi
    rm "$workdir/runtime/$name.compile_error"
}

# Runtime test s očekávaným nenulovým návratovým kódem interpretu.
add_runtime_error_case() {
    local name="$1" status="$2"
    add_case "$name" ''
    printf '%s\n' "$status" > "$workdir/runtime/$name.exit"
}

# Program, který musí překladač odmítnout konkrétním kódem.
add_compile_error_case() {
    local name="$1" expected="$2" actual=0
    local source="$workdir/$name.ifj26"
    cat > "$source"
    ./ifj26 < "$source" > "$workdir/$name.code" 2> "$workdir/$name.stderr" || actual=$?
    if [ "$actual" -ne "$expected" ]; then
        printf 'FAIL: %s (překladač exit %d, očekáváno %d)\n' "$name" "$actual" "$expected" >&2
        cat "$workdir/$name.stderr" >&2
        exit 1
    fi
    printf 'PASS: %s (překladač exit %d)\n' "$name" "$actual"
}

# Ověří konkatenaci s cílovou proměnnou jako operandem.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří konkatenaci s cílovou proměnnou jako operandem.
# Očekávaný standardní výstup: 'AB'; návratový kód interpretu 0.
add_case "01_konkatenace_alias" 'AB' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "B"
    text = "A" + text
    print(text)
IFJ

# Ověří opakované použití cílové proměnné při konkatenaci.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří opakované použití cílové proměnné při konkatenaci.
# Očekávaný standardní výstup: 'ABA'; návratový kód interpretu 0.
add_case "02_konkatenace_dvakrat" 'ABA' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "A"
    text = text + "B" + text
    print(text)
IFJ

# Ověří vyhodnocení aritmetického výrazu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří vyhodnocení aritmetického výrazu.
# Očekávaný standardní výstup: '9'; návratový kód interpretu 0.
add_case "03_aritmetika" '9' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = (1 + 2) * 3
    print(x)
IFJ

# Ověří vyhodnocení unárního minusu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří vyhodnocení unárního minusu.
# Očekávaný standardní výstup: '9'; návratový kód interpretu 0.
add_case "04_unarni_minus" '9' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = -(1 + 2) * -3
    print(x)
IFJ

# Ověří výběr větve podmínky.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří výběr větve podmínky.
# Očekávaný standardní výstup: 'vetsi'; návratový kód interpretu 0.
add_case "05_podminka" 'vetsi' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val x = 10
    if x > 5 then
        print("vetsi")
    else
        print("mensi")
IFJ

# Ověří opakování cyklu while a změnu proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří opakování cyklu while a změnu proměnné.
# Očekávaný standardní výstup: '012'; návratový kód interpretu 0.
add_case "06_while" '012' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var x = 0
    while x < 3 do
        print(x)
        x = x + 1
IFJ

# Ověří volání uživatelské funkce s argumenty.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří volání uživatelské funkce s argumenty.
# Očekávaný standardní výstup: '7'; návratový kód interpretu 0.
add_case "07_funkce" '7' <<'IFJ'
import ifj26.*

def secti(a: Int, b: Int): Int =
    a + b

@main
def main(): Unit =
    val vysledek = secti(3, 4)
    print(vysledek)
IFJ

# Ověří výpočet faktoriálu rekurzivním voláním.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří výpočet faktoriálu rekurzivním voláním.
# Očekávaný standardní výstup: '120'; návratový kód interpretu 0.
add_case "08_rekurze" '120' <<'IFJ'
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

# Ověří konkatenaci uvnitř cyklu while.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří konkatenaci uvnitř cyklu while.
# Očekávaný standardní výstup: 'ABB'; návratový kód interpretu 0.
add_case "09_konkatenace_ve_while" 'ABB' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    var text = "A"
    var i = 0
    while i < 2 do
        text = text + "B"
        i = i + 1
    print(text)
IFJ


# Ověří vnořené podmínky.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří vnořené podmínky.
# Očekávaný standardní výstup: '2'; návratový kód interpretu 0.
add_case "10_vnorene_podminky" '2' <<'IFJ'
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

# Ověří vnořené cykly.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří vnořené cykly.
# Očekávaný standardní výstup: '000102101112'; návratový kód interpretu 0.
add_case "11_vnorene_cykly" '000102101112' <<'IFJ'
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

# Ověří podmínku uvnitř cyklu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří podmínku uvnitř cyklu.
# Očekávaný standardní výstup: 'AABB'; návratový kód interpretu 0.
add_case "12_podminka_ve_while" 'AABB' <<'IFJ'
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

# Ověří stínění proměnných v různých rozsazích platnosti.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří stínění proměnných v různých rozsazích platnosti.
# Očekávaný standardní výstup: '30'; návratový kód interpretu 0.
add_case "13_stineni_promenych" '30' <<'IFJ'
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

# Ověří vzájemnou rekurzi funkcí.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří vzájemnou rekurzi funkcí.
# Očekávaný standardní výstup: '1'; návratový kód interpretu 0.
add_case "14_vzajemna_rekurze" '1' <<'IFJ'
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

# Ověří opakované volání funkce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří opakované volání funkce.
# Očekávaný standardní výstup: '24'; návratový kód interpretu 0.
add_case "15_opakovane_volani" '24' <<'IFJ'
import ifj26.*

def dvojnasobek(x: Int): Int =
    return x * 2

@main
def main(): Unit =
    val prvni = dvojnasobek(1)
    val druhy = dvojnasobek(2)
    print(prvni)
    print(druhy)
IFJ

# Ověří návrat z funkce uvnitř cyklu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří návrat z funkce uvnitř cyklu.
# Očekávaný standardní výstup: '42'; návratový kód interpretu 0.
add_case "16_return_ve_while" '42' <<'IFJ'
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

# Ověří implicitní návrat hodnoty.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří implicitní návrat hodnoty.
# Očekávaný standardní výstup: '14'; návratový kód interpretu 0.
add_case "17_implicitni_return" '14' <<'IFJ'
import ifj26.*

def vypocet(a: Int, b: Int): Int =
    val soucet = a + b
    soucet * 2

@main
def main(): Unit =
    val vysledek = vypocet(3, 4)
    print(vysledek)
IFJ


# Runtime testy vestavěných funkcí.
# Ověří převod Double na Int.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod Double na Int.
# Očekávaný standardní výstup: '3'; návratový kód interpretu 0.
add_case "18_toInt" '3' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = toInt(3.75)
    print(result)
IFJ

# Ověří délku řetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří délku řetězce.
# Očekávaný standardní výstup: '4'; návratový kód interpretu 0.
add_case "19_strLength" '4' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = strLength("ahoj")
    print(result)
IFJ

# Ověří převod ASCII kódu na znak.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod ASCII kódu na znak.
# Očekávaný standardní výstup: 'A'; návratový kód interpretu 0.
add_case "20_chr" 'A' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = chr(65)
    print(result)
IFJ

# Ověří převod Int na String.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod Int na String.
# Očekávaný standardní výstup: '123'; návratový kód interpretu 0.
add_case "21_toStr" '123' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = toStr(123)
    print(result)
IFJ

# Ověří výběr podřetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří výběr podřetězce.
# Očekávaný standardní výstup: 'bcd'; návratový kód interpretu 0.
add_case "22_subStr" 'bcd' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = subStr("abcdef", 1, 4)
    print(result)
IFJ

# Ověří získání ASCII hodnoty znaku.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří získání ASCII hodnoty znaku.
# Očekávaný standardní výstup: '66'; návratový kód interpretu 0.
add_case "23_ord" '66' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = ord("ABC", 1)
    print(result)
IFJ

# Ověří načtení platného celého čísla.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří načtení platného celého čísla.
# Očekávaný standardní výstup: '42'; návratový kód interpretu 0.
add_case "24_readInt" '42' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = readInt()
    print(result)
IFJ
printf '42\n' > "$workdir/runtime/24_readInt.stdin"

# Ověří načtení řádku textu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří načtení řádku textu.
# Očekávaný standardní výstup: 'Ahoj'; návratový kód interpretu 0.
add_case "25_readLine" 'Ahoj' <<'IFJ'
import ifj26.*

@main
def main(): Unit =
    val result = readLine()
    print(result)
IFJ
printf 'Ahoj\n' > "$workdir/runtime/25_readLine.stdin"
printf 'Ahoj\n' > "$workdir/runtime/25_readLine.expected"


# Hraniční chování vestavěných funkcí dle specifikace IFJ26.
# Ověří nulový výsledek readInt při EOF.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří nulový výsledek readInt při EOF.
# Očekávaný standardní výstup: '0'; návratový kód interpretu 0.
add_case "26_readInt_eof" '0' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = readInt()
    print(result)
IFJ

# Ověří nulový výsledek readInt při neplatném vstupu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří nulový výsledek readInt při neplatném vstupu.
# Očekávaný standardní výstup: '0'; návratový kód interpretu 0.
add_case "27_readInt_invalid" '0' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = readInt()
    print(result)
IFJ
printf '12x\n' > "$workdir/runtime/27_readInt_invalid.stdin"

# Ověří odmítnutí vstupu readInt s úvodní mezerou.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří odmítnutí vstupu readInt s úvodní mezerou.
# Očekávaný standardní výstup: '0'; návratový kód interpretu 0.
add_case "28_readInt_whitespace" '0' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = readInt()
    print(result)
IFJ
printf ' 42\n' > "$workdir/runtime/28_readInt_whitespace.stdin"

# Ověří nulový výsledek readDouble při EOF.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří nulový výsledek readDouble při EOF.
# Očekávaný standardní výstup: '0x0p+0'; návratový kód interpretu 0.
add_case "29_readDouble_eof" '0x0p+0' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = readDouble()
    print(result)
IFJ

# Ověří nulový výsledek readDouble při neplatném vstupu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří nulový výsledek readDouble při neplatném vstupu.
# Očekávaný standardní výstup: '0x0p+0'; návratový kód interpretu 0.
add_case "30_readDouble_invalid" '0x0p+0' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = readDouble()
    print(result)
IFJ
printf '3.1x\n' > "$workdir/runtime/30_readDouble_invalid.stdin"

# Ověří výsledek -1 při záporném indexu ord.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří výsledek -1 při záporném indexu ord.
# Očekávaný standardní výstup: '-1'; návratový kód interpretu 0.
add_case "31_ord_negative" '-1' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val index = -1
    val result = ord("abc", index)
    print(result)
IFJ

# Ověří výsledek -1 při indexu mimo rozsah řetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří výsledek -1 při indexu mimo rozsah řetězce.
# Očekávaný standardní výstup: '-1'; návratový kód interpretu 0.
add_case "32_ord_high" '-1' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = ord("abc", 3)
    print(result)
IFJ

# Ověří výsledek -1 při použití ord nad prázdným řetězcem.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří výsledek -1 při použití ord nad prázdným řetězcem.
# Očekávaný standardní výstup: '-1'; návratový kód interpretu 0.
add_case "33_ord_empty" '-1' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = ord("", 0)
    print(result)
IFJ

# Ověří převod dolní hranice ASCII (0).
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod dolní hranice ASCII (0).
# Očekávaný standardní výstup: ''; návratový kód interpretu 0.
add_case "34_chr_lower" '' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = chr(0)
    print(result)
IFJ
printf '\000' > "$workdir/runtime/34_chr_lower.expected"

# Ověří převod horní hranice ASCII (127).
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod horní hranice ASCII (127).
# Očekávaný standardní výstup: ''; návratový kód interpretu 0.
add_case "35_chr_upper" '' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = chr(127)
    print(result)
IFJ
printf '\177' > "$workdir/runtime/35_chr_upper.expected"

# Ověří převod Double na String se dvěma desetinnými místy.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod Double na String se dvěma desetinnými místy.
# Očekávaný standardní výstup: '3.75'; návratový kód interpretu 0.
add_case "36_toStr_double" '3.75' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = toStr(3.75)
    print(result)
IFJ

# Ověří zaokrouhlení při převodu Double na String.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří zaokrouhlení při převodu Double na String.
# Očekávaný standardní výstup: '1.23'; návratový kód interpretu 0.
add_case "37_toStr_double_round" '1.23' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = toStr(1.2345)
    print(result)
IFJ

# Ověří prázdný výsledek subStr.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří prázdný výsledek subStr.
# Očekávaný standardní výstup: ''; návratový kód interpretu 0.
add_case "38_subStr_empty" '' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = subStr("abcdef", 2, 2)
    print(result)
IFJ

# Ověří chybu 40 při záporném začátku podřetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 40 při záporném začátku podřetězce.
# Očekávaný návratový kód interpretu: 40.
add_runtime_error_case "39_subStr_negative_start" 40 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val start = -1
    val result = subStr("abc", start, 1)
    print(result)
IFJ

# Ověří chybu 40 při záporném konci podřetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 40 při záporném konci podřetězce.
# Očekávaný návratový kód interpretu: 40.
add_runtime_error_case "40_subStr_negative_end" 40 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val end = -1
    val result = subStr("abc", 0, end)
    print(result)
IFJ

# Ověří chybu 40 při obrácených mezích podřetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 40 při obrácených mezích podřetězce.
# Očekávaný návratový kód interpretu: 40.
add_runtime_error_case "41_subStr_reversed" 40 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = subStr("abc", 2, 1)
    print(result)
IFJ

# Ověří chybu 40 při začátku na hranici délky řetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 40 při začátku na hranici délky řetězce.
# Očekávaný návratový kód interpretu: 40.
add_runtime_error_case "42_subStr_start_length" 40 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = subStr("abc", 3, 3)
    print(result)
IFJ

# Ověří chybu 40 při konci za délkou řetězce.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 40 při konci za délkou řetězce.
# Očekávaný návratový kód interpretu: 40.
add_runtime_error_case "43_subStr_end_overflow" 40 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = subStr("abc", 0, 4)
    print(result)
IFJ

# Ověří chybu 58 při záporném ASCII kódu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 58 při záporném ASCII kódu.
# Očekávaný návratový kód interpretu: 58.
add_runtime_error_case "44_chr_negative" 58 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val code = -1
    val result = chr(code)
    print(result)
IFJ

# Ověří chybu 58 při ASCII kódu nad 127.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 58 při ASCII kódu nad 127.
# Očekávaný návratový kód interpretu: 58.
add_runtime_error_case "45_chr_overflow" 58 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = chr(128)
    print(result)
IFJ

# Ověří chybu 57 při celočíselném dělení nulou.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 57 při celočíselném dělení nulou.
# Očekávaný návratový kód interpretu: 57.
add_runtime_error_case "46_int_div_zero" 57 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val x = 0
    val result = 5 / x
    print(result)
IFJ

# Ověří celočíselné dělení záporné hodnoty.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří celočíselné dělení záporné hodnoty.
# Očekávaný standardní výstup: '-2'; návratový kód interpretu 0.
add_case "47_int_div_negative" '-2' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = -5 / 2
    print(result)
IFJ

# Ověří implicitní převod Int na Double při přiřazení.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří implicitní převod Int na Double při přiřazení.
# Očekávaný standardní výstup: '7'; návratový kód interpretu 0.
add_case "48_widen_assignment" '7' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    var x: Double = 1
    x = 7
    val result = toInt(x)
    print(result)
IFJ

# Ověří implicitní převod Int na Double při předání argumentu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří implicitní převod Int na Double při předání argumentu.
# Očekávaný standardní výstup: '9'; návratový kód interpretu 0.
add_case "49_widen_argument" '9' <<'IFJ'
import ifj26.*
def twice(x: Double): Double = x * 2.0
@main def main(): Unit =
    val base = twice(4)
    val x = base + 1.0
    val result = toInt(x)
    print(result)
IFJ

# Ověří implicitní převod Int na Double při explicitním návratu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří implicitní převod Int na Double při explicitním návratu.
# Očekávaný standardní výstup: '7'; návratový kód interpretu 0.
add_case "50_widen_explicit_return" '7' <<'IFJ'
import ifj26.*
def f(): Double =
    return 7
@main def main(): Unit =
    val x = f()
    val result = toInt(x)
    print(result)
IFJ

# Ověří implicitní převod Int na Double při implicitním návratu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří implicitní převod Int na Double při implicitním návratu.
# Očekávaný standardní výstup: '8'; návratový kód interpretu 0.
add_case "51_widen_implicit_return" '8' <<'IFJ'
import ifj26.*
def f(): Double = 8
@main def main(): Unit =
    val x = f()
    val result = toInt(x)
    print(result)
IFJ

# Ověří odvození návratových typů v řetězci dopředných volání.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří odvození návratových typů v řetězci dopředných volání.
# Očekávaný standardní výstup: '42'; návratový kód interpretu 0.
add_case "52_forward_inference_chain" '42' <<'IFJ'
import ifj26.*
def first() =
    val x = second()
    x + 1
def second() =
    val x = third()
    x + 1
def third() = 40
@main def main(): Unit =
    val result = first()
    print(result)
IFJ

# Ověří návrat hodnoty z větve podmínky.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří návrat hodnoty z větve podmínky.
# Očekávaný standardní výstup: '12'; návratový kód interpretu 0.
add_case "53_return_branch" '12' <<'IFJ'
import ifj26.*
def f(x: Int): Double =
    if x == 0 then
        return 1
    else
        return 2.0
@main def main(): Unit =
    val a = f(0)
    val b = f(1)
    val x = toInt(a)
    val y = toInt(b)
    print(x)
    print(y)
IFJ

# Ověří, že se příkazy za návratem nevykonají.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří 54_after_return.
# Očekávaný standardní výstup: '7'; návratový kód interpretu 0.
add_case "54_after_return" '7' <<'IFJ'
import ifj26.*
def f(): Int =
    return 7
    print("BAD")
@main def main(): Unit =
    val result = f()
    print(result)
IFJ

# AI: prompt: jo pokračujme (testy aritmetiky a relací podle sekce 3 IFJ26).
# Ověří porovnávání řetězcových výrazů.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří porovnávání řetězcových výrazů.
# Očekávaný standardní výstup: 'Y'; návratový kód interpretu 0.
add_case "55_string_expression_comparison" 'Y' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    if "a" + "b" < "ac" then
        print("Y")
    else
        print("N")
IFJ

# Ověří porovnávání hodnot Unit.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří porovnávání hodnot Unit.
# Očekávaný standardní výstup: 'YY'; návratový kód interpretu 0.
add_case "56_unit_comparison" 'YY' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val u = ()
    if u == () then
        print("Y")
    else
        print("N")
    if () != u then
        print("N")
    else
        print("Y")
IFJ

# Ověří porovnávání řetězců uvnitř cyklu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří porovnávání řetězců uvnitř cyklu.
# Očekávaný standardní výstup: 'XX'; návratový kód interpretu 0.
add_case "57_string_comparison_loop" 'XX' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    var s = "a"
    while s + "b" < "a" + "bbb" do
        print("X")
        s = s + "b"
IFJ

# Ověří aritmetiku s operandy Int a Double.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří aritmetiku s operandy Int a Double.
# Očekávaný standardní výstup: '10.00'; návratový kód interpretu 0.
add_case "58_mixed_arithmetic" '10.00' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val x = (2 + 0.5) * (8.0 - 4)
    val text = toStr(x)
    print(text)
IFJ

# Ověří porovnávání hodnot Int a Double.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří porovnávání hodnot Int a Double.
# Očekávaný standardní výstup: 'YYY'; návratový kód interpretu 0.
add_case "59_mixed_comparison" 'YYY' <<'IFJ'
import ifj26.*
@main def main(): Unit =
    if 2 + 0.5 <= 3 then
        print("Y")
    else
        print("N")
    if 2 == 2.0 then
        print("Y")
    else
        print("N")
    if 3.0 >= 2 then
        print("Y")
    else
        print("N")
IFJ

# Ověří chybu 57 při desetinném dělení nulou.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 57 při desetinném dělení nulou.
# Očekávaný návratový kód interpretu: 57.
add_runtime_error_case "60_double_div_zero" 57 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val x = 5.0 / 0.0
    print(x)
IFJ

# AI (ChatGPT): prompt "ok" – pokracovani kontroly syntaxe a semantiky podle IFJ26.
# Ověří odvozený návratový typ vstupní funkce.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří odvozený návratový typ vstupní funkce.
# Očekávaný standardní výstup: 'OK'; návratový kód interpretu 0.
add_case "61_inferred_main" 'OK' <<'IFJ'
import ifj26.*
@main def run() = helper()
def helper() = print("OK")
IFJ

# AI (ChatGPT): prompt: uploaded runtime log, FAIL: 61_inferred_main (interpret exit 52).
# Ověří vstupní funkci s jiným názvem než main.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří vstupní funkci s jiným názvem než main.
# Očekávaný standardní výstup: 'OK'; návratový kód interpretu 0.
add_case "62_named_entry_with_main_helper" 'OK' <<'IFJ'
import ifj26.*
def main(): Unit = print("BAD")
@main def run(): Unit = print("OK")
IFJ

# Ověří typovou chybu 6 i v nedosažitelném kódu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří typovou chybu 6 i v nedosažitelném kódu.
# Očekávaný návratový kód překladače: 6.
add_compile_error_case "sem_unreachable_type" 6 <<'IFJ'
import ifj26.*
def f(): Int =
    return 7
    val x: Int = "bad"
@main def main(): Unit =
    ()
IFJ

# Ověří syntaktickou chybu 2 při řetězení relačních operátorů.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří syntaktickou chybu 2 při řetězení relačních operátorů.
# Očekávaný návratový kód překladače: 2.
add_compile_error_case "sem_relational_chain" 2 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    if 1 < 2 < 3 then
        ()
    else
        ()
IFJ

# Ověří typovou chybu 6 při deklaraci proměnné Boolean.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří typovou chybu 6 při deklaraci proměnné Boolean.
# Očekávaný návratový kód překladače: 6.
add_compile_error_case "sem_boolean_variable" 6 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val x = 1 < 2
    print(x)
IFJ

# AI (ChatGPT): prompt: "ok"; context: test recursion, multiple parameters,
# nested returns, Unit side effects and return type inference.
# Ověří nezávislost lokálních proměnných při rekurzi.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří nezávislost lokálních proměnných při rekurzi.
# Očekávaný standardní výstup: '15'; návratový kód interpretu 0.
add_case "63_recursive_locals" '15' <<'IFJ'
import ifj26.*
def sum(n: Int): Int =
    if n == 0 then
        return 0
    else
        val next = n - 1
        val partial = sum(next)
        return partial + n
@main def run(): Unit =
    val result = sum(5)
    print(result)
IFJ

# Ověří předávání argumentů různých datových typů.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří předávání argumentů různých datových typů.
# Očekávaný standardní výstup: 'A7.50()'; návratový kód interpretu 0.
add_case "64_mixed_parameters" 'A7.50()' <<'IFJ'
import ifj26.*
def show(s: String, d: Double, i: Int, u: Unit): Unit =
    print(s)
    val total = d + i
    val text = toStr(total)
    print(text)
    print(u)
@main def main(): Unit =
    show("A", 2.5, 5, ())
IFJ

# Ověří návrat z vnořeného bloku.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří návrat z vnořeného bloku.
# Očekávaný standardní výstup: '12'; návratový kód interpretu 0.
add_case "65_nested_return" '12' <<'IFJ'
import ifj26.*
def select(n: Int): Int =
    if n > 0 then
        if n == 1 then
            return 12
        else
            return 13
    else
        return 14
@main def main(): Unit =
    val result = select(1)
    print(result)
IFJ

# Ověří zachování vedlejších efektů při návratu Unit.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří zachování vedlejších efektů při návratu Unit.
# Očekávaný standardní výstup: 'AB()'; návratový kód interpretu 0.
add_case "66_unit_side_effect" 'AB()' <<'IFJ'
import ifj26.*
def effect(): Int =
    print("A")
    5
def discard(): Unit =
    return effect()
@main def main(): Unit =
    val u = discard()
    print("B")
    print(u)
IFJ

# Ověří rekurzivní práci s řetězci.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří rekurzivní práci s řetězci.
# Očekávaný standardní výstup: '321'; návratový kód interpretu 0.
add_case "67_recursive_string" '321' <<'IFJ'
import ifj26.*
def digits(n: Int): String =
    if n == 0 then
        return ""
    else
        val prefix = toStr(n)
        val next = n - 1
        val suffix = digits(next)
        return prefix + suffix
@main def main(): Unit =
    val result = digits(3)
    print(result)
IFJ

# Ověří opakovaná volání funkcí.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří opakovaná volání funkcí.
# Očekávaný standardní výstup: '14'; návratový kód interpretu 0.
add_case "68_repeated_calls" '14' <<'IFJ'
import ifj26.*
def twice(n: Int): Int = n * 2
@main def main(): Unit =
    var i = 1
    var total = 0
    while i < 4 do
        val result = twice(i)
        total = total + result
        i = i + 1
    val extra = twice(1)
    total = total + extra
    print(total)
IFJ

# Ověří prioritu násobení před sčítáním.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří prioritu násobení před sčítáním.
# Očekávaný standardní výstup: '14'; návratový kód interpretu 0.
add_case "69_operator_precedence" '14' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = 2 + 3 * 4
    print(x)
IFJ

# Ověří změnu priority operátorů pomocí závorek.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří změnu priority operátorů pomocí závorek.
# Očekávaný standardní výstup: '20'; návratový kód interpretu 0.
add_case "70_parentheses_precedence" '20' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = (2 + 3) * 4
    print(x)
IFJ

# Ověří levou asociativitu odčítání.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří levou asociativitu odčítání.
# Očekávaný standardní výstup: '5'; návratový kód interpretu 0.
add_case "71_subtraction_associativity" '5' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = 10 - 3 - 2
    print(x)
IFJ

# Ověří levou asociativitu dělení.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří levou asociativitu dělení.
# Očekávaný standardní výstup: '5'; návratový kód interpretu 0.
add_case "72_division_associativity" '5' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = 100 / 10 / 2
    print(x)
IFJ

# Ověří unární minus před závorkou.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří unární minus před závorkou.
# Očekávaný standardní výstup: '-14'; návratový kód interpretu 0.
add_case "73_unary_parentheses" '-14' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = -(2 + 3 * 4)
    print(x)
IFJ

# Ověří kombinaci vnořené aritmetiky a závorek.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří kombinaci vnořené aritmetiky a závorek.
# Očekávaný standardní výstup: '21'; návratový kód interpretu 0.
add_case "74_nested_arithmetic" '21' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = ((2 + 3) * (8 - 2)) / 2 + 6
    print(x)
IFJ

# Ověří syntaktickou chybu 2 při prázdném těle funkce.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří syntaktickou chybu 2 při prázdném těle funkce.
# Očekávaný návratový kód překladače: 2.
add_compile_error_case "syn_empty_function" 2 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
IFJ

# Ověří syntaktickou chybu 2 při chybějícím operandu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří syntaktickou chybu 2 při chybějícím operandu.
# Očekávaný návratový kód překladače: 2.
add_compile_error_case "syn_missing_operand" 2 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = 5 +
    print(x)
IFJ

# Ověří syntaktickou chybu 2 při chybějící uzavírací závorce.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří syntaktickou chybu 2 při chybějící uzavírací závorce.
# Očekávaný návratový kód překladače: 2.
add_compile_error_case "syn_missing_parenthesis" 2 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = (2 + 3
IFJ

# Ověří syntaktickou chybu 2 při chybějícím operátoru.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří syntaktickou chybu 2 při chybějícím operátoru.
# Očekávaný návratový kód překladače: 2.
add_compile_error_case "syn_missing_operator" 2 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = 2 3
    print(x)
IFJ

# Ověří syntaktickou chybu 2 při chybějící inicializaci.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří syntaktickou chybu 2 při chybějící inicializaci.
# Očekávaný návratový kód překladače: 2.
add_compile_error_case "syn_missing_initializer" 2 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x: Int
    print(x)
IFJ

# Ověří syntaktickou chybu 2 při chybějící čárce mezi argumenty.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří syntaktickou chybu 2 při chybějící čárce mezi argumenty.
# Očekávaný návratový kód překladače: 2.
add_compile_error_case "syn_missing_comma" 2 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = ord("abc" 1)
    print(x)
IFJ

# Ověří lexikální chybu 1 při samotném podtržítku.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří lexikální chybu 1 při samotném podtržítku.
# Očekávaný návratový kód překladače: 1.
add_compile_error_case "lex_underscore_identifier" 1 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val _ = 10
IFJ

# Ověří lexikální chybu 1 při nepovolené příponě čísla.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří lexikální chybu 1 při nepovolené příponě čísla.
# Očekávaný návratový kód překladače: 1.
add_compile_error_case "lex_invalid_float_suffix" 1 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = 3.14f
IFJ

# Ověří lexikální chybu 1 při dvojitém podtržítku.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří lexikální chybu 1 při dvojitém podtržítku.
# Očekávaný návratový kód překladače: 1.
add_compile_error_case "lex_double_underscore" 1 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = 1__000
IFJ

# Ověří lexikální chybu 1 při neukončeném víceřádkovém řetězci.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří lexikální chybu 1 při neukončeném víceřádkovém řetězci.
# Očekávaný návratový kód překladače: 1.
add_compile_error_case "lex_unterminated_multiline" 1 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = """abc
IFJ

# Ověří lexikální chybu 1 při neplatné anotaci.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří lexikální chybu 1 při neplatné anotaci.
# Očekávaný návratový kód překladače: 1.
add_compile_error_case "lex_invalid_annotation" 1 <<'IFJ'
import ifj26.*
@unknown
def main(): Unit =
    print("OK")
IFJ

# Ověří lexikální chybu 1 při samostatném vykřičníku.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří lexikální chybu 1 při samostatném vykřičníku.
# Očekávaný návratový kód překladače: 1.
add_compile_error_case "lex_invalid_exclamation" 1 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = !5
IFJ

# Ověří chybu 4 při duplicitních názvech parametrů.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 4 při duplicitních názvech parametrů.
# Očekávaný návratový kód překladače: 4.
add_compile_error_case "sem_duplicate_parameters" 4 <<'IFJ'
import ifj26.*
def foo(x: Int, x: Int): Int =
    x
@main
def main(): Unit =
    print("OK")
IFJ

# Ověří chybu 6 při rekurzi bez explicitního návratového typu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 6 při rekurzi bez explicitního návratového typu.
# Očekávaný návratový kód překladače: 6.
add_compile_error_case "sem_recursive_inference" 6 <<'IFJ'
import ifj26.*
def foo(x: Int) = foo(x)
@main
def main(): Unit =
    print("OK")
IFJ

# Ověří chybu 6 při return bez deklarovaného návratového typu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 6 při return bez deklarovaného návratového typu.
# Očekávaný návratový kód překladače: 6.
add_compile_error_case "sem_return_without_annotation" 6 <<'IFJ'
import ifj26.*
def foo() =
    return 42
@main
def main(): Unit =
    print("OK")
IFJ

# Ověří chybu 3 při použití proměnné ve vlastní inicializaci.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 3 při použití proměnné ve vlastní inicializaci.
# Očekávaný návratový kód překladače: 3.
add_compile_error_case "sem_self_initialization" 3 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = x + 1
    print(x)
IFJ

# Ověří chybu 3 při použití proměnné mimo rozsah cyklu.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 3 při použití proměnné mimo rozsah cyklu.
# Očekávaný návratový kód překladače: 3.
add_compile_error_case "sem_while_scope" 3 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    var i = 0
    while i < 1 do
        val x = 42
        i = i + 1
    print(x)
IFJ

# Ověří typovou chybu 6 při odčítání řetězců.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří typovou chybu 6 při odčítání řetězců.
# Očekávaný návratový kód překladače: 6.
add_compile_error_case "sem_string_subtraction" 6 <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = "abc" - "a"
    print(x)
IFJ

# Ověří převod záporného Double na Int.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod záporného Double na Int.
# Očekávaný standardní výstup: '-3'; návratový kód interpretu 0.
add_case "75_toInt_negative" '-3' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = -3.75
    val result = toInt(x)
    print(result)
IFJ

# Ověří převod záporného Int na String.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod záporného Int na String.
# Očekávaný standardní výstup: '-123'; návratový kód interpretu 0.
add_case "76_toStr_negative_int" '-123' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = -123
    val result = toStr(x)
    print(result)
IFJ

# Ověří převod záporného Double na String.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří převod záporného Double na String.
# Očekávaný standardní výstup: '-3.75'; návratový kód interpretu 0.
add_case "77_toStr_negative_double" '-3.75' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = -3.75
    val result = toStr(x)
    print(result)
IFJ

# Ověří délku prázdného řetězce.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří délku prázdného řetězce.
# Očekávaný standardní výstup: '0'; návratový kód interpretu 0.
add_case "78_strLength_empty" '0' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val result = strLength("")
    print(result)
IFJ

# Ověří délku řetězce s escape sekvencemi.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří délku řetězce s escape sekvencemi.
# Očekávaný standardní výstup: '3'; návratový kód interpretu 0.
add_case "79_strLength_escape" '3' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val result = strLength("A\nB")
    print(result)
IFJ

# Ověří načtení platného desetinného čísla.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří načtení platného desetinného čísla.
# Očekávaný standardní výstup: '3.75'; návratový kód interpretu 0.
add_case "80_readDouble_valid" '3.75' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = readDouble()
    val result = toStr(x)
    print(result)
IFJ
printf '3.75\n' > "$workdir/runtime/80_readDouble_valid.stdin"

# Ověří prázdný výsledek readLine při EOF.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří prázdný výsledek readLine při EOF.
# Očekávaný standardní výstup: '0'; návratový kód interpretu 0.
add_case "81_readLine_eof" '0' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = readLine()
    val result = strLength(x)
    print(result)
IFJ

# Ověří vzájemný převod znaku a jeho ASCII hodnoty.
# AI (ChatGPT), rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří vzájemný převod znaku a jeho ASCII hodnoty.
# Očekávaný standardní výstup: '65'; návratový kód interpretu 0.
add_case "82_chr_ord_roundtrip" '65' <<'IFJ'
import ifj26.*
@main
def main(): Unit =
    val x = chr(65)
    val result = ord(x, 0)
    print(result)
IFJ

# Statické chyby se ověřují lokálně, ještě před nahráním na Merlin.
# Ověří chybu 3 při použití nedefinované proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 3 při použití nedefinované proměnné.
# Očekávaný návratový kód překladače: 3.
add_compile_error_case "sem_undefined" 3 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    print(missing)
IFJ

# Ověří chybu 4 při duplicitní deklaraci.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 4 při duplicitní deklaraci.
# Očekávaný návratový kód překladače: 4.
add_compile_error_case "sem_redefinition" 4 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val x = 1
    val x = 2
IFJ

# Ověří chybu 5 při nesprávném typu argumentu.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 5 při nesprávném typu argumentu.
# Očekávaný návratový kód překladače: 5.
add_compile_error_case "sem_wrong_arg_type" 5 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val result = strLength(123)
    print(result)
IFJ

# Ověří typovou chybu 6 při nesprávném přiřazení.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří typovou chybu 6 při nesprávném přiřazení.
# Očekávaný návratový kód překladače: 6.
add_compile_error_case "sem_wrong_assignment_type" 6 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    var x: Int = 1
    x = "abc"
IFJ

# Ověří chybu 7 při přiřazení do neměnné proměnné.
# AI – původ k ověření, rekonstrukce zadání (nejde o původní prompt):
# Připrav program IFJ26, který ověří chybu 7 při přiřazení do neměnné proměnné.
# Očekávaný návratový kód překladače: 7.
add_compile_error_case "sem_assign_val" 7 <<'IFJ'
import ifj26.*
@main def main(): Unit =
    val x = 1
    x = 2
IFJ

# Spouštění a porovnání výsledků probíhá na Merlinu.
cat > "$workdir/runtime/run_remote.sh" <<'SH'
#!/usr/bin/env bash
set -uo pipefail
cd "$HOME/ifj_runtime_tests/runtime" || exit 1
if [ ! -x "$HOME/ic26int" ]; then
    echo 'CHYBA: Na Merlinu chybí spustitelný ~/ic26int' >&2
    exit 1
fi
passed=0
failed=0
for file in *.ifjcode26; do
    name="${file%.ifjcode26}"
    input="/dev/null"
    if [ -f "$name.stdin" ]; then
        input="$name.stdin"
    fi
    if command -v timeout >/dev/null 2>&1; then
        timeout 10 "$HOME/ic26int" "$file" < "$input" > "$name.actual" 2> "$name.stderr"
    else
        "$HOME/ic26int" "$file" < "$input" > "$name.actual" 2> "$name.stderr"
    fi
    status=$?
    expected_status=0
    if [ -f "$name.exit" ]; then
        expected_status=$(cat "$name.exit")
    fi
    if [ "$status" -eq "$expected_status" ] && cmp -s "$name.expected" "$name.actual"; then
        printf 'PASS: %s\n' "$name"
        passed=$((passed + 1))
    else
        printf 'FAIL: %s (interpret exit %d, očekáváno %d)\n' "$name" "$status" "$expected_status"
        printf '  očekáváno: '; cat "$name.expected"; printf '\n'
        printf '  skutečně:  '; cat "$name.actual"; printf '\n'
        if [ -s "$name.stderr" ]; then
            echo '  stderr:'; cat "$name.stderr"
        fi
        failed=$((failed + 1))
    fi
done
printf '\nVÝSLEDEK: %d úspěšných, %d neúspěšných\n' "$passed" "$failed"
[ "$failed" -eq 0 ]
SH
chmod +x "$workdir/runtime/run_remote.sh"

COPYFILE_DISABLE=1 tar --no-xattrs -czf "$workdir/runtime_tests.tar.gz" -C "$workdir" runtime

runtime_count=$(find "$workdir/runtime" -type f -name '*.ifj26' | wc -l | tr -d '[:space:]')
echo "Nahrávám $runtime_count runtime testů na Merlin (jedno SCP připojení)..."
scp -o StrictHostKeyChecking=ask -J "$JUMP" "$workdir/runtime_tests.tar.gz" "$REMOTE:~/ifj_runtime_tests.tar.gz"

echo 'Spouštím testy na Merlinu (jedno SSH připojení)...'
ssh -J "$JUMP" "$REMOTE" \
    'mkdir -p ~/ifj_runtime_tests && tar -xzf ~/ifj_runtime_tests.tar.gz -C ~/ifj_runtime_tests && bash ~/ifj_runtime_tests/runtime/run_remote.sh'
