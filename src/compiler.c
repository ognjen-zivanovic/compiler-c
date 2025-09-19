#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "compiler.h"

struct StackFrame* new_stack_frame(struct StackFrame* parent) {
    struct StackFrame* stack_frame = malloc(sizeof(struct StackFrame));
    memset(stack_frame, 0, sizeof(struct StackFrame));
    stack_frame->parent = parent;
    if (parent)
        stack_frame->stack_size = parent->stack_size;
    return stack_frame;
}

void add_variable(struct StackFrame* stack_frame, const char* name, int size, enum VariableType type, int offset) {
    stack_frame->stack_size -= size;
    if (stack_frame->array_count == stack_frame->array_capacity) {
        stack_frame->array_capacity *= 2;
        if (stack_frame->array_capacity == 0) {
            stack_frame->array_capacity = 1;
        }
        stack_frame->variables = realloc(stack_frame->variables, stack_frame->array_capacity * sizeof(struct StackVariable));
    }
    stack_frame->variables[stack_frame->array_count].name = name;
    if (offset < 0)
        stack_frame->variables[stack_frame->array_count].offset = stack_frame->stack_size;
    else
        stack_frame->variables[stack_frame->array_count].offset = offset;
    stack_frame->variables[stack_frame->array_count].type = type;
    stack_frame->array_count++;
}

struct StackVariable* get_variable(struct StackFrame* stack_frame, const char* name) {
    for (int i = 0; i < stack_frame->array_count; i++) {
        if (strcmp(name, stack_frame->variables[i].name) == 0) {
            return &stack_frame->variables[i];
        }
    }

    if (stack_frame->parent) {
        return get_variable(stack_frame->parent, name);
    }
    return NULL;
}

void put_value_into_register(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, const char* register_name) {
    if (node->type == EXPRESSION_INT) {
        char buffer[128];
        snprintf(buffer, 128, "\tmovq $%d, %s\n", ((struct IntNode*)node->node)->value, register_name);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (node->type == EXPRESSION_VARIABLE) {
        const char* name = ((struct VariableNode*)node->node)->name;
        char buffer[128]; 
        snprintf(buffer, 128, "\tmovq %d(%%rbp), %s\n", get_variable(stack_frame, name)->offset, register_name);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (node->type == EXPRESSION_OPERATOR) {
        compile_operator_expression((struct OperatorNode*)node->node, stack_frame);
    }
}

void compile_operator_expression(struct TextBuffer* text_buffer, struct OperatorNode* operator_node, struct StackFrame* stack_frame) {
    put_value_into_register(operator_node->left, stack_frame, "%rax");
    // TODO: fix this for the case where left is an expression and on the right its not
    if (operator_node->right->type == EXPRESSION_OPERATOR) {
        add_to_text_buffer(text_buffer, "\tpushq %%rax\n");
    }

    put_value_into_register(operator_node->right, stack_frame, "%rdx");

    if (operator_node->right->type == EXPRESSION_OPERATOR) {
        add_to_text_buffer(text_buffer, "\tpopq %%rdx\n");
    }


    if (operator_node->operator_type == PLUS) {
        add_to_text_buffer(text_buffer, "\taddq %%rdx, %%rax\n");
    }
    else if (operator_node->operator_type == MINUS) {
        add_to_text_buffer(text_buffer, "\tsubq %%rdx, %%rax\n");
    }
    else if (operator_node->operator_type == ASTERISK) {
        add_to_text_buffer(text_buffer, "\timulq %%rdx, %%rax\n");
    }
    else if (operator_node->operator_type == SLASH) {
        add_to_text_buffer(text_buffer, "\tmovq %%rdx, %%rbx\n");
        add_to_text_buffer(text_buffer, "\tcqo\n");
        add_to_text_buffer(text_buffer, "\tidivq %%rbx\n");
    }
}




struct TextBuffer* new_text_buffer() {
    struct TextBuffer* buffer = malloc(sizeof(struct TextBuffer));
    memset(buffer, 0, sizeof(struct TextBuffer));
    buffer->buffer_size = 1024;
    buffer->buffer_capacity = 1024;
    buffer->buffer = malloc(buffer->buffer_size);
    return buffer;
}

void add_to_text_buffer(struct TextBuffer* buffer, const char* text) {
    int text_length = strlen(text);
    if (buffer->buffer_size + text_length >= buffer->buffer_capacity) {
        buffer->buffer_capacity *= 2;
        if (buffer->buffer_capacity == 0) {
            buffer->buffer_capacity = 1;
        }
        buffer->buffer = realloc(buffer->buffer, buffer->buffer_capacity);
    }
    memcpy(buffer->buffer + buffer->buffer_size, text, text_length);
    buffer->buffer_size += text_length;
}