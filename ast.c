/*
 * IFJ26 – abstraktný syntaktický strom
 * Autor: Andrej Blabút (xblahua00)
 */

/*
 * Využitie AI: OpenAI Codex som využil na konzultáciu a kontrolu
 * riešenia AST, podporu pri priebežnom testovaní a návrhy
 * možných riešení vo forme pseudokódu.
 */
#include "ast.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

AstNode *ast_create(AstKind kind, size_t line, size_t column)
{
    AstNode *node = malloc(sizeof *node);
    if (node == NULL) {
        return NULL;
    }

    node->kind = kind;
    node->line = line;
    node->column = column;

    switch (kind) {
    case AST_PROGRAM:
        node->as.program.functions = NULL;
        node->as.program.count = 0;
        break;
    case AST_FUNCTION:
        node->as.function.name = NULL;
        node->as.function.params = NULL;
        node->as.function.param_count = 0;
        node->as.function.is_main = false;
        node->as.function.has_explicit_return_type = false;
        node->as.function.return_type = TYPE_UNKNOWN;
        node->as.function.body = NULL;
        break;
    case AST_BLOCK:
        node->as.block.statements = NULL;
        node->as.block.count = 0;
        break;
    case AST_CALL:
        node->as.call.name = NULL;
        node->as.call.arguments = NULL;
        node->as.call.count = 0;
        break;
    case AST_STRING:
        node->as.string_literal.data = NULL;
        node->as.string_literal.length = 0;
        break;
    case AST_INT:
        node->as.int_literal = 0;
        break;
    case AST_DOUBLE:
        node->as.double_literal = 0.0;
        break;
    case AST_UNIT:
        break;
    case AST_IDENTIFIER:
        node->as.identifier = NULL;
        break;
    case AST_UNARY:
        node->as.unary.op = AST_OP_UNSET;
        node->as.unary.operand = NULL;
        break;
    case AST_BINARY:
        node->as.binary.op = AST_OP_UNSET;
        node->as.binary.left = NULL;
        node->as.binary.right = NULL;
        break;
    case AST_VAR_DECL:
        node->as.var_decl.name = NULL;
        node->as.var_decl.declared_type = TYPE_UNKNOWN;
        node->as.var_decl.is_mutable = false;
        node->as.var_decl.initializer = NULL;
        break;
    case AST_ASSIGNMENT:
        node->as.assignment.name = NULL;
        node->as.assignment.value = NULL;
        break;
    case AST_IF:
        node->as.if_stmt.condition = NULL;
        node->as.if_stmt.then_block = NULL;
        node->as.if_stmt.else_block = NULL;
        break;
    case AST_WHILE:
        node->as.while_stmt.condition = NULL;
        node->as.while_stmt.body = NULL;
        break;
    case AST_RETURN:
        node->as.return_stmt.value = NULL;
        break;
    default:
        free(node);
        return NULL;
    }

    return node;
}

/* Skopíruje daný počet bajtov a pridá ukončovaciu nulu. */
static char *ast_copy_text(const char *data, size_t length)
{
    if (data == NULL || length == SIZE_MAX) {
        return NULL;
    }

    char *copy = malloc(length + 1);
    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, data, length);
    copy[length] = '\0';
    return copy;
}

bool ast_set_name(AstNode *node, const char *name)
{
    if (node == NULL || name == NULL) {
        return false;
    }

    char **stored_name;

    switch (node->kind) {
    case AST_FUNCTION:
        stored_name = &node->as.function.name;
        break;
    case AST_CALL:
        stored_name = &node->as.call.name;
        break;
    case AST_IDENTIFIER:
        stored_name = &node->as.identifier;
        break;
    case AST_VAR_DECL:
        stored_name = &node->as.var_decl.name;
        break;
    case AST_ASSIGNMENT:
        stored_name = &node->as.assignment.name;
        break;
    default:
        return false;
    }

    char *copy = ast_copy_text(name, strlen(name));
    if (copy == NULL) {
        return false;
    }

    free(*stored_name);
    *stored_name = copy;
    return true;
}

bool ast_add_parameter(AstNode *function, const char *name, DataType type)
{
    if (function == NULL || function->kind != AST_FUNCTION || name == NULL) {
        return false;
    }

    size_t count = function->as.function.param_count;
    if (count >= SIZE_MAX / sizeof(FunctionParam)) {
        return false;
    }

    char *name_copy = ast_copy_text(name, strlen(name));
    if (name_copy == NULL) {
        return false;
    }

    FunctionParam *params =
        realloc(function->as.function.params, (count + 1) * sizeof *params);
    if (params == NULL) {
        free(name_copy);
        return false;
    }

    params[count] = (FunctionParam){.name = name_copy, .type = type};
    function->as.function.params = params;
    function->as.function.param_count = count + 1;
    return true;
}

AstNode *ast_create_string(const char *data, size_t length, size_t line,
                           size_t column)
{
    AstNode *node = ast_create(AST_STRING, line, column);
    if (node == NULL) {
        return NULL;
    }

    node->as.string_literal.data = ast_copy_text(data, length);
    if (node->as.string_literal.data == NULL) {
        ast_destroy(node);
        return NULL;
    }

    node->as.string_literal.length = length;
    return node;
}

bool ast_append(AstNode *parent, AstNode *child)
{
    if (parent == NULL || child == NULL || parent == child) {
        return false;
    }

    AstNode ***items;
    size_t *count;

    switch (parent->kind) {
    case AST_PROGRAM:
        items = &parent->as.program.functions;
        count = &parent->as.program.count;
        break;
    case AST_BLOCK:
        items = &parent->as.block.statements;
        count = &parent->as.block.count;
        break;
    case AST_CALL:
        items = &parent->as.call.arguments;
        count = &parent->as.call.count;
        break;
    default:
        return false;
    }

    if (*count >= SIZE_MAX / sizeof **items) {
        return false;
    }

    AstNode **resized = realloc(*items, (*count + 1) * sizeof *resized);
    if (resized == NULL) {
        return false;
    }

    resized[*count] = child;
    *items = resized;
    ++(*count);
    return true;
}

/* Uvoľní uzly uložené v poli aj samotné pole. */
static void ast_destroy_list(AstNode **nodes, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        ast_destroy(nodes[i]);
    }

    free(nodes);
}

void ast_destroy(AstNode *node)
{
    if (node == NULL) {
        return;
    }

    switch (node->kind) {
    case AST_PROGRAM:
        ast_destroy_list(node->as.program.functions, node->as.program.count);
        break;
    case AST_FUNCTION:
        free(node->as.function.name);
        for (size_t i = 0; i < node->as.function.param_count; ++i) {
            free(node->as.function.params[i].name);
        }
        free(node->as.function.params);
        ast_destroy(node->as.function.body);
        break;
    case AST_BLOCK:
        ast_destroy_list(node->as.block.statements, node->as.block.count);
        break;
    case AST_CALL:
        free(node->as.call.name);
        ast_destroy_list(node->as.call.arguments, node->as.call.count);
        break;
    case AST_STRING:
        free(node->as.string_literal.data);
        break;
    case AST_IDENTIFIER:
        free(node->as.identifier);
        break;
    case AST_UNARY:
        ast_destroy(node->as.unary.operand);
        break;
    case AST_BINARY:
        ast_destroy(node->as.binary.left);
        ast_destroy(node->as.binary.right);
        break;
    case AST_VAR_DECL:
        free(node->as.var_decl.name);
        ast_destroy(node->as.var_decl.initializer);
        break;
    case AST_ASSIGNMENT:
        free(node->as.assignment.name);
        ast_destroy(node->as.assignment.value);
        break;
    case AST_IF:
        ast_destroy(node->as.if_stmt.condition);
        ast_destroy(node->as.if_stmt.then_block);
        ast_destroy(node->as.if_stmt.else_block);
        break;
    case AST_WHILE:
        ast_destroy(node->as.while_stmt.condition);
        ast_destroy(node->as.while_stmt.body);
        break;
    case AST_RETURN:
        ast_destroy(node->as.return_stmt.value);
        break;
    case AST_INT:
    case AST_DOUBLE:
    case AST_UNIT:
        break;
    }

    free(node);
}
