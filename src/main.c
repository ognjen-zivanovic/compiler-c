#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "ast.h"
#include "compiler.h"


void compile_let(struct TextBuffer* text_buffer, struct LetNode* let_node, struct StackFrame* stack_frame) {
    const char* name = let_node->name;
    if (let_node->value->type == EXPRESSION_INT) {
        struct IntNode* int_node = (struct IntNode*)let_node->value->node;
        add_variable(stack_frame, name, 8, INT_VARIABLE, -1);
        char buffer[32];
        snprintf(buffer, 32, "\tmovq $%d, %d(%%rbp)\n", int_node->value, stack_frame->stack_size);
        add_to_text_buffer(text_buffer, buffer);

    }
    else if (let_node->value->type == EXPRESSION_OPERATOR) {
        compile_operator_expression((struct OperatorNode*)let_node->value->node, stack_frame); // TODO: possible return INT or FLOAT depending on the expression
        add_variable(stack_frame, name, 8, INT_VARIABLE, -1);
        char buffer[32];
        snprintf(buffer, 32, "\tmovq %%rax, %d(%%rbp)\n", stack_frame->stack_size);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (let_node->value->type == EXPRESSION_VARIABLE) {
        put_value_into_register(let_node->value, stack_frame, "%rax");
        add_variable(stack_frame, name, 8, INT_VARIABLE, -1);
        char buffer[32];
        snprintf(buffer, 32, "\tmovq %%rax, %d(%%rbp)\n", stack_frame->stack_size);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (let_node->value->type == EXPRESSION_FUNCTION_CALL) {
        struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)let_node->value->node;
        for (int i = 0; i < function_call_node->argument_count; i++) {
            struct AstNode* argument = function_call_node->arguments[i];
            put_value_into_register(argument, stack_frame, "%rax");
            add_to_text_buffer(text_buffer, "\tpushq %%rax\n");
        }
        char buffer[128];
        snprintf(buffer, 128, "\tcall %s\n", function_call_node->name);
        add_to_text_buffer(text_buffer, buffer);

        add_variable(stack_frame, name, 8, INT_VARIABLE, -1);
        char buffer2[128];
        snprintf(buffer2, 128, "\tmovq %%rax, %d(%%rbp)\n", stack_frame->stack_size);
        add_to_text_buffer(text_buffer, buffer2);
        for (int i = 0; i < function_call_node->argument_count; i++) {
            add_to_text_buffer(text_buffer, "\tpopq %%rax\n");
        }
    }
}

void compile_assign(struct TextBuffer* text_buffer, struct AssignNode* assign_node, struct StackFrame* stack_frame) {
    const char* name = assign_node->name;
    int offset = -1;
    offset = get_variable(stack_frame, name)->offset;
    if (assign_node->value->type == EXPRESSION_INT) {
        struct IntNode* int_node = (struct IntNode*)assign_node->value->node;
        char buffer[32];
        snprintf(buffer, 32, "\tmovq $%d, %d(%%rbp)\n", int_node->value, offset);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (assign_node->value->type == EXPRESSION_OPERATOR) {
        compile_operator_expression((struct OperatorNode*)assign_node->value->node, stack_frame);
        char buffer[32];
        snprintf(buffer, 32, "\tmovq %%rax, %d(%%rbp)\n", offset);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (assign_node->value->type == EXPRESSION_VARIABLE) {
        put_value_into_register(assign_node->value, stack_frame, "%rax");
        char buffer[32];
        snprintf(buffer, 32, "\tmovq %%rax, %d(%%rbp)\n", offset);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (assign_node->value->type == EXPRESSION_FUNCTION_CALL) {
        struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)assign_node->value->node;
        for (int i = 0; i < function_call_node->argument_count; i++) {
            struct AstNode* argument = function_call_node->arguments[i];
            put_value_into_register(argument, stack_frame, "%rax");
            add_to_text_buffer(text_buffer, "\tpushq %%rax\n");
        }
        char buffer[128];
        snprintf(buffer, 128, "\tcall %s\n", function_call_node->name);
        add_to_text_buffer(text_buffer, buffer);
        char buffer2[128];
        snprintf(buffer2, 128, "\tmovq %%rax, %d(%%rbp)\n", stack_frame->stack_size);
        add_to_text_buffer(text_buffer, buffer2);
        for (int i = 0; i < function_call_node->argument_count; i++) {
            add_to_text_buffer(text_buffer, "\tpopq %%rax\n");
        }
    }

}

void compile_statement(struct StackFrame* stack_frame, struct AstNode* node);


const char* get_jump_instruction(enum TokenType operator_type) {
    if (operator_type == LT) {
        return "jge";
    }
    else if (operator_type == GT) {
        return "jle";
    }
    else if (operator_type == EQ) {
        return "jne";
    }
    else if (operator_type == NEQ) {
        return "je";
    }
    else {
        printf("Unknown operator type %s\n", debug_token_type_name(operator_type));
        return "je";
    }
}

void compile_if(struct IfStatementNode* if_statement_node, struct StackFrame* stack_frame) {
    struct ConditionalNode* conditional_node = if_statement_node->condition->node;

    int index = get_token_index();

    put_value_into_register(conditional_node->left, stack_frame, "%rax");

    if (conditional_node->right->type == EXPRESSION_OPERATOR) {
        printf("\tpushq %%rax\n");
    }

    put_value_into_register(conditional_node->right, stack_frame, "%rdx");

    if (conditional_node->right->type == EXPRESSION_OPERATOR) {
        printf("\tpopq %%rdx\n");
    }

    {
        printf("\tcmpq %%rdx, %%rax\n");

        const char* jump_instruction = get_jump_instruction(conditional_node->operator_type);
        if (if_statement_node->else_if_count > 0) {
            printf("\t%s .L%d_elseif_0\n", jump_instruction, index);
        }
        else if (if_statement_node->else_block) {
            printf("\t%s .L%d_else\n", jump_instruction, index);
        }
        else {
            printf("\t%s .L%d_end\n", jump_instruction, index);
        }
    }

    struct StackFrame* then_stack_frame = new_stack_frame(stack_frame);
    for (int i = 0; i < if_statement_node->then_block->statement_count; i++) {
        compile_statement(then_stack_frame, if_statement_node->then_block->statements[i]);
    }
    printf("\tjmp .L%d_end\n", index);
    free(then_stack_frame);

    for (int i = 0; i < if_statement_node->else_if_count; i++) {
        struct ConditionalNode* elseif_conditional_node = if_statement_node->else_if_conditions[i];
        printf(".L%d_elseif_%d:\n", index, i);
        put_value_into_register(elseif_conditional_node->left, stack_frame, "%rax");
        if (elseif_conditional_node->right->type == EXPRESSION_OPERATOR) {
            printf("\tpushq %%rax\n");
        }
        put_value_into_register(elseif_conditional_node->right, stack_frame, "%rdx");
        if (elseif_conditional_node->right->type == EXPRESSION_OPERATOR) {
            printf("\tpopq %%rdx\n");
        }

        printf("\tcmpq %%rdx, %%rax\n");

        const char* jump_instruction = get_jump_instruction(elseif_conditional_node->operator_type);

        if (if_statement_node->else_if_count > i + 1) {
            printf("\t%s .L%d_elseif_%d\n", jump_instruction, index, i+1);
        }
        else if (if_statement_node->else_block) {
            printf("\t%s .L%d_else\n", jump_instruction, index);
        }
        else {
            printf("\t%s .L%d_end\n", jump_instruction, index);
        }


        struct StackFrame* elseif_stack_frame = new_stack_frame(stack_frame);
        for (int j = 0; j < if_statement_node->else_if_blocks[i]->statement_count; j++) {
            compile_statement(elseif_stack_frame, if_statement_node->else_if_blocks[i]->statements[j]);
        }

        printf("\tjmp .L%d_end\n", index);
        free(elseif_stack_frame);
    }

    if (if_statement_node->else_block) {
        printf(".L%d_else:\n", index);
        struct StackFrame* else_stack_frame = new_stack_frame(stack_frame);
        for (int j = 0; j < if_statement_node->else_block->statement_count; j++) {
            compile_statement(else_stack_frame, if_statement_node->else_block->statements[j]);
        }
        printf("\tjmp .L%d_end\n", index);
        free(else_stack_frame);
    }

    printf(".L%d_end:\n", index);
}

void compile_function(struct FunctionNode* function_node, struct StackFrame* stack_frame) {
    const char* name = function_node->name;
    printf("\t.globl %s\n", name);
    printf("%s:\n", name);
    printf("\tpushq %%rbp\n");
    printf("\tmovq %%rsp, %%rbp\n");

    struct StackFrame* function_stack_frame = new_stack_frame(NULL);
    struct TextBuffer* function_text_buffer = new_text_buffer();
    for (int i = 0; i < function_node->parameter_count; i++) {
        struct StackVariable* parameter = &function_node->parameters[i];
        int size = 0;
        if (parameter->type == INT_VARIABLE) {
            size = 8;
        }
        add_variable(function_stack_frame, parameter->name, size, parameter->type, parameter->offset);
    }

    for (int i = 0; i < function_node->body->statement_count; i++) {
        compile_statement(function_text_buffer, function_stack_frame, function_node->body->statements[i]);
    }

    printf("\tleave\n");
    printf("\tret\n");

}

void compile_statement(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstNode* node) {
    if (node->type == STATEMENT_LET) {
        struct LetNode* let_node = (struct LetNode*)node->node;
        compile_let(text_buffer,let_node, stack_frame);
    }
    else if (node->type == STATEMENT_ASSIGN) {
        struct AssignNode* assign_node = (struct AssignNode*)node->node;
        compile_assign(text_buffer,assign_node, stack_frame);
    }
    else if (node->type == STATEMENT_IF) {
        struct IfStatementNode* if_statement_node = (struct IfStatementNode*)node->node;
        compile_if(text_buffer, if_statement_node, stack_frame);
    }
    else if (node->type == STATEMENT_FUNCTION) {
        struct FunctionNode* function_node = (struct FunctionNode*)node->node;
        compile_function(text_buffer, function_node, stack_frame);
    }
    else if (node->type == STATEMENT_RETURN) {
        struct ReturnNode* return_node = (struct ReturnNode*)node->node;
        if (return_node->value->type == EXPRESSION_INT) {
            struct IntNode* int_node = (struct IntNode*)return_node->value->node;

            char buffer[32]; // is this big enough?
            snprintf(buffer, 32, "\tmovq $%d, %%rax\n", int_node->value);  // works for now
            add_to_text_buffer(text_buffer, buffer);
        }
        else if (return_node->value->type == EXPRESSION_OPERATOR) {
            compile_operator_expression(text_buffer, (struct OperatorNode*)return_node->value->node, stack_frame);
        }
        add_to_text_buffer(text_buffer, "\tleave\n");
        add_to_text_buffer(text_buffer, "\tret\n");
    }
}


int main() {

    // generate ast tree (TODO)

    lex_all_tokens();

//TODO: use the global stack frame
    //struct StackFrame* stack_frame = new_stack_frame(NULL);


    printf(".section .text\n");
    printf(".globl main\n");
    printf("main:\n");
    printf("\tpushq %%rbp\n");
    printf("\tmovq %%rsp, %%rbp\n");

    // walk ast tree (TODO)



    while(peek_next_token() && peek_next_token()->type != END) {
        struct AstNode* node = get_statement();
        print_ast_node(node);
        compile_statement(NULL, node);
    }



    printf("\tmovq %d(%%rbp), %%rax\n", stack_frame->stack_size);
    printf("\tleave\n");
    printf("\tret\n");

    free(stack_frame);


    return 0;
}
