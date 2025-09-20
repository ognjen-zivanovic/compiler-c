#include "variable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


struct GlobalScope* global_scope = NULL;

void add_global_variable(struct GlobalScope* global_scope, const char* name, void* value, enum VariableType type) {
    if (global_scope->array_count == global_scope->array_capacity) {
        global_scope->array_capacity *= 2;
        if (global_scope->array_capacity == 0) {
            global_scope->array_capacity = 1;
        }
        global_scope->variables = realloc(global_scope->variables, global_scope->array_capacity * sizeof(struct GlobalVariable));
    }
    global_scope->variables[global_scope->array_count].name = name;
    global_scope->variables[global_scope->array_count].value = value;
    global_scope->variables[global_scope->array_count].type = type;
    global_scope->array_count++;
}

struct GlobalVariable* get_global_variable(struct GlobalScope* global_scope, const char* name) {
    for (int i = 0; i < global_scope->array_count; i++) {
        if (strcmp(name, global_scope->variables[i].name) == 0) {
            return &global_scope->variables[i];
        }
    }

    return NULL;
}

struct GlobalScope* new_global_scope() {
    struct GlobalScope* global_scope = malloc(sizeof(struct GlobalScope));
    memset(global_scope, 0, sizeof(struct GlobalScope));
    return global_scope;
}


struct StackFrame* new_stack_frame(struct StackFrame* parent) {
    struct StackFrame* stack_frame = malloc(sizeof(struct StackFrame));
    memset(stack_frame, 0, sizeof(struct StackFrame));
    stack_frame->parent = parent;
    if (parent)
        stack_frame->stack_size = parent->stack_size;
    return stack_frame;
}

void add_variable(struct StackFrame* stack_frame, const char* name, int size, enum VariableType type, int offset) {
    if (offset == 0) { // maybe? <=
        stack_frame->stack_size -= size;
    }
    if (stack_frame->array_count == stack_frame->array_capacity) {
        stack_frame->array_capacity *= 2;
        if (stack_frame->array_capacity == 0) {
            stack_frame->array_capacity = 1;
        }
        stack_frame->variables = realloc(stack_frame->variables, stack_frame->array_capacity * sizeof(struct StackVariable));
    }
    stack_frame->variables[stack_frame->array_count].name = name;
    if (offset == 0)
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