#ifndef AST_H
#define AST_H

#include "lexer.h"
#include "variable.h"

enum AstNodeType {
    EXPRESSION_INT,
    EXPRESSION_VARIABLE,
    EXPRESSION_FUNCTION_CALL,
    EXPRESSION_BINARY,
    EXPRESSION_CONDITIONAL,
    EXPRESSION_STRING,
    STATEMENT_LET,
    STATEMENT_FUNCTION,
    STATEMENT_IF,
	STATEMENT_ASSIGN,
    STATEMENT_RETURN,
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

struct AssignNode {
    const char* name;
    struct AstNode* value;
};
struct FunctionNode {
    const char* name;
    struct AstBlock* body;
    struct StackVariable* parameters;
    int parameter_count;
    int parameter_capacity;
};

void add_parameter(struct FunctionNode* function_node, const char* name, enum VariableType type);

struct FunctionCallNode {
    const char* name;
    struct AstNode** arguments;
    int argument_count;
    int argument_capacity;
};

void add_argument(struct FunctionCallNode* function_call_node, struct AstNode* argument);

struct ReturnNode {
    struct AstNode* value;
};

struct StringNode {
    char* name;
};


struct BinaryExpressionNode {
    enum TokenType binary_expression_type;
    struct AstNode* left;
    struct AstNode* right;
};

struct ConditionalNode {
    enum TokenType binary_expression_type;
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
    const char* name;
};

struct IntNode {
    int value;
};


void print_ast_node(struct AstNode* node);

struct AstNode* get_expression(int min_precedence);

struct AstNode* get_statement();


#endif