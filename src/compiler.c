#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "compiler.h"

int rsp_offset = 0;

void compile_expression_into_register(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, const char* register_name) {

    if (node->type == EXPRESSION_INT) {
        char buffer[128];
        snprintf(buffer, 128, "\tmovq $%d, %s\n", ((struct IntNode*)node->node)->value, register_name);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (node->type == EXPRESSION_VARIABLE) {
        const char* name = ((struct VariableNode*)node->node)->name;
        struct StackVariable* variable = get_variable(stack_frame, name);
        if (variable != NULL) {
            char buffer[128];
            snprintf(buffer, 128, "\tmovq %d(%%rbp), %s\n", variable->offset, register_name);
            add_to_text_buffer(text_buffer, buffer);
        }
        else {
            struct GlobalVariable* global_variable = get_global_variable(global_scope, name);
            if (global_variable != NULL) {
                char buffer1[128];
                snprintf(buffer1, 128, "\tleaq .%s(%%rip), %%rax\n", global_variable->name);
                add_to_text_buffer(text_buffer, buffer1);
                char buffer2[128];
                snprintf(buffer2, 128, "\tmovq %%rax, %s\n", register_name);
                add_to_text_buffer(text_buffer, buffer2); // TODO: optimize this into one snprintf
            }
            else {
                fprintf(stderr, "Variable %s not found\n", name);
                exit(1);
            }
        }
    }
    else if (node->type == EXPRESSION_BINARY) {
        compile_binary_expression(text_buffer,(struct BinaryExpressionNode*)node->node, stack_frame);
        add_to_text_buffer(text_buffer, "\tmovq %%rax, ");
        add_to_text_buffer(text_buffer, register_name);
        add_to_text_buffer(text_buffer, "\n");
    }
    else if (node->type == EXPRESSION_STRING) {
        struct StringNode* string_node = (struct StringNode*)node->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, string_node->name);
        char buffer[128];
        snprintf(buffer, 128, "\tleaq .%s(%%rip), %%rax\n", global_variable->name);
        add_to_text_buffer(text_buffer, buffer);
        char buffer2[128];
        snprintf(buffer2, 128, "\tmovq %%rax, %s\n", register_name);
        add_to_text_buffer(text_buffer, buffer2); // TODO: optimize this into one snprintf
    }
    else if (node->type == EXPRESSION_FUNCTION_CALL) {
        struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)node->node;
        for (int i = 0; i < function_call_node->argument_count; i++) {
            struct AstNode* argument = function_call_node->arguments[i];
            compile_expression_into_register(text_buffer, argument, stack_frame, "%rax");
            add_to_text_buffer(text_buffer, "\tpushq %rax\n");
            rsp_offset -= 8;
        }
        char buffer[128];
        snprintf(buffer, 128, "\tcall %s\n", function_call_node->name);
        rsp_offset -= 8;
        add_to_text_buffer(text_buffer, buffer);


        char buffer2[128];
        snprintf(buffer2, 128, "\tmovq %%rax, %s\n", register_name);
        add_to_text_buffer(text_buffer, buffer2); // TODO: optimize this into one snprintf

        for (int i = 0; i < function_call_node->argument_count; i++) {
            //add_to_text_buffer(text_buffer, "\tpopq %rax\n");
            add_to_text_buffer(text_buffer, "\taddq $8, %rsp\n");
            rsp_offset += 8;
        }
    }
}

void compile_binary_expression(struct TextBuffer* text_buffer, struct BinaryExpressionNode* binary_expression_node, struct StackFrame* stack_frame) {
    compile_expression_into_register(text_buffer, binary_expression_node->left, stack_frame, "%rax");
    // TODO: fix this for the case where left is an expression and on the right its not
    if (binary_expression_node->right->type == EXPRESSION_BINARY || binary_expression_node->right->type == EXPRESSION_FUNCTION_CALL) {
        add_to_text_buffer(text_buffer, "\tpushq %rax\n");
        rsp_offset -= 8;
    }

    compile_expression_into_register(text_buffer, binary_expression_node->right, stack_frame, "%rdx");

    if (binary_expression_node->right->type == EXPRESSION_BINARY || binary_expression_node->right->type == EXPRESSION_FUNCTION_CALL) {
        add_to_text_buffer(text_buffer, "\tpopq %rax\n");
        rsp_offset += 8;
    }


    if (binary_expression_node->binary_expression_type == PLUS) {
        add_to_text_buffer(text_buffer, "\taddq %rdx, %rax\n");
    }
    else if (binary_expression_node->binary_expression_type == MINUS) {
        add_to_text_buffer(text_buffer, "\tsubq %rdx, %rax\n");
    }
    else if (binary_expression_node->binary_expression_type == ASTERISK) {
        add_to_text_buffer(text_buffer, "\timulq %rdx, %rax\n");
    }
    else if (binary_expression_node->binary_expression_type == SLASH) {
        add_to_text_buffer(text_buffer, "\tmovq %rdx, %rbx\n");
        add_to_text_buffer(text_buffer, "\tcqo\n");
        add_to_text_buffer(text_buffer, "\tidivq %rbx\n");
    }
}


struct TextBuffer* new_text_buffer() {
    struct TextBuffer* buffer = malloc(sizeof(struct TextBuffer));
    memset(buffer, 0, sizeof(struct TextBuffer));
    buffer->buffer_size = 0;
    buffer->buffer_capacity = 1024;
    buffer->buffer = malloc(buffer->buffer_capacity);
    return buffer;
}

void add_to_text_buffer(struct TextBuffer* buffer, const char* text) {
    int text_length = strlen(text);
    if (buffer->buffer_size + text_length + 1 >= buffer->buffer_capacity) { // +1 for null terminator
        buffer->buffer_capacity *= 2;
        if (buffer->buffer_capacity == 0) {
            buffer->buffer_capacity = 1;
        }
        buffer->buffer = realloc(buffer->buffer, buffer->buffer_capacity);
    }
    memcpy(buffer->buffer + buffer->buffer_size, text, text_length);
    buffer->buffer_size += text_length;
}

void terminate_buffer(struct TextBuffer* buffer) {
    buffer->buffer[buffer->buffer_size] = '\0';
}


