#ifndef COMPILER_H
#define COMPILER_H


#include "ast.h"
#include "variable.h"

struct TextBuffer {
    char* buffer;
    int buffer_size;
    int buffer_capacity;
};

extern int rsp_offset;

struct TextBuffer* new_text_buffer();
void add_to_text_buffer(struct TextBuffer* buffer, const char* text);
void terminate_buffer(struct TextBuffer* buffer);

void compile_expression_into_register(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, const char* register_name);
void compile_binary_expression(struct TextBuffer* text_buffer, struct BinaryExpressionNode* binary_expression_node, struct StackFrame* stack_frame);
#endif // COMPILER_H