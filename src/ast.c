#include "ast.h"
#include "variable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void add_statement(struct AstBlock* block, struct AstNode* statement) {
    if (block->statement_count == block->statement_capacity) {
        block->statement_capacity *= 2;
        if (block->statement_capacity == 0) {
            block->statement_capacity = 1;
        }
        block->statements = realloc(block->statements, block->statement_capacity * sizeof(struct AstNode));
    }
    block->statements[block->statement_count] = statement;
    block->statement_count++;
}

void add_parameter(struct FunctionNode* function_node, const char* name, enum VariableType type) {
    if (function_node->parameter_count == function_node->parameter_capacity) {
        function_node->parameter_capacity *= 2;
        if (function_node->parameter_capacity == 0) {
            function_node->parameter_capacity = 1;
        }
        function_node->parameters = realloc(function_node->parameters, function_node->parameter_capacity * sizeof(struct StackVariable));
    }
    function_node->parameters[function_node->parameter_count].name = name;
    function_node->parameters[function_node->parameter_count].type = type;
    function_node->parameter_count++;
}

void add_argument(struct FunctionCallNode* function_call_node, struct AstNode* argument) {
    if (function_call_node->argument_count == function_call_node->argument_capacity) {
        function_call_node->argument_capacity *= 2;
        if (function_call_node->argument_capacity == 0) {
            function_call_node->argument_capacity = 1;
        }
        function_call_node->arguments = realloc(function_call_node->arguments, function_call_node->argument_capacity * sizeof(struct AstNode));
    }
    function_call_node->arguments[function_call_node->argument_count] = argument;
    function_call_node->argument_count++;
}

struct AstNode* parse_primary() {
    struct Token* token = get_next_token();
    //printf("PRIMARY TOKEN: %s\n", debug_token_type_name(token->type));

    if (token->type == INT) {
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_INT;
        struct IntNode* int_node = malloc(sizeof(struct IntNode));
        int_node->value = *(int*)token->data;
        node->node = int_node;
        return node;
    } else if (token->type == IDENT) {
        if (peek_next_token()->type == LPAREN) {
            struct AstNode* node = malloc(sizeof(struct AstNode));
            node->type = EXPRESSION_FUNCTION_CALL;
            struct FunctionCallNode* function_call_node = malloc(sizeof(struct FunctionCallNode));
            memset(function_call_node, 0, sizeof(struct FunctionCallNode));

            function_call_node->name = token->data;

            expect_token(LPAREN);

            while (peek_next_token()->type != RPAREN) {
                struct AstNode* argument = get_expression(1);

                // TODO: add type checking for arguments and for the regurn value of get_expression and stuff idk
                add_argument(function_call_node, argument);
                if (peek_next_token()->type != RPAREN) {
                    expect_token(COMMA);
                }
            }

            expect_token(RPAREN);

            node->node = function_call_node;
            return node;
        }
        else {
            struct AstNode* node = malloc(sizeof(struct AstNode));
            node->type = EXPRESSION_VARIABLE;
            struct VariableNode* var_node = malloc(sizeof(struct VariableNode));
            var_node->name = token->data;
            node->node = var_node;
            return node;
        }
    } else if (token->type == LPAREN) {
        struct AstNode* expr = get_expression(1);

        expect_token(RPAREN);
        return expr;
    } else if (token->type == STRING) {
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_STRING;
        struct StringNode* string_node = malloc(sizeof(struct StringNode));
        char* name = (char*)malloc(32);
        snprintf(name, 32, "str_%d", get_token_index());
        string_node->name = name;
        add_global_variable(global_scope, name, token->data, STRING_VARIABLE);

        node->node = string_node;
        return node;
    } else {
        // Handle error
        fprintf(stderr, "Unexpected token in primary expression: %s\n", debug_token_type_name(token->type));
        exit(1);
    }
}
int get_precedence(enum TokenType type) {
    switch (type) {
    case PLUS:
    case MINUS:
        return 1;
    case ASTERISK:
    case SLASH:
        return 2;
    default:
        return 0;
    }
}


struct AstNode* get_expression(int min_precedence) {
    struct AstNode* left = parse_primary();
    while (1) {
        struct Token* token = peek_next_token();
        int precedence = get_precedence(token->type);

        if (precedence < min_precedence) {
            break;
        }
        //printf("%d", precedence);

        consume_next_token();

        struct AstNode* right = get_expression(precedence + 1);
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_BINARY;
        struct BinaryExpressionNode* binary_expression_node = malloc(sizeof(struct BinaryExpressionNode));
        binary_expression_node->binary_expression_type = token->type;
        binary_expression_node->left = left;
        binary_expression_node->right = right;
        node->node = binary_expression_node;

        left = node;
    }
    return left;
}

struct AstNode* get_statement() {
    struct AstNode* node = malloc(sizeof(struct AstNode));

    struct Token* token = get_next_token();
    if (token->type == LET) {
        node->type = STATEMENT_LET;

        struct AssignNode* let_node = malloc(sizeof(struct AssignNode));
        token = expect_token(IDENT);

        let_node->name = token->data;
        expect_token(ASSIGN);

        let_node->value = get_expression(1);
        node->node = let_node;

        expect_token(SEMICOLON);
    }
    else if (token->type == IDENT) {
        if (peek_next_token()->type == ASSIGN) {
            node->type = STATEMENT_ASSIGN;

            struct AssignNode* assign_node = malloc(sizeof(struct AssignNode));
            assign_node->name = token->data;

            expect_token(ASSIGN);

            assign_node->value = get_expression(1);
            node->node = assign_node;

            expect_token(SEMICOLON);
        }
        else if (peek_next_token()->type == LPAREN) {
            node->type = EXPRESSION_FUNCTION_CALL;

            struct FunctionCallNode* function_call_node = malloc(sizeof(struct FunctionCallNode));
            memset(function_call_node, 0, sizeof(struct FunctionCallNode));

            function_call_node->name = token->data;

            expect_token(LPAREN);

            while (peek_next_token()->type != RPAREN) {
                struct AstNode* argument = get_expression(1);

                // TODO: add type checking for arguments and for the regurn value of get_expression and stuff idk
                add_argument(function_call_node, argument);
                if (peek_next_token()->type != RPAREN) {
                    expect_token(COMMA);
                }
            }

            expect_token(RPAREN);

            node->node = function_call_node;
        }
        else {
            printf("Unknown next token %s\n", debug_token_type_name(peek_next_token()->type));
            exit(1);
        }
    }
    else if (token->type == IF) {
        node->type = STATEMENT_IF;
        expect_token(LPAREN);

        struct IfStatementNode* if_statement_node = malloc(sizeof(struct IfStatementNode));
        memset(if_statement_node, 0, sizeof(struct IfStatementNode));



        struct ConditionalNode* conditional_node = malloc(sizeof(struct ConditionalNode));
        conditional_node->left = get_expression(1);
        token = get_next_token();
        conditional_node->binary_expression_type = token->type;
        conditional_node->right = get_expression(1);
        expect_token(RPAREN);

        expect_token(LBRACE);

        struct AstNode* if_condition_node = (struct AstNode*) malloc(sizeof(struct AstNode));
        if_condition_node->type = EXPRESSION_CONDITIONAL;
        if_condition_node->node = conditional_node;

        if_statement_node->then_block = (struct AstBlock*) malloc(sizeof(struct AstBlock));
        memset(if_statement_node->then_block, 0, sizeof(struct AstBlock));

        if_statement_node->condition = if_condition_node;

        while (peek_next_token()->type != RBRACE) {
            struct AstNode* statement = get_statement();
            add_statement(if_statement_node->then_block, statement);
        }

        expect_token(RBRACE);


        while (peek_next_token()->type == ELSEIF) {
            consume_next_token();

            expect_token(LPAREN);

            conditional_node = malloc(sizeof(struct ConditionalNode));
            conditional_node->left = get_expression(1);
            token = get_next_token();
            conditional_node->binary_expression_type = token->type;
            conditional_node->right = get_expression(1);
            expect_token(RPAREN);

            expect_token(LBRACE);

            if (if_statement_node->else_if_count == if_statement_node->else_if_capacity) {
                if_statement_node->else_if_capacity *= 2;
                if (if_statement_node->else_if_capacity == 0) {
                    if_statement_node->else_if_capacity = 1;
                }

                if_statement_node->else_if_blocks = realloc(if_statement_node->else_if_blocks, if_statement_node->else_if_capacity * sizeof(struct AstBlock));

                if_statement_node->else_if_conditions = realloc(if_statement_node->else_if_conditions, if_statement_node->else_if_capacity * sizeof(struct ConditionalNode));
            }

            struct AstBlock* else_if_block = malloc(sizeof(struct AstBlock));
            memset(else_if_block, 0, sizeof(struct AstBlock));
            if_statement_node->else_if_blocks[if_statement_node->else_if_count] = else_if_block;
            if_statement_node->else_if_conditions[if_statement_node->else_if_count] = conditional_node;
            if_statement_node->else_if_count++;

            while (peek_next_token()->type != RBRACE) {
                struct AstNode* statement = get_statement();
                add_statement(else_if_block, statement);
            }

            expect_token(RBRACE);
        }

        if (peek_next_token()->type == ELSE) {
            token = get_next_token();


            expect_token(LBRACE);


            if_statement_node->else_block = (struct AstBlock*) malloc(sizeof(struct AstBlock));
            memset(if_statement_node->else_block, 0, sizeof(struct AstBlock));

            while (peek_next_token()->type != RBRACE) {
                struct AstNode* statement = get_statement();
                add_statement(if_statement_node->else_block, statement);
            }

            expect_token(RBRACE);
        }


        node->node = if_statement_node;
    }
    else if (token->type == FUNCTION) {
        node->type = STATEMENT_FUNCTION;
        struct FunctionNode* function_node = malloc(sizeof(struct FunctionNode));
        memset(function_node, 0, sizeof(struct FunctionNode));


        token = get_next_token();
        function_node->name = token->data;

        expect_token(LPAREN);
        while (peek_next_token()->type != RPAREN) {
            const char* name = expect_token(IDENT)->data;
            expect_token(COLON);
            struct Token* type_token = get_next_token();
            enum VariableType type;
            if (type_token->type == INT_TYPE) {
                type = INT_VARIABLE;
            }
            else {
                fprintf(stderr, "Unknown type %s\n", debug_token_type_name(type_token->type));
                exit(1);
            }
            add_parameter(function_node, name, type);
            if (peek_next_token()->type != RPAREN) {
                expect_token(COMMA);
            }
        }

        int total_offset = 8;
        for (int i = function_node->parameter_count - 1; i >= 0; i--) {
            struct StackVariable* parameter = &function_node->parameters[i];
            if (parameter->type == INT_VARIABLE) {
                total_offset += 8;
            }
            parameter->offset = total_offset;
        }

        token = expect_token(RPAREN);

        expect_token(LBRACE);

        function_node->body = (struct AstBlock*) malloc(sizeof(struct AstBlock));
        memset(function_node->body, 0, sizeof(struct AstBlock));

        while (peek_next_token()->type != RBRACE) {
            struct AstNode* statement = get_statement();
            add_statement(function_node->body, statement);
        }

        expect_token(RBRACE);

        node->node = function_node;
    }
    else if (token->type == RETURN) {
        node->type = STATEMENT_RETURN;
        struct ReturnNode* return_node = malloc(sizeof(struct ReturnNode));
        return_node->value = get_expression(1);
        node->node = return_node;

        expect_token(SEMICOLON);
    }

    return node;
}

/*
void print_ast_node(struct AstNode* node) {
    return;
    switch (node->type) {
    case EXPRESSION_INT:
        printf("EXPRESSION_INT value: %d\n", ((struct IntNode*)node->node)->value);
        break;
    case EXPRESSION_VARIABLE:
        printf("EXPRESSION_VARIABLE value: %s\n", ((struct VariableNode*)node->node)->name);
        break;
    case STATEMENT_LET:
        printf("STATEMENT_LET name: %s\n", ((struct AssignNode*)node->node)->name);
        print_ast_node(((struct AssignNode*)node->node)->value);
        break;
    case EXPRESSION_BINARY:
        printf("EXPRESSION_BINARY binary_expression: %s\n", debug_token_type_name(((struct BinaryExpressionNode*)node->node)->binary_expression_type));
        printf("LEFT: ");
        print_ast_node(((struct BinaryExpressionNode*)node->node)->left);
        printf("RIGHT: ");
        print_ast_node(((struct BinaryExpressionNode*)node->node)->right);
        break;
    case STATEMENT_ASSIGN:
        printf("STATEMENT_ASSIGN name: %s\n", ((struct AssignNode*)node->node)->name);
        print_ast_node(((struct AssignNode*)node->node)->value);
        break;
    case EXPRESSION_CONDITIONAL:
        printf("EXPRESSION_CONDITIONAL binary_expression: %s\n", debug_token_type_name(((struct ConditionalNode*)node->node)->binary_expression_type));
        printf("LEFT: \n");
        print_ast_node(((struct ConditionalNode*)node->node)->left);
        printf("RIGHT: \n");
        print_ast_node(((struct ConditionalNode*)node->node)->right);
        break;
    case STATEMENT_IF:
        printf("STATEMENT_IF condition: \n");
        print_ast_node(((struct IfStatementNode*)node->node)->condition);
        printf("STATEMENT_IF then: \n");
        for (int i = 0; i < ((struct IfStatementNode*)node->node)->then_block->statement_count; i++) {
            printf("STATEMENT_IF then %d: ", i);
            print_ast_node(((struct IfStatementNode*)node->node)->then_block->statements[i]);
        }
        printf("STATEMENT_IF else: \n");
        for (int i = 0; i < ((struct IfStatementNode*)node->node)->else_block->statement_count; i++) {
            printf("STATEMENT_IF else \n%d: ", i);
            print_ast_node(((struct IfStatementNode*)node->node)->else_block->statements[i]);
        }
        printf("STATEMENT_IF else if count: %d\n", ((struct IfStatementNode*)node->node)->else_if_count);
        for (int i = 0; i < ((struct IfStatementNode*)node->node)->else_if_count; i++) {
            printf("STATEMENT_IF else if %d: ", i);
            printf("STATEMENT_IF else if %d: ", i);
            for (int j = 0; j < ((struct IfStatementNode*)node->node)->else_if_blocks[i]->statement_count; j++) {
                printf("CONDITIONAL NODE: ");
                print_ast_node(((struct IfStatementNode*)node->node)->else_if_conditions[i]->right);
                printf("STATEMENT_IF else if %d: ", j);
                print_ast_node(((struct IfStatementNode*)node->node)->else_if_blocks[i]->statements[j]);
            }

        }
        break;
    default:
        printf("UNKNOWN TYPE: %d\n", node->type);
        break;
    }
}*/


// struct AstNode* get_binary_expression(struct AstNode* left, enum TokenType binary_expression) {
//     struct AstNode* node = malloc(sizeof(struct AstNode));
//     node->type = EXPRESSION_BINARY;
//     struct BinaryExpressionNode* binary_expression_node = malloc(sizeof(struct BinaryExpressionNode));
//     binary_expression_node->binary_expression_type = binary_expression;
//     binary_expression_node->left = left;
//     binary_expression_node->right = get_expression(0);
//     node->node = binary_expression_node;
//     return node;
// }