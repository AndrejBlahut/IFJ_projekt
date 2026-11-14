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

/** Vypise instrukci WRITE pro retezec v nativnim C zapisu. */
int generator_emit_write_string(Generator *generator, const char *value,
                                size_t length);

/** Vypise instrukci EXIT pro cely ciselny symbol. */
int generator_emit_exit(Generator *generator, const char *symbol);

/** Vypise retezec jako operand typu string v syntaxi IFJcode26. */
int generator_emit_string_constant(Generator *generator, const char *value,
                                   size_t length);

/** Vygeneruje nove jmeno lokalniho docasneho identifikatoru. */
int generator_make_temporary(Generator *generator, char *buffer,
                             size_t buffer_size);

/** Vygeneruje nove jmeno navesti. */
int generator_make_label(Generator *generator, char *buffer,
                         size_t buffer_size);

#endif
