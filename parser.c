/*
 * IFJ26 – syntaktický analyzátor
 * Autor: Andrej Blabút (xblahua00)
 */

/*
 * Využitie AI: OpenAI Codex som využil na konzultáciu a kontrolu
 * riešenia parsera, podporu pri priebežnom testovaní a návrhy
 * možných riešení vo forme pseudokódu.
 */
#include "parser.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    ParserNextToken next_token;
    void *context;
    Token current;
    Token lookahead;
    bool has_lookahead;
    ParserResult result;
    size_t error_line;
} Parser;

/* Prevedie číslo riadka tokenu na formát používaný v AST a diagnostike. */
static size_t token_line(const Token *token)
{
    return token->line > 0 ? (size_t)token->line : 0;
}

/* Vyžiada token zo zdroja a spracuje jeho prípadnú chybu. */
static bool parser_fetch(Parser *parser, Token *out_token)
{
    Token next = {0};
    int result = parser->next_token(parser->context, &next);

    if (result != PARSER_OK) {
        parser->result = result == PARSER_LEXICAL_ERROR
                             ? PARSER_LEXICAL_ERROR
                             : PARSER_INTERNAL_ERROR;
        parser->error_line = token_line(&next);
        return false;
    }

    *out_token = next;
    return true;
}

/* Pozrie sa na nasledujúci token bez spotrebovania aktuálneho. */
static bool parser_peek_type(Parser *parser, TokenType *out_type)
{
    if (!parser->has_lookahead) {
        if (!parser_fetch(parser, &parser->lookahead)) {
            return false;
        }
        parser->has_lookahead = true;
    }

    *out_type = parser->lookahead.type;
    return true;
}

/* Posunie sa na ďalší token. Ak už bol načítaný, použije ho. */
static bool parser_advance(Parser *parser)
{
    Token next;

    if (parser->has_lookahead) {
        next = parser->lookahead;
        parser->lookahead = (Token){0};
        parser->has_lookahead = false;
    } else if (!parser_fetch(parser, &next)) {
        return false;
    }

    token_free(&parser->current);
    parser->current = next;
    return true;
}

/* Preskočí za sebou idúce konce logických riadkov. */
static bool parser_skip_eol(Parser *parser)
{
    while (parser->current.type == TOKEN_EOL) {
        if (!parser_advance(parser)) {
            return false;
        }
    }
    return true;
}

/* Spotrebuje aktuálny token, ak má očakávaný typ. */
static bool parser_take(Parser *parser, TokenType type)
{
    return parser->current.type == type && parser_advance(parser);
}

/* Overí povinný prolog a ponechá aktuálny koniec riadka alebo vstupu. */
static bool parser_read_prolog(Parser *parser)
{
    if (!parser_take(parser, KW_IMPORT)) {
        return false;
    }

    if (parser->current.type != TOKEN_ID ||
        parser->current.value.str_val == NULL ||
        strcmp(parser->current.value.str_val, "ifj26") != 0) {
        return false;
    }

    if (!parser_advance(parser) || !parser_take(parser, TOKEN_DOT_STAR)) {
        return false;
    }

    return parser->current.type == TOKEN_EOL ||
           parser->current.type == TOKEN_EOF;
}

/* Zaznamená internú chybu pri práci s pamäťou a vráti false. */
static bool parser_memory_error(Parser *parser)
{
    parser->result = PARSER_INTERNAL_ERROR;
    parser->error_line = token_line(&parser->current);
    return false;
}

/* Pripojí potomka alebo ho pri zlyhaní uvoľní a zaznamená internú chybu. */
static bool parser_attach(Parser *parser, AstNode *parent, AstNode *child)
{
    if (child == NULL || !ast_append(parent, child)) {
        ast_destroy(child);
        return parser_memory_error(parser);
    }
    return true;
}

/* Skopíruje meno z identifikátora do uzla a spotrebuje token. */
static bool parser_take_name(Parser *parser, AstNode *node)
{
    if (parser->current.type != TOKEN_ID ||
        parser->current.value.str_val == NULL) {
        return false;
    }
    if (!ast_set_name(node, parser->current.value.str_val)) {
        return parser_memory_error(parser);
    }
    return parser_advance(parser);
}

/* Načíta jeden term. Vytvorený uzol vlastní volajúci aj pri chybe. */
static bool parser_read_term(Parser *parser, AstNode **out_term)
{
    size_t line = token_line(&parser->current);
    AstNode *term;

    switch (parser->current.type) {
    case TOKEN_ID:
        term = ast_create(AST_IDENTIFIER, line, 0);
        if (term == NULL) {
            return parser_memory_error(parser);
        }
        *out_term = term;
        return parser_take_name(parser, term);

    case TOKEN_INT_LIT:
        term = ast_create(AST_INT, line, 0);
        if (term != NULL) {
            term->as.int_literal = parser->current.value.int_val;
        }
        break;

    case TOKEN_DOUBLE_LIT:
        term = ast_create(AST_DOUBLE, line, 0);
        if (term != NULL) {
            term->as.double_literal = parser->current.value.double_val;
        }
        break;

    case TOKEN_STRING_LIT: {
        const char *text = parser->current.value.str_val;
        if (text == NULL) {
            return false;
        }

        term = ast_create_string(text, strlen(text), line, 0);
        break;
    }

    case TOKEN_LPAREN:
        /* Literál Unit je zapísaný ako (). */
        if (!parser_advance(parser) || parser->current.type != TOKEN_RPAREN) {
            return false;
        }
        term = ast_create(AST_UNIT, line, 0);
        break;

    default:
        return false;
    }

    if (term == NULL) {
        return parser_memory_error(parser);
    }
    *out_term = term;
    return parser_advance(parser);
}

/* Doplní argumenty vrátane spracovania oboch okolitých zátvoriek. */
static bool parser_read_call_arguments(Parser *parser, AstNode *call)
{
    if (!parser_take(parser, TOKEN_LPAREN)) {
        return false;
    }

    if (parser->current.type == TOKEN_RPAREN) {
        return parser_advance(parser);
    }

    for (;;) {
        AstNode *argument = NULL;
        if (!parser_read_term(parser, &argument)) {
            ast_destroy(argument);
            return false;
        }
        if (!parser_attach(parser, call, argument)) {
            return false;
        }

        if (parser->current.type != TOKEN_COMMA) {
            return parser_take(parser, TOKEN_RPAREN);
        }

        size_t comma_line = token_line(&parser->current);
        if (!parser_advance(parser)) {
            return false;
        }

        if (parser->current.type == TOKEN_RPAREN) {
            return comma_line != 0 &&
                   token_line(&parser->current) > comma_line &&
                   parser_advance(parser);
        }
    }
}

typedef enum {
    PREC_END,
    PREC_EQUALITY,
    PREC_RELATIONAL,
    PREC_ADDITIVE,
    PREC_MULTIPLICATIVE,
    PREC_PREFIX,
    PREC_OPEN,
    PREC_CLOSE,
    PREC_COUNT
} PrecedenceClass;

typedef struct {
    PrecedenceClass kind;
    AstOperator op;
    size_t line;
    AstNode *left;
} ExpressionFrame;

typedef struct {
    ExpressionFrame *frames;
    size_t count;
    size_t capacity;
} ExpressionStack;

/*
 * Riadok je vrchol zásobníka, stĺpec je vstup.
 * < posunie operátor, > zloží uzol, = uzavrie zátvorku,
 * A ukončí výraz. Prázdna bunka znamená syntaktickú chybu.
 */
static const char precedence_table[PREC_COUNT][PREC_COUNT] = {
    /* Poradie stĺpcov je koniec, ==/!=, < <= > >=, + -, * /, -u, (, ). */
    [PREC_END] = { 'A', '<', '<', '<', '<', '<', '<', 0 },
    [PREC_EQUALITY] = { '>', 0, 0, '<', '<', '<', '<', '>' },
    [PREC_RELATIONAL] = { '>', 0, 0, '<', '<', '<', '<', '>' },
    [PREC_ADDITIVE] = { '>', '>', '>', '>', '<', '<', '<', '>' },
    [PREC_MULTIPLICATIVE] = { '>', '>', '>', '>', '>', '<', '<', '>' },
    [PREC_PREFIX] = { '>', '>', '>', '>', '>', '<', '<', '>' },
    [PREC_OPEN] = { 0, '<', '<', '<', '<', '<', '<', '=' },
};

/* Uloží rámec na zásobník a podľa potreby zväčší jeho kapacitu. */
static bool expression_push(Parser *parser, ExpressionStack *stack,
                            ExpressionFrame frame)
{
    if (stack->count == stack->capacity) {
        size_t max = SIZE_MAX / sizeof *stack->frames;
        if (stack->capacity == max) {
            return parser_memory_error(parser);
        }

        size_t capacity = stack->capacity;
        if (capacity == 0) {
            capacity = max < 8 ? max : 8;
        } else {
            capacity = capacity > max / 2 ? max : capacity * 2;
        }
        ExpressionFrame *frames =
            realloc(stack->frames, capacity * sizeof *frames);
        if (frames == NULL) {
            return parser_memory_error(parser);
        }

        stack->frames = frames;
        stack->capacity = capacity;
    }

    stack->frames[stack->count++] = frame;
    return true;
}

/* Trieda PREC_END zastupuje dno prázdneho zásobníka. */
static PrecedenceClass expression_top(const ExpressionStack *stack)
{
    return stack->count == 0 ? PREC_END : stack->frames[stack->count - 1].kind;
}

/* Priradí vstupnému operátoru triedu a operáciu pre AST. */
static bool expression_infix(const Token *token, ExpressionFrame *out)
{
    static const ExpressionFrame operators[] = {
        [TOKEN_PLUS] = {PREC_ADDITIVE, AST_OP_ADD, 0, NULL},
        [TOKEN_MINUS] = {PREC_ADDITIVE, AST_OP_SUBTRACT, 0, NULL},
        [TOKEN_MUL] = {PREC_MULTIPLICATIVE, AST_OP_MULTIPLY, 0, NULL},
        [TOKEN_DIV] = {PREC_MULTIPLICATIVE, AST_OP_DIVIDE, 0, NULL},
        [TOKEN_EQ] = {PREC_EQUALITY, AST_OP_EQUAL, 0, NULL},
        [TOKEN_NEQ] = {PREC_EQUALITY, AST_OP_NOT_EQUAL, 0, NULL},
        [TOKEN_LT] = {PREC_RELATIONAL, AST_OP_LESS, 0, NULL},
        [TOKEN_LE] = {PREC_RELATIONAL, AST_OP_LESS_EQUAL, 0, NULL},
        [TOKEN_GT] = {PREC_RELATIONAL, AST_OP_GREATER, 0, NULL},
        [TOKEN_GE] = {PREC_RELATIONAL, AST_OP_GREATER_EQUAL, 0, NULL},
    };

    switch (token->type) {
    case TOKEN_EOF:
    case TOKEN_EOL:
    case TOKEN_DEDENT:
    case TOKEN_SEMICOLON:
    case KW_THEN:
    case KW_DO:
        *out = (ExpressionFrame){.kind = PREC_END};
        return true;
    case TOKEN_RPAREN:
        *out = (ExpressionFrame){.kind = PREC_CLOSE};
        return true;
    default:
        break;
    }

    size_t index = (size_t)token->type;
    if (index >= sizeof operators / sizeof *operators ||
        operators[index].kind == PREC_END) {
        return false;
    }

    *out = operators[index];
    out->line = token_line(token);
    return true;
}

/* Načíta operand alebo uloží prefix či otváraciu zátvorku na zásobník. */
static bool expression_read_operand(Parser *parser, ExpressionStack *stack,
                                    AstNode **value)
{
    ExpressionFrame frame = {.line = token_line(&parser->current)};

    if (parser->current.type == TOKEN_MINUS) {
        frame.kind = PREC_PREFIX;
        frame.op = AST_OP_NEGATE;
    } else if (parser->current.type == TOKEN_LPAREN) {
        TokenType next;
        if (!parser_peek_type(parser, &next)) {
            return false;
        }
        if (next == TOKEN_RPAREN) {
            return parser_read_term(parser, value);
        }
        frame.kind = PREC_OPEN;
    } else {
        return parser_read_term(parser, value);
    }

    return precedence_table[expression_top(stack)][frame.kind] == '<' &&
           expression_push(parser, stack, frame) &&
           parser_advance(parser);
}

/* Zloží operátor a jeho operand alebo operandy do jedného uzla. */
static bool expression_reduce(Parser *parser, ExpressionStack *stack,
                              AstNode **value)
{
    ExpressionFrame frame = stack->frames[stack->count - 1];
    bool unary = frame.kind == PREC_PREFIX;
    AstNode *node = ast_create(unary ? AST_UNARY : AST_BINARY, frame.line, 0);
    if (node == NULL) {
        return parser_memory_error(parser);
    }

    if (unary) {
        node->as.unary.op = frame.op;
        node->as.unary.operand = *value;
    } else {
        node->as.binary.op = frame.op;
        node->as.binary.left = frame.left;
        node->as.binary.right = *value;
    }

    --stack->count;
    *value = node;
    return true;
}

/* Načíta výraz a ponechá ukončovací token nadradenému pravidlu. */
static bool parser_read_expression(Parser *parser, AstNode **out_expression)
{
    ExpressionStack stack = {0};
    AstNode *value = NULL;
    bool ok = false;

    for (;;) {
        if (value == NULL) {
            if (!expression_read_operand(parser, &stack, &value)) {
                break;
            }
            continue;
        }

        ExpressionFrame input;
        if (!expression_infix(&parser->current, &input)) {
            break;
        }

        switch (precedence_table[expression_top(&stack)][input.kind]) {
        case '<':
            input.left = value;
            if (!expression_push(parser, &stack, input)) {
                goto cleanup;
            }
            value = NULL;
            if (!parser_advance(parser)) {
                goto cleanup;
            }
            break;
        case '>':
            if (!expression_reduce(parser, &stack, &value)) {
                goto cleanup;
            }
            break;
        case '=':
            --stack.count;
            if (!parser_advance(parser)) {
                goto cleanup;
            }
            break;
        case 'A':
            *out_expression = value;
            value = NULL;
            ok = true;
            goto cleanup;
        default:
            goto cleanup;
        }
    }

cleanup:
    ast_destroy(value);
    for (size_t i = 0; i < stack.count; ++i) {
        ast_destroy(stack.frames[i].left);
    }
    free(stack.frames);
    return ok;
}

/* Načíta výraz alebo samostatné volanie funkcie. */
static bool parser_read_value(Parser *parser, AstNode **out_value)
{
    if (parser->current.type == TOKEN_ID) {
        TokenType next_type;
        if (!parser_peek_type(parser, &next_type)) {
            return false;
        }

        if (next_type == TOKEN_LPAREN) {
            AstNode *call = ast_create(AST_CALL, token_line(&parser->current), 0);
            if (call == NULL) {
                return parser_memory_error(parser);
            }

            *out_value = call;
            return parser_take_name(parser, call) &&
                   parser_read_call_arguments(parser, call);
        }
    }

    return parser_read_expression(parser, out_value);
}

/* Prečíta typ zapísaný v hlavičke funkcie. */
static bool parser_read_type(Parser *parser, DataType *type)
{
    switch (parser->current.type) {
    case KW_INT:
        *type = TYPE_INT;
        break;
    case KW_DOUBLE:
        *type = TYPE_DOUBLE;
        break;
    case KW_STRING:
        *type = TYPE_STRING;
        break;
    case KW_UNIT:
        *type = TYPE_UNIT;
        break;
    default:
        return false;
    }

    return parser_advance(parser);
}

/* Načíta jeden parameter a uloží jeho meno a typ do AST. */
static bool parser_read_parameter(Parser *parser, AstNode *function)
{
    if (parser->current.type != TOKEN_ID ||
        parser->current.value.str_val == NULL) {
        return false;
    }

    /* Lokálny token prevezme text mena počas čítania typu. */
    Token name = parser->current;
    parser->current.value.str_val = NULL;

    DataType type = TYPE_UNKNOWN;
    bool ok = parser_advance(parser) &&
              parser_take(parser, TOKEN_COLON) &&
              parser_read_type(parser, &type);

    if (ok && !ast_add_parameter(function, name.value.str_val, type)) {
        ok = parser_memory_error(parser);
    }

    token_free(&name);
    return ok;
}

/* Načíta zoznam parametrov vrátane oboch zátvoriek. */
static bool parser_read_parameters(Parser *parser, AstNode *function)
{
    if (!parser_take(parser, TOKEN_LPAREN)) {
        return false;
    }

    if (parser->current.type == TOKEN_RPAREN) {
        return parser_advance(parser);
    }

    for (;;) {
        if (!parser_read_parameter(parser, function)) {
            return false;
        }

        if (parser->current.type != TOKEN_COMMA) {
            return parser_take(parser, TOKEN_RPAREN);
        }

        size_t comma_line = token_line(&parser->current);
        if (!parser_advance(parser)) {
            return false;
        }

        if (parser->current.type == TOKEN_RPAREN) {
            /* Koncová čiarka musí byť na skoršom riadku než zátvorka. */
            return comma_line != 0 &&
                   token_line(&parser->current) > comma_line &&
                   parser_advance(parser);
        }
    }
}

/* Načíta deklaráciu s výrazom alebo volaním ako počiatočnou hodnotou. */
static bool parser_read_declaration(Parser *parser, AstNode *block)
{
    bool is_mutable = parser->current.type == KW_VAR;
    AstNode *decl = ast_create(AST_VAR_DECL, token_line(&parser->current), 0);

    if (!parser_attach(parser, block, decl)) {
        return false;
    }
    decl->as.var_decl.is_mutable = is_mutable;

    if (!parser_advance(parser) || !parser_take_name(parser, decl)) {
        return false;
    }

    if (parser->current.type == TOKEN_COLON) {
        if (!parser_advance(parser) ||
            !parser_read_type(parser, &decl->as.var_decl.declared_type)) {
            return false;
        }
    }

    return parser_take(parser, TOKEN_ASSIGN) &&
           parser_read_value(parser, &decl->as.var_decl.initializer);
}

/* Príkazy if a while používajú ten istý analyzátor blokov ako funkcie. */
static bool parser_read_block(Parser *parser, AstNode **out_block);

/* Uloží cieľ priradenia a výraz alebo volanie napravo od znaku =. */
static bool parser_read_assignment(Parser *parser, AstNode *block)
{
    AstNode *assignment =
        ast_create(AST_ASSIGNMENT, token_line(&parser->current), 0);

    return parser_attach(parser, block, assignment) &&
           parser_take_name(parser, assignment) &&
           parser_take(parser, TOKEN_ASSIGN) &&
           parser_read_value(parser, &assignment->as.assignment.value);
}

/* Uloží podmienku a oba povinné odsadené bloky príkazu if. */
static bool parser_read_if(Parser *parser, AstNode *block)
{
    AstNode *node = ast_create(AST_IF, token_line(&parser->current), 0);

    return parser_attach(parser, block, node) &&
           parser_take(parser, KW_IF) &&
           parser_read_expression(parser, &node->as.if_stmt.condition) &&
           parser_take(parser, KW_THEN) &&
           parser_read_block(parser, &node->as.if_stmt.then_block) &&
           parser_skip_eol(parser) &&
           parser_take(parser, KW_ELSE) &&
           parser_read_block(parser, &node->as.if_stmt.else_block);
}

/* Uloží podmienku a odsadené telo cyklu while. */
static bool parser_read_while(Parser *parser, AstNode *block)
{
    AstNode *node = ast_create(AST_WHILE, token_line(&parser->current), 0);

    return parser_attach(parser, block, node) &&
           parser_take(parser, KW_WHILE) &&
           parser_read_expression(parser, &node->as.while_stmt.condition) &&
           parser_take(parser, KW_DO) &&
           parser_read_block(parser, &node->as.while_stmt.body);
}

/* Uloží return s voliteľnou hodnotou. */
static bool parser_read_return(Parser *parser, AstNode *block)
{
    AstNode *node = ast_create(AST_RETURN, token_line(&parser->current), 0);
    if (!parser_attach(parser, block, node) || !parser_take(parser, KW_RETURN)) {
        return false;
    }

    switch (parser->current.type) {
    case TOKEN_EOL:
    case TOKEN_SEMICOLON:
    case TOKEN_DEDENT:
    case TOKEN_EOF:
        return true;
    default:
        return parser_read_value(parser, &node->as.return_stmt.value);
    }
}

/* Rozlíši príkaz, samostatný výraz alebo volanie a pripojí uzol k bloku. */
static bool parser_read_statement(Parser *parser, AstNode *block)
{
    switch (parser->current.type) {
    case KW_VAL:
    case KW_VAR:
        return parser_read_declaration(parser, block);
    case KW_IF:
        return parser_read_if(parser, block);
    case KW_WHILE:
        return parser_read_while(parser, block);
    case KW_RETURN:
        return parser_read_return(parser, block);
    case TOKEN_ID: {
        TokenType next_type;
        if (!parser_peek_type(parser, &next_type)) {
            return false;
        }
        if (next_type == TOKEN_ASSIGN) {
            return parser_read_assignment(parser, block);
        }
        break;
    }
    default:
        break;
    }

    AstNode *statement = NULL;
    if (!parser_read_value(parser, &statement)) {
        ast_destroy(statement);
        return false;
    }

    return parser_attach(parser, block, statement);
}

/* Načíta neprázdny blok. Pripojený uzol od tejto chvíle vlastní rodič. */
static bool parser_read_block(Parser *parser, AstNode **out_block)
{
    if (!parser_take(parser, TOKEN_EOL) ||
        !parser_skip_eol(parser) ||
        !parser_take(parser, TOKEN_INDENT)) {
        return false;
    }

    AstNode *block = ast_create(AST_BLOCK, token_line(&parser->current), 0);
    if (block == NULL) {
        return parser_memory_error(parser);
    }
    *out_block = block;

    bool starts_line = true;
    for (;;) {
        TokenType start = parser->current.type;

        /* Logický riadok sa nesmie začínať operátorom. */
        if ((starts_line && start == TOKEN_MINUS) ||
            !parser_read_statement(parser, block)) {
            return false;
        }

        if (start == KW_IF || start == KW_WHILE ||
            parser->current.type == TOKEN_EOL) {
            /* Vnorený blok už spotreboval svoj DEDENT. */
            if (!parser_skip_eol(parser)) {
                return false;
            }
            starts_line = true;
        } else if (parser->current.type == TOKEN_SEMICOLON) {
            if (!parser_advance(parser)) {
                return false;
            }
            starts_line = false;
            continue;
        } else if (parser->current.type != TOKEN_DEDENT) {
            return false;
        }

        if (parser->current.type == TOKEN_DEDENT) {
            return parser_advance(parser);
        }
    }
}

/* Načíta hlavičku a jednoriadkové alebo odsadené telo funkcie. */
static bool parser_read_function(Parser *parser, AstNode *program)
{
    size_t line = token_line(&parser->current);
    bool is_main = parser->current.type == TOKEN_AT_MAIN;

    if (is_main && (!parser_advance(parser) || !parser_skip_eol(parser))) {
        return false;
    }

    if (!parser_take(parser, KW_DEF)) {
        return false;
    }

    AstNode *function = ast_create(AST_FUNCTION, line, 0);
    if (!parser_attach(parser, program, function) ||
        !parser_take_name(parser, function) ||
        !parser_read_parameters(parser, function)) {
        return false;
    }

    function->as.function.is_main = is_main;

    if (parser->current.type == TOKEN_COLON) {
        if (!parser_advance(parser) ||
            !parser_read_type(parser, &function->as.function.return_type)) {
            return false;
        }
        function->as.function.has_explicit_return_type = true;
    }

    if (!parser_take(parser, TOKEN_ASSIGN)) {
        return false;
    }

    if (parser->current.type == TOKEN_EOL) {
        return parser_read_block(parser, &function->as.function.body);
    }

    return parser_read_value(parser, &function->as.function.body) &&
           (parser->current.type == TOKEN_EOL ||
            parser->current.type == TOKEN_EOF);
}

/* Načíta funkcie najvyššej úrovne až po koniec vstupu. */
static bool parser_read_functions(Parser *parser, AstNode *program)
{
    while (parser->current.type != TOKEN_EOF) {
        if (!parser_read_function(parser, program) ||
            !parser_skip_eol(parser)) {
            return false;
        }
    }

    return true;
}

ParserResult parser_parse(ParserNextToken next_token, void *context,
                          AstNode **out_program, ParserError *out_error)
{
    if (out_error != NULL) {
        out_error->line = 0;
    }
    if (out_program == NULL) {
        return PARSER_INTERNAL_ERROR;
    }
    *out_program = NULL;

    if (next_token == NULL) {
        return PARSER_INTERNAL_ERROR;
    }

    Parser parser = {
        .next_token = next_token,
        .context = context,
    };
    AstNode *program = NULL;

    if (parser_advance(&parser) && parser_skip_eol(&parser)) {
        size_t line = token_line(&parser.current);

        if (parser_read_prolog(&parser) && parser_skip_eol(&parser)) {
            program = ast_create(AST_PROGRAM, line, 0);
            if (program == NULL) {
                parser_memory_error(&parser);
            } else if (parser_read_functions(&parser, program)) {
                *out_program = program;
                program = NULL;
            }
        }
    }

    if (*out_program == NULL && parser.result == PARSER_OK) {
        parser.result = PARSER_SYNTAX_ERROR;
        parser.error_line = token_line(&parser.current);
    }

    ast_destroy(program);
    token_free(&parser.current);
    token_free(&parser.lookahead);

    if (out_error != NULL) {
        out_error->line = parser.error_line;
    }
    return parser.result;
}
