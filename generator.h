/*
 * IFJ26 – generátor cílového kódu IFJcode26
 * Autor: Filip Jeřábek (xjerabf00)
 */
#ifndef GENERATOR_H
#define GENERATOR_H

#include <stddef.h>
#include <stdio.h>

#include "ast.h"

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * uprav mi rozhraní generátoru, potřebuju přes callback získat typ a operand
 * identifikátoru
 */

/* Funkce pro získání typu a operandu identifikátoru. */
typedef int (*GeneratorResolveIdentifier)(void *context, const char *name,
                                          DataType *type, char *operand,
                                          size_t operand_size);

/* Uchovává funkci pro vyhledávání identifikátorů a její kontext. */
typedef struct {
    GeneratorResolveIdentifier resolve;
    void *context;
} GeneratorTypeResolver;

/*
 * AI (ChatGPT) – rekonstruovaný prompt:
 * doplň mi do struktury Generator pole pomocných proměnných AST, jejich počet
 * a kapacitu
 */

/* Uchovává stav generátoru, výstup a pomocné údaje. */
typedef struct {
    FILE *output;
    unsigned long label_counter;
    unsigned long temporary_counter;
    void *ast_temp_bindings;
    size_t ast_temp_binding_count;
    size_t ast_temp_binding_capacity;
    int failed;
} Generator;

/*
 * Inicializuje generátor pro zápis do zadaného souboru.
 * Používá se nad novým objektem nebo po generator_destroy().
 */
int generator_init(Generator *generator, FILE *output);

/*
 * Uvolní pomocné struktury generátoru bez uzavření výstupního souboru.
 * AST a kontext resolveru musí zůstat platné během generování.
 */
void generator_destroy(Generator *generator);

/* Zapíše hlavičku cílového jazyka IFJcode26. */
int generator_emit_header(Generator *generator);

/* Deklaruje proměnnou v globálním, lokálním nebo dočasném rámci. */
int generator_emit_defvar(Generator *generator, const char *frame,
                          const char *name);

/* Vygeneruje deklaraci lokální proměnné s podporovaným literálem z AST. */
int generator_emit_ast_var_decl(Generator *generator,
                                const AstNode *declaration);

/* Vygeneruje deklaraci celočíselné proměnné z AST. */
int generator_emit_ast_int_var_decl(Generator *generator,
                                    const AstNode *declaration);

/* Přiřadí podporovaný literál z AST do existující proměnné. */
int generator_emit_ast_assignment(Generator *generator,
                                  const AstNode *assignment);

/*
 * Vygeneruje celočíselný výraz s literály nebo identifikátory.
 * Podporuje sčítání, odčítání, násobení a celočíselné dělení.
 */
int generator_emit_ast_int_binary_expr(Generator *generator,
                                       const AstNode *expression,
                                       const char *destination);

/* Vygeneruje jednoduchý aritmetický výraz typu Double. */
int generator_emit_ast_double_binary_expr(Generator *generator,
                                          const AstNode *expression,
                                          const char *destination);

/*
 * Připraví pomocnou proměnnou pro smíšený číselný výraz.
 * Tato verze nepodporuje identifikátory ani vnořené výrazy.
 */
int generator_prepare_ast_numeric_expr(Generator *generator,
                                       const AstNode *expression);

/*
 * Vygeneruje jednoduchý číselný výraz do cílové proměnné.
 * Při smíšených typech vyžaduje předchozí přípravu.
 */
int generator_emit_ast_numeric_expr(Generator *generator,
                                    const AstNode *expression,
                                    const char *destination);

/*
 * Připraví číselný výraz s podporou identifikátorů.
 * Resolver poskytuje typy a operandy použitých proměnných.
 */
int generator_prepare_ast_numeric_expr_with_resolver(
    Generator *generator, const AstNode *expression,
    const GeneratorTypeResolver *resolver);

/* Vygeneruje číselný výraz s využitím resolveru identifikátorů. */
int generator_emit_ast_numeric_expr_with_resolver(
    Generator *generator, const AstNode *expression, const char *destination,
    const GeneratorTypeResolver *resolver);

/*
 * Připraví pomocné proměnné pro vnořené celočíselné výrazy.
 * Deklarace se vytvářejí před vstupem do řídicích bloků.
 */
int generator_prepare_ast_int_binary_expr(Generator *generator,
                                          const AstNode *expression);

/* Zapíše instrukci MOVE pro přiřazení hodnoty do proměnné. */
int generator_emit_move(Generator *generator, const char *destination,
                        const char *source);

/* Zapíše instrukci WRITE pro výpis hodnoty. */
int generator_emit_write(Generator *generator, const char *symbol);

/* Zapíše instrukci READ pro načtení hodnoty zvoleného typu. */
int generator_emit_read(Generator *generator, const char *destination,
                        const char *type);

/* Zapíše instrukci STRLEN pro získání délky řetězce. */
int generator_emit_strlen(Generator *generator, const char *destination,
                          const char *symbol);

/* Zapíše instrukci CONCAT pro spojení dvou řetězců. */
int generator_emit_concat(Generator *generator, const char *destination,
                          const char *left, const char *right);

/* Zapíše instrukci GETCHAR pro získání znaku z řetězce. */
int generator_emit_getchar(Generator *generator, const char *destination,
                           const char *string_symbol, const char *index_symbol);

/* Zapíše instrukci FLOAT2INT pro převod desetinného čísla na celé. */
int generator_emit_float2int(Generator *generator, const char *destination,
                             const char *symbol);

/* Zapíše instrukci INT2CHAR pro převod čísla na znak. */
int generator_emit_int2char(Generator *generator, const char *destination,
                            const char *symbol);

/* Zapíše instrukci STRI2INT pro získání číselného kódu znaku. */
int generator_emit_stri2int(Generator *generator, const char *destination,
                            const char *string_symbol,
                            const char *index_symbol);

/* Zapíše instrukci FLOAT2STR pro převod desetinného čísla na řetězec. */
int generator_emit_float2str(Generator *generator, const char *destination,
                             const char *symbol);

/* Zapíše instrukci INT2STR pro převod celého čísla na řetězec. */
int generator_emit_int2str(Generator *generator, const char *destination,
                           const char *symbol);

/* Zapíše instrukci TYPE pro zjištění typu hodnoty. */
int generator_emit_type(Generator *generator, const char *destination,
                        const char *symbol);

/* Zapíše instrukci ISINT pro ověření celočíselné hodnoty. */
int generator_emit_isint(Generator *generator, const char *destination,
                         const char *symbol);

/* Zapíše instrukci SETCHAR pro změnu znaku v řetězci. */
int generator_emit_setchar(Generator *generator, const char *destination,
                           const char *index_symbol,
                           const char *replacement_symbol);

/* Vygeneruje implementaci vestavěné funkce strLength. */
int generator_emit_builtin_strlen(Generator *generator);

/* Vygeneruje implementaci vestavěné funkce toInt. */
int generator_emit_builtin_toint(Generator *generator);

/* Vygeneruje implementaci vestavěné funkce chr. */
int generator_emit_builtin_chr(Generator *generator);

/* Vygeneruje implementaci vestavěné funkce readInt. */
int generator_emit_builtin_readint(Generator *generator);

/* Vygeneruje implementaci vestavěné funkce readDouble. */
int generator_emit_builtin_readdouble(Generator *generator);

/* Vygeneruje implementaci vestavěné funkce ord. */
int generator_emit_builtin_ord(Generator *generator);

/* Vygeneruje implementaci vestavěné funkce subStr. */
int generator_emit_builtin_substr(Generator *generator);

/* Vygeneruje implementaci vestavěné funkce readLine. */
int generator_emit_builtin_readline(Generator *generator);

/* Zapíše řetězec z C do cílového jazyka IFJcode26. */
int generator_emit_write_string(Generator *generator, const char *value,
                                size_t length);

/* Zapíše instrukci EXIT pro ukončení programu. */
int generator_emit_exit(Generator *generator, const char *symbol);

/* Zapíše řetězcovou konstantu ve formátu IFJcode26. */
int generator_emit_string_constant(Generator *generator, const char *value,
                                   size_t length);

/* Naformátuje celočíselnou konstantu do tvaru int@hodnota. */
int generator_format_int_literal(char *buffer, size_t buffer_size,
                                 long long value);

/* Naformátuje desetinnou konstantu do tvaru float@hodnota. */
int generator_format_float_literal(char *buffer, size_t buffer_size,
                                   double value);

/* Zapíše instrukci ADD pro sčítání dvou hodnot. */
int generator_emit_add(Generator *generator, const char *destination,
                       const char *left, const char *right);

/* Zapíše instrukci SUB pro odčítání dvou hodnot. */
int generator_emit_sub(Generator *generator, const char *destination,
                       const char *left, const char *right);

/* Zapíše instrukci MUL pro násobení dvou hodnot. */
int generator_emit_mul(Generator *generator, const char *destination,
                       const char *left, const char *right);

/* Zapíše instrukci IDIV pro celočíselné dělení. */
int generator_emit_idiv(Generator *generator, const char *destination,
                        const char *left, const char *right);

/* Zapíše instrukci DIV pro dělení desetinných čísel. */
int generator_emit_div(Generator *generator, const char *destination,
                       const char *left, const char *right);

/* Zapíše instrukci INT2FLOAT pro převod celého čísla na desetinné. */
int generator_emit_int2float(Generator *generator, const char *destination,
                             const char *source);

/* Zapíše instrukci LT pro porovnání menší než. */
int generator_emit_lt(Generator *generator, const char *destination,
                      const char *left, const char *right);

/* Zapíše instrukci GT pro porovnání větší než. */
int generator_emit_gt(Generator *generator, const char *destination,
                      const char *left, const char *right);

/* Zapíše instrukci EQ pro porovnání rovnosti hodnot. */
int generator_emit_eq(Generator *generator, const char *destination,
                      const char *left, const char *right);

/* Vygeneruje relační porovnání typově kompatibilních operandů. */
int generator_emit_comparison(Generator *generator, AstOperator op,
                              const char *destination, const char *left,
                              const char *right);

/* Připraví pomocnou proměnnou pro porovnání hodnot Int a Double. */
int generator_prepare_ast_comparison_with_resolver(
    Generator *generator, const AstNode *expression,
    const GeneratorTypeResolver *resolver);

/* Vygeneruje porovnání číselných operandů z AST. */
int generator_emit_ast_comparison_with_resolver(
    Generator *generator, const AstNode *expression, const char *destination,
    const GeneratorTypeResolver *resolver);

/* Zapíše instrukci NOT pro negaci logické hodnoty. */
int generator_emit_not(Generator *generator, const char *destination,
                       const char *source);

/* Zapíše instrukci AND pro logický součin dvou hodnot. */
int generator_emit_and(Generator *generator, const char *destination,
                       const char *left, const char *right);

/* Zapíše instrukci OR pro logický součet dvou hodnot. */
int generator_emit_or(Generator *generator, const char *destination,
                      const char *left, const char *right);

/* Zapíše instrukci LABEL pro vytvoření návěští. */
int generator_emit_label(Generator *generator, const char *label);

/* Zapíše instrukci JUMP pro nepodmíněný skok. */
int generator_emit_jump(Generator *generator, const char *label);

/* Zapíše instrukci JUMPIFEQ pro skok při rovnosti operandů. */
int generator_emit_jumpifeq(Generator *generator, const char *label,
                            const char *left, const char *right);

/* Zapíše instrukci JUMPIFNEQ pro skok při nerovnosti operandů. */
int generator_emit_jumpifneq(Generator *generator, const char *label,
                             const char *left, const char *right);

/* Vygeneruje začátek podmínky if a připraví návěští větví. */
int generator_emit_if_begin(Generator *generator, const char *condition,
                            char *else_label, size_t else_label_size,
                            char *end_label, size_t end_label_size);

/* Vygeneruje přechod z větve if do větve else. */
int generator_emit_if_else(Generator *generator, const char *else_label,
                           const char *end_label);

/* Vygeneruje ukončení podmínky if/else. */
int generator_emit_if_end(Generator *generator, const char *end_label);

/* Vygeneruje začátek cyklu while a jeho návěští. */
int generator_emit_while_begin(Generator *generator, char *start_label,
                               size_t start_label_size, char *end_label,
                               size_t end_label_size);

/* Vygeneruje kontrolu podmínky cyklu while. */
int generator_emit_while_condition(Generator *generator, const char *condition,
                                   const char *end_label);

/* Vygeneruje skok na začátek cyklu a jeho koncové návěští. */
int generator_emit_while_end(Generator *generator, const char *start_label,
                             const char *end_label);

/* Zapíše instrukci CREATEFRAME pro vytvoření dočasného rámce. */
int generator_emit_createframe(Generator *generator);

/* Zapíše instrukci PUSHFRAME pro aktivování lokálního rámce. */
int generator_emit_pushframe(Generator *generator);

/* Zapíše instrukci POPFRAME pro odstranění lokálního rámce. */
int generator_emit_popframe(Generator *generator);

/* Zapíše instrukci CALL pro volání funkce. */
int generator_emit_call(Generator *generator, const char *label);

/* Zapíše instrukci RETURN pro návrat z funkce. */
int generator_emit_return(Generator *generator);

/* Zapíše instrukci PUSHS pro uložení hodnoty na zásobník. */
int generator_emit_pushs(Generator *generator, const char *symbol);

/* Zapíše instrukci POPS pro získání hodnoty ze zásobníku. */
int generator_emit_pops(Generator *generator, const char *destination);

/* Vytvoří jedinečný název pomocné lokální proměnné. */
int generator_make_temporary(Generator *generator, char *buffer,
                             size_t buffer_size);

/* Vytvoří jedinečný název návěští. */
int generator_make_label(Generator *generator, char *buffer,
                         size_t buffer_size);

/*
 * Vygeneruje celý program IFJcode26 z kořenového uzlu AST_PROGRAM.
 * Předpokládá úspěšné provedení sémantické analýzy.
 * Při úspěchu vrátí 0, při chybě -1.
 */
int generator_emit_program(Generator *generator, const AstNode *program);

#endif
