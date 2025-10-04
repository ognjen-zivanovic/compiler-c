#include "ast.h"
#include "variable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum VariableType variable_type_from_token(struct Token* token) {
    if (token->type == INT_TYPE) {
        return INT_VARIABLE;
    }
    else if (token->type == LONG_TYPE) {
        return LONG_VARIABLE;
    }
    else if (token->type == CHAR_TYPE) {
        return CHAR_VARIABLE;
    }
    else if (token->type == BOOL_TYPE) {
        return BOOL_VARIABLE;
    }
    else if (token->type == STRING_TYPE) {
        return STRING_VARIABLE;
    }
    else if (token->type == PTR_TYPE) {
        return PTR_VARIABLE;
    }
    else {
        fprintf(stderr, "Variable type from token: Unknown type%s\n", debug_token_type_name(token->type));
        exit(1);
    }
}

void add_statement(struct AstBlock* block, struct AstNode* statement) {
    if (block->statement_count == block->statement_capacity) {
        block->statement_capacity *= 2;
        if (block->statement_capacity == 0) {
            block->statement_capacity = 1;
        }
        block->statements = realloc(block->statements, block->statement_capacity * sizeof(struct AstNode*));
    }
    block->statements[block->statement_count] = statement;
    block->statement_count++;
}

void add_parameter(struct FunctionSignature* function_signature, const char* name, enum VariableType type) {
    if (function_signature->parameter_count == function_signature->parameter_capacity) {
        function_signature->parameter_capacity *= 2;
        if (function_signature->parameter_capacity == 0) {
            function_signature->parameter_capacity = 1;
        }
        function_signature->parameters = realloc(function_signature->parameters, function_signature->parameter_capacity * sizeof(struct StackVariable));
    }
    function_signature->parameters[function_signature->parameter_count].name = name;
    function_signature->parameters[function_signature->parameter_count].type = type;
    function_signature->parameter_count++;
}

void add_argument(struct FunctionCallNode* function_call_node, struct AstNode* argument) {
    if (function_call_node->argument_count == function_call_node->argument_capacity) {
        function_call_node->argument_capacity *= 2;
        if (function_call_node->argument_capacity == 0) {
            function_call_node->argument_capacity = 1;
        }
        function_call_node->arguments = realloc(function_call_node->arguments, function_call_node->argument_capacity * sizeof(struct AstNode*));
    }
    function_call_node->arguments[function_call_node->argument_count] = argument;
    function_call_node->argument_count++;
}


struct FunctionSignature* add_signature(struct FunctionRegistry* function_registry) {
    if (function_registry->signature_count == function_registry->signature_capacity) {
        function_registry->signature_capacity *= 2;
        if (function_registry->signature_capacity == 0) {
            function_registry->signature_capacity = 1;
        }
        function_registry->signatures = realloc(function_registry->signatures, function_registry->signature_capacity * sizeof(struct FunctionSignature));
    }
    struct FunctionSignature* function_signature = &function_registry->signatures[function_registry->signature_count++];
    memset(function_signature, 0, sizeof(struct FunctionSignature));
    return function_signature;
}

struct FunctionSignature* get_signature(struct FunctionRegistry* function_registry, const char* name) {
    for (int i = 0; i < function_registry->signature_count; i++) {
        if (strcmp(function_registry->signatures[i].name, name) == 0) {
            return &function_registry->signatures[i];
        }
    }
    fprintf(stderr, "Function %s not found\n", name);
    exit(1);
}

enum VariableType parse_base_type() {
    struct Token* token = get_next_token();
    if (token->type == IDENT) {
        struct StructDefinition* struct_definition = get_struct(struct_registry, token->data);
        return struct_definition->type;
    }
    else {
        return variable_type_from_token(token);
    }
}

enum VariableType parse_type() {
    enum VariableType base_type = parse_base_type();
    struct Token* token;
    while (true) {
        token = peek_next_token();
        if (token->type == ASTERISK) {
            consume_next_token();
            base_type = to_pointer(base_type);
        }
        else if (token->type == LBRACKET) {
            consume_next_token();
            //struct AstNode* index = get_expression(1); // TODO: add array size
            expect_token(RBRACKET);
            base_type = to_array(base_type);
        }
        else {
            break;
        }
    }
    return base_type;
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
    } else if (token->type == LONG) {
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_LONG;
        struct LongNode* long_node = malloc(sizeof(struct LongNode));
        long_node->value = *(long long*)token->data;
        node->node = long_node;
        return node;
    }
    else if (token->type == IDENT) {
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
        node->type = EXPRESSION_STRING_LITERAL;
        struct StringLiteralNode* string_node = malloc(sizeof(struct StringLiteralNode));
        char* name = (char*)malloc(32);
        snprintf(name, 32, "str_%d", get_token_index());
        string_node->name = name;
        add_global_variable(global_scope, name, token->data, STRING_LITERAL_VARIABLE);

        node->node = string_node;
        return node;
    } else if (token->type == CHAR) {
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_CHAR;
        struct CharNode* char_node = malloc(sizeof(struct CharNode));
        char* name = (char*)malloc(32);
        snprintf(name, 32, "char_%d", get_token_index());
        char_node->name = name;
        add_global_variable(global_scope, name, token->data, CHAR_VARIABLE);

        node->node = char_node;
        return node;
    } else if (token->type == NEW) {
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_NEW;
        struct NewNode* new_node = malloc(sizeof(struct NewNode));

        enum VariableType type = parse_type();

        new_node->type = type;

        //fprintf(stderr, "Type of variable being created with the new keyword: %s\n", debug_variable_type_name(new_node->type));
        node->node = new_node;
        return node;
    } else {
        //fprintf(stderr, "Token is: %s\n", debug_token_type_name(token->type));
        //fprintf(stderr, "Compiling unary expression\n");
        struct AstNode* node = malloc(sizeof(struct AstNode));
        node->type = EXPRESSION_UNARY;
        struct UnaryExpressionNode* unary_expression_node = malloc(sizeof(struct UnaryExpressionNode));
        unary_expression_node->unary_expression_type = token->type;
        unary_expression_node->value = get_expression(100);
        node->node = unary_expression_node;
        return node;
    }
}

int get_precedence(enum TokenType type) {
    switch (type) {
    case LOGICAL_OR:
        return 1;
    case LOGICAL_XOR:
        return 2;
    case LOGICAL_AND:
        return 3;
    case EQ:
    case NEQ:
    case LT:
    case LTE:
    case GT:
    case GTE:
        return 4;
    case PLUS:
    case MINUS:
        return 5;
    case ASTERISK:
    case SLASH:
    case MODULO:
        return 6;

    case BITWISE_OR:
        return 7;
    case BITWISE_XOR:
        return 8;
    case BITWISE_AND:
        return 9;
    case BITWISE_LEFT_SHIFT:
    case BITWISE_RIGHT_SHIFT:
        return 10;
    case LBRACKET:
    case ARROW:
    case DOT:
        return 11;
    case AS:
        return 12;
    default:
        return 0;
    }
}


struct AstNode* get_expression(int min_precedence) {
    struct AstNode* left = parse_primary();
    while (1) {
        struct Token* token = peek_next_token();
        int precedence = get_precedence(token->type);
        //fprintf(stderr, "Token is and precedence is %s and %d\n", debug_token_type_name(token->type), precedence);
        if (precedence < min_precedence) {
            break;
        }

        if (token->type == ARROW) {
            consume_next_token();
            struct AstNode* member = malloc(sizeof(struct AstNode));
            token = get_next_token();
            if (token->type != IDENT) {
                fprintf(stderr, "Expected identifier after arrow\n");
                exit(1);
            }
            member->type = EXPRESSION_STRUCT_MEMBER;
            struct StructMemberNode* struct_member_node = malloc(sizeof(struct StructMemberNode));
            struct_member_node->name = token->data;
            member->node = struct_member_node;

            struct AstNode* node = malloc(sizeof(struct AstNode));
            node->type = EXPRESSION_ARROW;
            struct ArrowNode* arrow_node = malloc(sizeof(struct ArrowNode));
            arrow_node->left = left;
            arrow_node->member = member;
            node->node = arrow_node;
            left = node;
        }
        else if (token->type == LBRACKET) {
            consume_next_token();
            struct AstNode* index = get_expression(1);
            expect_token(RBRACKET);

            struct AstNode* node = malloc(sizeof(struct AstNode));
            node->type = EXPRESSION_INDEX;
            struct IndexNode* index_node = malloc(sizeof(struct IndexNode));
            index_node->left = left;
            index_node->index = index;
            node->node = index_node;
            left = node;
        }
        else if (token->type == DOT) {
            consume_next_token();
            // left is the first argument
//            fprintf(stderr, "DOT EXPRESSION\n");
//            fprintf(stderr, "LEFT TYPE: %s\n", debug_ast_node_type_name(left->type));
            // create a function call node
            struct AstNode* node = malloc(sizeof(struct AstNode));
            node->type = EXPRESSION_FUNCTION_CALL;
            struct FunctionCallNode* function_call_node = malloc(sizeof(struct FunctionCallNode));
            memset(function_call_node, 0, sizeof(struct FunctionCallNode));

            token = expect_token(IDENT);
            function_call_node->name = token->data;

            expect_token(LPAREN);

            function_call_node->argument_capacity = 4;
            function_call_node->arguments = malloc(4 * sizeof(struct AstNode*));
            function_call_node->argument_count = 1;
            function_call_node->arguments[0] = left;

            while (peek_next_token()->type != RPAREN) {
                struct AstNode* argument = get_expression(1);
                add_argument(function_call_node, argument);
                if (peek_next_token()->type != RPAREN) {
                    expect_token(COMMA);
                }
            }

            expect_token(RPAREN);

            node->node = function_call_node;
            left = node;
        }
        else if (token->type == AS) {
            consume_next_token();

            enum VariableType type = parse_type();
            struct AstNode* node = malloc(sizeof(struct AstNode));
            node->type = EXPRESSION_AS;
            struct AsNode* as_node = malloc(sizeof(struct AsNode));
            // print in red with yellow background
            //fprintf(stderr, "\x1b[31mCast type is %s\x1b[0m\n", debug_variable_type_name(type));
            as_node->value = left;
            as_node->type = type;

            node->node = as_node;
            left = node;
        }
        else {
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

    }
    return left;
}


struct AstBlock* get_block() {
    struct AstBlock* block = malloc(sizeof(struct AstBlock));
    memset(block, 0, sizeof(struct AstBlock));

    while (peek_next_token()->type != RBRACE) {
        struct AstNode* statement = get_statement();
        add_statement(block, statement);
    }

    return block;
}

struct FunctionRegistry* function_registry = NULL;

struct AstNode* get_statement() {
    struct AstNode* node = malloc(sizeof(struct AstNode));

    struct Token* token = get_next_token();

    if (token->type == LET || token->type == CONST) { // TODO: maybe rename this to enumerate instead of const
        if (token->type == CONST && peek_next_token()->type == LBRACE) {
            consume_next_token();

            int const_value = 0; // we are setting the value incrementally starting from 0


            while (peek_next_token()->type != RBRACE) {
                token = expect_token(IDENT);

                int* value = malloc(sizeof(int));
                *value = const_value;

                add_global_variable(global_scope, token->data, value, to_const(INT_VARIABLE));
                //fprintf(stderr, "Added global variable %s with value %d\n", (char*)token->data, *value);
                const_value++;

                if (peek_next_token()->type != RBRACE) {
                    expect_token(COMMA);
                }
            }
            expect_token(RBRACE);
            expect_token(SEMICOLON);
            node->type = STATEMENT_NONE;
            return node;
        }
        node->type = STATEMENT_LET;

        struct AssignNode* let_node = malloc(sizeof(struct AssignNode));
        let_node->is_const = (token->type == CONST);
        let_node->type = UNDEFINED_VARIABLE;
        let_node->lvalue = NULL;
        let_node->rvalue = NULL;
        token = expect_token(IDENT);

        if (peek_next_token()->type == COLON) {
            consume_next_token();
            let_node->type = parse_type();
        }

        let_node->name = token->data;
        if (peek_next_token()->type == ASSIGN) {
            consume_next_token();

            let_node->rvalue = get_expression(1);
        }
        node->node = let_node;

        expect_token(SEMICOLON);
    }
    else if (token->type == IF) {
        node->type = STATEMENT_IF;
        expect_token(LPAREN);

        struct IfStatementNode* if_statement_node = malloc(sizeof(struct IfStatementNode));
        memset(if_statement_node, 0, sizeof(struct IfStatementNode));

        struct AstNode* if_condition_node = get_expression(1);
        if_statement_node->condition = if_condition_node;

        expect_token(RPAREN);


        expect_token(LBRACE);
        if_statement_node->then_block = get_block();
        expect_token(RBRACE);

        while (peek_next_token()->type == ELSEIF) {
            consume_next_token();

            expect_token(LPAREN);
            struct AstNode* conditional_node = get_expression(1);
            expect_token(RPAREN);

            expect_token(LBRACE);
            struct AstBlock* else_if_block = get_block();
            expect_token(RBRACE);

            if (if_statement_node->else_if_count == if_statement_node->else_if_capacity) {
                if_statement_node->else_if_capacity *= 2;
                if (if_statement_node->else_if_capacity == 0) {
                    if_statement_node->else_if_capacity = 1;
                }

                if_statement_node->else_if_blocks = realloc(if_statement_node->else_if_blocks, if_statement_node->else_if_capacity * sizeof(struct AstBlock*));

                if_statement_node->else_if_conditions = realloc(if_statement_node->else_if_conditions, if_statement_node->else_if_capacity * sizeof(struct AstBlock*));
            }


            if_statement_node->else_if_blocks[if_statement_node->else_if_count] = else_if_block;
            if_statement_node->else_if_conditions[if_statement_node->else_if_count] = conditional_node;
            if_statement_node->else_if_count++;

        }

        if (peek_next_token()->type == ELSE) {
            consume_next_token();

            expect_token(LBRACE);
            if_statement_node->else_block = get_block();
            expect_token(RBRACE);
        }


        node->node = if_statement_node;
    }
    else if (token->type == FUNCTION) {
        node->type = STATEMENT_FUNCTION;
        struct FunctionNode* function_node = malloc(sizeof(struct FunctionNode));
        memset(function_node, 0, sizeof(struct FunctionNode));
        struct FunctionSignature* function_signature = add_signature(function_registry);

        token = get_next_token();
        function_node->name = token->data;
        function_signature->name = token->data;
        function_node->function_signature = function_signature;

        expect_token(LPAREN);
        while (peek_next_token()->type != RPAREN) {
            const char* name = expect_token(IDENT)->data;
            expect_token(COLON);

            enum VariableType type = parse_type();

            add_parameter(function_signature, name, type);
            if (peek_next_token()->type != RPAREN) {
                expect_token(COMMA);
            }
        }

        token = expect_token(RPAREN);

        enum VariableType return_type = VOID;
        if (peek_next_token()->type == COLON) {
            consume_next_token();
            return_type = parse_type();
        }
        //fprintf(stderr, "Compiled function with name %s and return type %s\n", function_signature->name, debug_variable_type_name(return_type));

        function_signature->return_type = return_type;

        int total_offset = 16;
        for (int i = function_signature->parameter_count - 1; i >= 0; i--) {
            struct StackVariable* parameter = &function_signature->parameters[i];
            parameter->offset = total_offset;
            total_offset += get_size(parameter->type);
        }

        if (peek_next_token()->type == LBRACE) {
            expect_token(LBRACE);
            function_node->body = get_block();
            expect_token(RBRACE);
        }

        node->node = function_node;
    }
    else if (token->type == RETURN) {
        node->type = STATEMENT_RETURN;
        struct ReturnNode* return_node = malloc(sizeof(struct ReturnNode));
        if (peek_next_token()->type == SEMICOLON) {
            return_node->value = NULL;
        }
        else {
            return_node->value = get_expression(1);
        }
        node->node = return_node;

        expect_token(SEMICOLON);
    }
    else if (token->type == BREAK) {
        node->type = STATEMENT_BREAK;
        node->node = NULL;
        expect_token(SEMICOLON);
    }
    else if (token->type == CONTINUE) {
        node->type = STATEMENT_CONTINUE;
        node->node = NULL;
        expect_token(SEMICOLON);
    }
    else if (token->type == STRUCT) {
        node->type = STATEMENT_STRUCT;
        struct StructNode* struct_node = malloc(sizeof(struct StructNode));
        memset(struct_node, 0, sizeof(struct StructNode));
        struct StructDefinition* struct_definition = add_struct(struct_registry);

        token = get_next_token();
        struct_node->name = token->data;
        struct_definition->name = token->data;

        expect_token(LBRACE);
        while (peek_next_token()->type != RBRACE) {
            struct StructMember* member = malloc(sizeof(struct StructMember));
            memset(member, 0, sizeof(struct StructMember));
            token = expect_token(IDENT);
            member->name = token->data;
            expect_token(COLON);
            enum VariableType type = parse_type();
            add_member(struct_definition, member->name, type);
            if (peek_next_token()->type != RBRACE) {
                expect_token(COMMA);
            }
        }
        expect_token(RBRACE);

        node->node = struct_node;
    }
    else if (token->type == WHILE) {
        // TODO: add break and continue
        node->type = STATEMENT_WHILE;
        struct WhileStatementNode* while_statement_node = malloc(sizeof(struct WhileStatementNode));
        memset(while_statement_node, 0, sizeof(struct WhileStatementNode));
        expect_token(LPAREN);
        while_statement_node->condition = get_expression(1);
        expect_token(RPAREN);
        expect_token(LBRACE);
        while_statement_node->body = get_block();
        expect_token(RBRACE);
        node->node = while_statement_node;
    }
    else if (token->type == FOR) {
        node->type = STATEMENT_FOR;
        struct ForStatementNode* for_statement_node = malloc(sizeof(struct ForStatementNode));
        memset(for_statement_node, 0, sizeof(struct ForStatementNode));
        expect_token(LPAREN);
        for_statement_node->initializer = get_statement();
        for_statement_node->condition = get_expression(1);
        expect_token(SEMICOLON);
        for_statement_node->increment = get_statement();
        expect_token(RPAREN);
        expect_token(LBRACE);
        for_statement_node->body = get_block();
        expect_token(RBRACE);
        node->node = for_statement_node;
    }
    else {
        unconsume_token();
        struct AstNode* lvalue = get_expression(1);
        if (peek_next_token()->type == ASSIGN) {
            consume_next_token();
            node->type = STATEMENT_ASSIGN;

            struct AssignNode* assign_node = malloc(sizeof(struct AssignNode));

            assign_node->name = "";
            assign_node->type = UNDEFINED_VARIABLE;
            assign_node->lvalue = lvalue;
            assign_node->rvalue = get_expression(1);
            node->node = assign_node;

            if (peek_next_token()->type == SEMICOLON) {
                consume_next_token();
            }
        }
        else {
            if (lvalue->type == EXPRESSION_FUNCTION_CALL) {
                expect_token(SEMICOLON);
                return lvalue;
            }
            else {
                fprintf(stderr, "Unknown statement. Found lvalue with type: %s\n", debug_ast_node_type_name(lvalue->type));
                fprintf(stderr, "Line  number %d, column number %d\n", peek_next_token()->line_count, peek_next_token()->column_count);
                int* a = NULL;
                *a = 5;
                exit(1);
            }
        }
    }


    return node;
}

const char* debug_ast_node_type_name(enum AstNodeType type) {
    if (type == EXPRESSION_INT) {
        return "int";
    }
    else if (type == EXPRESSION_LONG) {
        return "long";
    }
    else if (type == EXPRESSION_VARIABLE) {
        return "variable";
    }
    else if (type == EXPRESSION_FUNCTION_CALL) {
        return "function call";
    }
    else if (type == EXPRESSION_BINARY) {
        return "binary expression";
    }
    else if (type == EXPRESSION_UNARY) {
        return "unary expression";
    }
    else if (type == EXPRESSION_CONDITIONAL) {
        return "conditional expression";
    }
    else if (type == EXPRESSION_STRING_LITERAL) {
        return "string literal";
    }
    else if (type == EXPRESSION_STRUCT_MEMBER) {
        return "struct member";
    }
    else if (type == EXPRESSION_CHAR) {
        return "char";
    }
    else if (type == EXPRESSION_NEW) {
        return "new";
    }
    else if (type == EXPRESSION_ARROW) {
        return "arrow";
    }
    else if (type == EXPRESSION_INDEX) {
        return "index expression";
    }
    else if (type == EXPRESSION_AS) {
        return "as expression";
    }
    else {
        fprintf(stderr, "Unknown expression type %d\n", type);
        exit(1);
    }
}

