#ifndef AST_H
#define AST_H

#include "lexer.h"
#include "variable.h"

enum AstNodeType {
    EXPRESSION_NONE,
    EXPRESSION_INT,
    EXPRESSION_LONG,
    EXPRESSION_VARIABLE,
    EXPRESSION_FUNCTION_CALL,
    EXPRESSION_BINARY,
    EXPRESSION_UNARY,
    EXPRESSION_CONDITIONAL,
    EXPRESSION_STRING_LITERAL,
    EXPRESSION_STRUCT_MEMBER,
    EXPRESSION_CHAR,
    EXPRESSION_NEW,
    EXPRESSION_INDEX,
    EXPRESSION_ARROW,
    EXPRESSION_AS,
    STATEMENT_NONE,
    STATEMENT_LET,
    STATEMENT_FUNCTION,
    STATEMENT_IF,
    STATEMENT_WHILE,
    STATEMENT_FOR,
	STATEMENT_ASSIGN,
    STATEMENT_RETURN,
    STATEMENT_BREAK,
    STATEMENT_CONTINUE,
    STATEMENT_STRUCT,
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
    struct AstNode* lvalue;
    struct AstNode* rvalue;
    enum VariableType type;
    bool is_const;
};
struct FunctionNode {
    const char* name;
    struct AstBlock* body;
    struct FunctionSignature* function_signature;
};

struct FunctionSignature {
    const char* name;
    struct StackVariable* parameters;
    int parameter_count;
    int parameter_capacity; 
    enum VariableType return_type;
};

struct FunctionRegistry {
    struct FunctionSignature* signatures;
    int signature_count;
    int signature_capacity;
};

extern struct FunctionRegistry* function_registry;

void add_parameter(struct FunctionSignature* function_signature, const char* name, enum VariableType type);
struct FunctionSignature* add_signature(struct FunctionRegistry* function_registry);
struct FunctionSignature* get_signature(struct FunctionRegistry* function_registry, const char* name);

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

struct StringLiteralNode {
    char* name;
};

struct CharNode {
    char* name;
};

struct NewNode {
    enum VariableType type;
};


struct BinaryExpressionNode {
    enum TokenType binary_expression_type;
    struct AstNode* left;
    struct AstNode* right;
};

struct UnaryExpressionNode {
    enum TokenType unary_expression_type;
    struct AstNode* value;
};

struct ArrowNode {
    struct AstNode* left;
    struct AstNode* member;
};

struct IndexNode {
    struct AstNode* left;
    struct AstNode* index;
};

struct StructMemberNode {
    const char* name;
};


struct IfStatementNode {
    struct AstNode* condition;
    struct AstBlock* then_block;
    struct AstBlock* else_block;
    struct AstNode** else_if_conditions;
    struct AstBlock** else_if_blocks;
    int else_if_count;
    int else_if_capacity;
};

struct LoopSignature {
    enum AstNodeType type;
    int index;
};

struct WhileStatementNode {
    struct AstNode* condition;
    struct AstBlock* body;
};

struct ForStatementNode {
    struct AstNode* initializer;
    struct AstNode* condition;
    struct AstNode* increment;
    struct AstBlock* body;
};

struct VariableNode {
    const char* name;
};

struct IntNode {
    int value;
};

struct LongNode {
    long long value;
};

struct AsNode {
    struct AstNode* value;
    enum VariableType type;
};

void print_ast_node(struct AstNode* node);

struct AstNode* get_expression(int min_precedence);

struct AstNode* get_statement();

struct StructNode {
    const char* name;
};


const char* debug_ast_node_type_name(enum AstNodeType type);


#endif