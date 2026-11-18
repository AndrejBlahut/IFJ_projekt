#ifndef GENERATOR_H
#define GENERATOR_H

#include <stddef.h>
#include <stdio.h>

typedef struct {
    FILE *output;
    unsigned long label_counter;
    unsigned long temporary_counter;
    int failed;
} Generator;

/** Inicializuje emitor pro zapisovani do predaneho souboru. */
int generator_init(Generator *generator, FILE *output);

/** Vypise hlavicku ciloveho jazyka IFJcode26. */
int generator_emit_header(Generator *generator);

/** Vypise instrukci DEFVAR pro promennou v ramci GF, LF nebo TF. */
int generator_emit_defvar(Generator *generator, const char *frame,
                          const char *name);

/** Vypise instrukci MOVE s cilovou promennou a symbolem. */
int generator_emit_move(Generator *generator, const char *destination,
                        const char *source);

/** Vypise instrukci WRITE pro obecny symbol. */
int generator_emit_write(Generator *generator, const char *symbol);

/** Vypise instrukci READ pro promennou a typ int, float, string nebo bool. */
int generator_emit_read(Generator *generator, const char *destination,
                        const char *type);

/** Vypise instrukci STRLEN pro symbol typu retezec. */
int generator_emit_strlen(Generator *generator, const char *destination,
                          const char *symbol);

/** Vypise instrukci CONCAT pro dva symboly typu retezec. */
int generator_emit_concat(Generator *generator, const char *destination,
                          const char *left, const char *right);

/** Vypise instrukci GETCHAR pro retezec a ciselny index. */
int generator_emit_getchar(Generator *generator, const char *destination,
                           const char *string_symbol,
                           const char *index_symbol);

/** Vypise instrukci FLOAT2INT bez kontroly runtime typu. */
int generator_emit_float2int(Generator *generator, const char *destination,
                             const char *symbol);

/** Vypise instrukci INT2CHAR bez kontroly rozsahu hodnoty. */
int generator_emit_int2char(Generator *generator, const char *destination,
                            const char *symbol);

/** Vypise instrukci STRI2INT bez runtime kontroly typu a hranic. */
int generator_emit_stri2int(Generator *generator, const char *destination,
                            const char *string_symbol,
                            const char *index_symbol);

/** Vypise instrukci FLOAT2STR bez kontroly runtime typu. */
int generator_emit_float2str(Generator *generator, const char *destination,
                             const char *symbol);

/** Vypise instrukci INT2STR bez kontroly runtime typu. */
int generator_emit_int2str(Generator *generator, const char *destination,
                           const char *symbol);

/** Vypise instrukci TYPE bez kontroly runtime typu. */
int generator_emit_type(Generator *generator, const char *destination,
                        const char *symbol);

/** Vypise instrukci ISINT bez kontroly runtime typu. */
int generator_emit_isint(Generator *generator, const char *destination,
                         const char *symbol);

/** Vypise instrukci SETCHAR bez kontroly runtime typu a hranic. */
int generator_emit_setchar(Generator *generator, const char *destination,
                           const char *index_symbol,
                           const char *replacement_symbol);

/** Vypise kompletni rutinu vestavene funkce strLength. */
int generator_emit_builtin_strlen(Generator *generator);

/** Vypise kompletni rutinu vestavene funkce toInt. */
int generator_emit_builtin_toint(Generator *generator);

/** Vypise kompletni rutinu vestavene funkce chr. */
int generator_emit_builtin_chr(Generator *generator);

/** Vypise kompletni rutinu vestavene funkce readInt. */
int generator_emit_builtin_readint(Generator *generator);

/** Vypise kompletni rutinu vestavene funkce readDouble. */
int generator_emit_builtin_readdouble(Generator *generator);

/** Vypise kompletni rutinu vestavene funkce ord. */
int generator_emit_builtin_ord(Generator *generator);

/** Vypise kompletni rutinu vestavene funkce subStr. */
int generator_emit_builtin_substr(Generator *generator);

/** Vypise kompletni rutinu vestavene funkce readLine. */
int generator_emit_builtin_readline(Generator *generator);

/** Vypise instrukci WRITE pro retezec v nativnim C zapisu. */
int generator_emit_write_string(Generator *generator, const char *value,
                                size_t length);

/** Vypise instrukci EXIT pro cely ciselny symbol. */
int generator_emit_exit(Generator *generator, const char *symbol);

/** Vypise retezec jako operand typu string v syntaxi IFJcode26. */
int generator_emit_string_constant(Generator *generator, const char *value,
                                   size_t length);

/** Naformatuje celočíselnou konstantu jako operand int@... . */
int generator_format_int_literal(char *buffer, size_t buffer_size,
                                 long long value);

/** Naformatuje desetinnou konstantu jako operand float@... podle %a. */
int generator_format_float_literal(char *buffer, size_t buffer_size,
                                  double value);

/** Vypise instrukci ADD bez typove konverze operandu. */
int generator_emit_add(Generator *generator, const char *destination,
                       const char *left, const char *right);

/** Vypise instrukci SUB bez typove konverze operandu. */
int generator_emit_sub(Generator *generator, const char *destination,
                       const char *left, const char *right);

/** Vypise instrukci MUL bez typove konverze operandu. */
int generator_emit_mul(Generator *generator, const char *destination,
                       const char *left, const char *right);

/** Vypise instrukci IDIV bez typove konverze operandu. */
int generator_emit_idiv(Generator *generator, const char *destination,
                        const char *left, const char *right);

/** Vypise instrukci DIV bez typove konverze operandu. */
int generator_emit_div(Generator *generator, const char *destination,
                       const char *left, const char *right);

/** Vypise instrukci INT2FLOAT bez automatickeho rozhodovani o typu. */
int generator_emit_int2float(Generator *generator, const char *destination,
                             const char *source);

/** Vypise instrukci LT bez typove konverze operandu. */
int generator_emit_lt(Generator *generator, const char *destination,
                      const char *left, const char *right);

/** Vypise instrukci GT bez typove konverze operandu. */
int generator_emit_gt(Generator *generator, const char *destination,
                      const char *left, const char *right);

/** Vypise instrukci EQ bez typove konverze operandu. */
int generator_emit_eq(Generator *generator, const char *destination,
                      const char *left, const char *right);

/** Vypise instrukci NOT s jednim vstupnim symbolem. */
int generator_emit_not(Generator *generator, const char *destination,
                       const char *source);

/** Vypise instrukci AND bez typove konverze operandu. */
int generator_emit_and(Generator *generator, const char *destination,
                       const char *left, const char *right);

/** Vypise instrukci OR bez typove konverze operandu. */
int generator_emit_or(Generator *generator, const char *destination,
                      const char *left, const char *right);

/** Vypise LABEL s primym nazvem navesti, bez dynamickeho cile. */
int generator_emit_label(Generator *generator, const char *label);

/** Vypise JUMP s primym nazvem navesti, bez dynamickeho cile. */
int generator_emit_jump(Generator *generator, const char *label);

/** Vypise JUMPIFEQ s primym nazvem navesti a dvema symboly. */
int generator_emit_jumpifeq(Generator *generator, const char *label,
                            const char *left, const char *right);

/** Vypise JUMPIFNEQ s primym nazvem navesti a dvema symboly. */
int generator_emit_jumpifneq(Generator *generator, const char *label,
                             const char *left, const char *right);

/** Zahaji if/else; typ promenne podminky kontroluje semanticka analyza. */
int generator_emit_if_begin(Generator *generator, const char *condition,
                            char *else_label, size_t else_label_size,
                            char *end_label, size_t end_label_size);

/** Ukonci hlavni vetev if a zahaji vetev else. */
int generator_emit_if_else(Generator *generator, const char *else_label,
                           const char *end_label);

/** Vypise konec cele konstrukce if/else. */
int generator_emit_if_end(Generator *generator, const char *end_label);

/** Zahaji while, vytvori navesti a vypise navesti zacatku cyklu. */
int generator_emit_while_begin(Generator *generator, char *start_label,
                               size_t start_label_size, char *end_label,
                               size_t end_label_size);

/** Vypise test while; podminku je treba predtim aktualizovat v cyklu. */
int generator_emit_while_condition(Generator *generator,
                                   const char *condition,
                                   const char *end_label);

/** Vypise skok na zacatek while a navesti jeho konce. */
int generator_emit_while_end(Generator *generator, const char *start_label,
                             const char *end_label);

/** Vypise instrukci CREATEFRAME bez operandu. */
int generator_emit_createframe(Generator *generator);

/** Vypise instrukci PUSHFRAME bez operandu. */
int generator_emit_pushframe(Generator *generator);

/** Vypise instrukci POPFRAME bez operandu. */
int generator_emit_popframe(Generator *generator);

/** Vypise CALL na primy nazev navesti; dynamicky cil zatim nepodporuje. */
int generator_emit_call(Generator *generator, const char *label);

/** Vypise instrukci RETURN bez operandu. */
int generator_emit_return(Generator *generator);

/** Vypise PUSHS pro platny symbol. */
int generator_emit_pushs(Generator *generator, const char *symbol);

/** Vypise POPS pro platnou promennou. */
int generator_emit_pops(Generator *generator, const char *destination);

/** Vygeneruje nove jmeno lokalniho docasneho identifikatoru. */
int generator_make_temporary(Generator *generator, char *buffer,
                             size_t buffer_size);

/** Vygeneruje nove jmeno navesti. */
int generator_make_label(Generator *generator, char *buffer,
                         size_t buffer_size);

#endif
