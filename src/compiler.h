#ifndef COMPILER_H
#define COMPILER_H


#include "ast.h"
#include "variable.h"

struct StackFrame {
    struct StackVariable* variables;
    int array_count;
    int array_capacity;
    int stack_size;

    struct StackFrame* parent;
};

struct GlobalScope {
    struct GlobalVariable* variables;
    int array_count;
    int array_capacity;
};

struct TextBuffer {
    char* buffer;
    int buffer_size;
    int buffer_capacity;
};

struct TextBuffer* new_text_buffer();
void add_to_text_buffer(struct TextBuffer* buffer, const char* text);

struct StackFrame* new_stack_frame(struct StackFrame* parent);
void add_variable(struct StackFrame* stack_frame, const char* name, int size, enum VariableType type, int offset);
struct StackVariable* get_variable(struct StackFrame* stack_frame, const char* name);
void compile_operator_expression(struct OperatorNode* operator_node, struct StackFrame* stack_frame);
void put_value_into_register(struct AstNode* node, struct StackFrame* stack_frame, const char* register_name);

#endif // COMPILER_H