#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


void add_statement(struct AstBlock* block, struct AstNode* statement) {
    if (block->statement_count == block->statement_capacity) {
        block->statement_capacity *= 2;
        if (block->statement_capacity == 0) {
            block->statement_capacity = 1;
        }
        printf("Realloc next size: %ld\n", block->statement_capacity * sizeof(struct AstNode));
        block->statements = realloc(block->statements, block->statement_capacity * sizeof(struct AstNode));
    }
    block->statements[block->statement_count] = statement;
    block->statement_count++;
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
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_VARIABLE;
        struct VariableNode* var_node = malloc(sizeof(struct VariableNode));
        var_node->name = token->data;
        node->node = var_node;
        return node;
    } else if (token->type == LPAREN) {
        struct AstNode* expr = get_expression(1);

        expect_token(RPAREN); 
        return expr;
    } else {
        // Handle error
        fprintf(stderr, "Unexpected token in primary expression.\n");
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
		node->type = EXPRESSION_OPERATOR;
		struct OperatorNode* operator_node = malloc(sizeof(struct OperatorNode));
		operator_node->operator_type = token->type;
		operator_node->left = left;
		operator_node->right = right;
		node->node = operator_node;

		left = node;
	}
    return left;
}

struct AstNode* get_statement() {
    struct AstNode* node = malloc(sizeof(struct AstNode));

    struct Token* token = get_next_token();
    if (token->type == LET) {
        node->type = STATEMENT_LET;

        struct LetNode* let_node = malloc(sizeof(struct LetNode));
        token = expect_token(IDENT);

        let_node->name = token->data;
        expect_token(ASSIGN);

        let_node->value = get_expression(1);
        node->node = let_node;

        expect_token(SEMICOLON);
    }
	else if (token->type == IDENT) {
		node->type = STATEMENT_ASSIGN;

		struct AssignNode* assign_node = malloc(sizeof(struct AssignNode));
		assign_node->name = token->data;

        expect_token(ASSIGN);

		assign_node->value = get_expression(1);
		node->node = assign_node;

        expect_token(SEMICOLON);
	}
    else if (token->type == IF) {
        printf("WOOOOOOo\n");
        node->type = STATEMENT_IF;
        expect_token(LPAREN);

        struct IfStatementNode* if_statement_node = malloc(sizeof(struct IfStatementNode));
        memset(if_statement_node, 0, sizeof(struct IfStatementNode));



        struct ConditionalNode* conditional_node = malloc(sizeof(struct ConditionalNode));
        conditional_node->left = get_expression(1);
        token = get_next_token();
        conditional_node->operator_type = token->type;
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
            conditional_node->operator_type = token->type;
            conditional_node->right = get_expression(1);
            expect_token(RPAREN);

            expect_token(LBRACE);

            if (if_statement_node->else_if_count == if_statement_node->else_if_capacity) {
                if_statement_node->else_if_capacity *= 2;
                if (if_statement_node->else_if_capacity == 0) {
                    if_statement_node->else_if_capacity = 1;
                }
                printf("Realloc next size: %ld\n", if_statement_node->else_if_capacity * sizeof(struct AstBlock));
                if_statement_node->else_if_blocks = realloc(if_statement_node->else_if_blocks, if_statement_node->else_if_capacity * sizeof(struct AstBlock));
                printf("Realloc next size: %ld\n", if_statement_node->else_if_capacity * sizeof(struct ConditionalNode));
                if_statement_node->else_if_conditions = realloc(if_statement_node->else_if_conditions, if_statement_node->else_if_capacity * sizeof(struct ConditionalNode));
            }


            struct AstBlock* else_if_block = if_statement_node->else_if_blocks[if_statement_node->else_if_count];
            memset(else_if_block, 0, sizeof(struct AstBlock));
            if_statement_node->else_if_conditions[if_statement_node->else_if_count] = conditional_node;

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

    return node;
}


void print_ast_node(struct AstNode* node) {
    switch (node->type) {
    case EXPRESSION_INT:
        printf("EXPRESSION_INT value: %d\n", ((struct IntNode*)node->node)->value);
        break;
    case EXPRESSION_VARIABLE:
        printf("EXPRESSION_VARIABLE value: %s\n", ((struct VariableNode*)node->node)->name);
        break;
    case STATEMENT_LET:
        printf("STATEMENT_LET name: %s\n", ((struct LetNode*)node->node)->name);
        print_ast_node(((struct LetNode*)node->node)->value);
        break;
    case EXPRESSION_OPERATOR:
        printf("EXPRESSION_OPERATOR operator: %s\n", debug_token_type_name(((struct OperatorNode*)node->node)->operator_type));
		printf("LEFT: ");
        print_ast_node(((struct OperatorNode*)node->node)->left);
		printf("RIGHT: ");
        print_ast_node(((struct OperatorNode*)node->node)->right);
        break;
	case STATEMENT_ASSIGN:
		printf("STATEMENT_ASSIGN name: %s\n", ((struct AssignNode*)node->node)->name);
		print_ast_node(((struct AssignNode*)node->node)->value);
		break;
    case EXPRESSION_CONDITIONAL:
    printf("FUCK MAN\n");
        printf("EXPRESSION_CONDITIONAL operator: %s\n", debug_token_type_name(((struct ConditionalNode*)node->node)->operator_type));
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
}


// struct AstNode* get_operator_expression(struct AstNode* left, enum TokenType operator) {
//     struct AstNode* node = malloc(sizeof(struct AstNode));
//     node->type = EXPRESSION_OPERATOR;
//     struct OperatorNode* operator_node = malloc(sizeof(struct OperatorNode));
//     operator_node->operator_type = operator;
//     operator_node->left = left;
//     operator_node->right = get_expression(0);
//     node->node = operator_node;
//     return node;
// }