#ifndef COMPILER_H
#define COMPILER_H

#include "ast.h"


struct StackVariable {
    char* name;
    int offset;
};

struct StackFrame {
    struct StackVariable* variables;
    int array_count;
    int array_capacity;
    int stack_size;
};


void compile_operator_expression(struct OperatorNode* operator_node, struct StackFrame* stack_frame);

#endif // COMPILER_H