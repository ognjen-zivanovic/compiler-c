#ifndef AST_H
#define AST_H

#include "lexer.h"

enum AstNodeType {
    EXPRESSION_INT,
    EXPRESSION_VARIABLE,
    EXPRESSION_OPERATOR,
    EXPRESSION_CONDITIONAL,
    STATEMENT_LET,
    STATEMENT_IF,
	STATEMENT_ASSIGN,
};

struct AstNode {
    enum AstNodeType type;
    void* node;
};

struct AstBlock {
    struct AstNode** statements;
    int statement_count;
    int statement_capacity;
};

void add_statement(struct AstBlock* block, struct AstNode* statement);

struct LetNode {
    char* name;
    struct AstNode* value;
};

struct AssignNode {
	char* name;
	struct AstNode* value;
};

struct OperatorNode {
    enum TokenType operator_type;
    struct AstNode* left;
    struct AstNode* right;
};

struct ConditionalNode {
    enum TokenType operator_type;
    struct AstNode* left;
    struct AstNode* right;
};

struct IfStatementNode {
    struct AstNode* condition;
    struct AstBlock* then_block;
    struct AstBlock* else_block;
    struct ConditionalNode** else_if_conditions;
    struct AstBlock** else_if_blocks;
    int else_if_count;
    int else_if_capacity;
};

struct VariableNode {
    char* name;
};

struct IntNode {
    int value;
};


void print_ast_node(struct AstNode* node);

struct AstNode* get_expression(int min_precedence);

struct AstNode* get_statement();


#endif