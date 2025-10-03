#include "variable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


struct GlobalScope* global_scope = NULL;

void add_global_variable(struct GlobalScope* global_scope, const char* name, void* value, enum VariableType type) {
    //fprintf(stderr, "\x1b[32mAdding global variable named %s with type %s\x1b[0m\n", name, debug_variable_type_name(type));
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

struct StackVariable* add_variable(struct StackFrame* stack_frame, const char* name, enum VariableType type, int offset) {
    int size = get_size(type);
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

    return &stack_frame->variables[stack_frame->array_count - 1];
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

int get_size(enum VariableType type) {
    if (is_const(type)) {
        return get_size(type ^ (1 << 24)); // TODO: remove hard coded 24
    }
    if (is_pointer(type)) {
        return 8;
    }
    if (is_array(type)) {
        return 8;
    }
    if (is_struct(type)) {
        struct StructDefinition* struct_definition = get_struct_with_index(struct_registry, type ^ (1 << 7));
        return struct_definition->size;
    }
    switch (type) {
    case INT_VARIABLE:
        return 4;
    case LONG_VARIABLE:
        return 8;
    case CHAR_VARIABLE:
        return 1;
    case BOOL_VARIABLE:
        return 1;
    case STRING_VARIABLE:
        return 8;
    case STRING_LITERAL_VARIABLE:
        return 8;
    case STRING_BUILDER_VARIABLE:
        return 8;
    case PTR_VARIABLE:
        return 8;
    default:
        fprintf(stderr, "Get size: Unknown type %d\n", type);
        fprintf(stderr, "Get size: Unknown type %s\n", debug_variable_type_name(type));
        int* a = NULL;
        *a = 5;
        exit(1);
    }
}

char get_word_size(int size) {
    if (size == 1) {
        return 'b';
    }
    else if (size == 4) {
        return 'l';
    }
    else if (size == 8) {
        return 'q';
    }
    else {
        fprintf(stderr, "Unknown size %d\n", size);
        exit(1);
    }
}

struct StructRegistry* struct_registry = NULL;
void add_member(struct StructDefinition* struct_definition, const char* name, enum VariableType type) {
    if (struct_definition->member_count == struct_definition->member_capacity) {
        struct_definition->member_capacity *= 2;
        if (struct_definition->member_capacity == 0) {
            struct_definition->member_capacity = 1;
        }
        struct_definition->members = realloc(struct_definition->members, struct_definition->member_capacity * sizeof(struct StructMember));
    }
    struct_definition->members[struct_definition->member_count].name = name;
    struct_definition->members[struct_definition->member_count].type = type;
    struct_definition->members[struct_definition->member_count].offset = struct_definition->size;
    struct_definition->size += get_size(type);
    struct_definition->member_count++;
}

struct StructMember* get_struct_member(struct StructDefinition* struct_definition, const char* name) {
    for (int i = 0; i < struct_definition->member_count; i++) {
        if (strcmp(struct_definition->members[i].name, name) == 0) {
            return &struct_definition->members[i];
        }
    }
    fprintf(stderr, "Struct member %s not found\n", name);
    exit(1);
}

struct StructDefinition* add_struct(struct StructRegistry* struct_registry) {
    if (struct_registry->definition_count == struct_registry->definition_capacity) {
        struct_registry->definition_capacity *= 2;
        if (struct_registry->definition_capacity == 0) {
            struct_registry->definition_capacity = 1;
        }
        struct_registry->definitions = realloc(struct_registry->definitions, struct_registry->definition_capacity * sizeof(struct StructDefinition));
    }
    struct StructDefinition* struct_definition = &struct_registry->definitions[struct_registry->definition_count];
    memset(struct_definition, 0, sizeof(struct StructDefinition));
    struct_definition->type = (1 << 7) | (struct_registry->definition_count);
    struct_registry->definition_count++;
    return struct_definition;
}

struct StructDefinition* get_struct(struct StructRegistry* struct_registry, const char* name) {
    for (int i = 0; i < struct_registry->definition_count; i++) {
        if (strcmp(struct_registry->definitions[i].name, name) == 0) {
            return &struct_registry->definitions[i];
        }
    }
    fprintf(stderr, "Struct %s not found\n", name);
    exit(1);
}
struct StructDefinition* get_struct_with_index(struct StructRegistry* struct_registry, int index) {
    if (index >= struct_registry->definition_count) {
        fprintf(stderr, "Struct index %d out of bounds\n", index);
        int* a = NULL;
        *a = 5;
        exit(1);
    }
    return &struct_registry->definitions[index];
}

const char* debug_variable_non_pointer_type_name(enum VariableType type) {
    if (is_struct(type)) {
        struct StructDefinition* struct_definition = get_struct_with_index(struct_registry, type ^ (1 << 7));
        return struct_definition->name;
    }
    switch (type) {
    case INT_VARIABLE:
        return "int";
    case LONG_VARIABLE:
        return "long";
    case CHAR_VARIABLE:
        return "char";
    case STRING_VARIABLE:
        return "string";
    case STRING_LITERAL_VARIABLE:
        return "string literal";
    case STRING_BUILDER_VARIABLE:
        return "string builder";
    case BOOL_VARIABLE:
        return "bool";
    case VOID:
        return "void";
    case PTR_VARIABLE:
        return "ptr";
    default:
        return "UNKNOWN";
    }
}

const char* debug_variable_type_name(enum VariableType type) {
    if (is_const(type)) {
        char *buffer = (char*)malloc(32);
        enum VariableType non_const_type = type ^ (1 << 24);
        snprintf(buffer, 128, "%s const", debug_variable_type_name(non_const_type));
        return buffer;
    }
    if (is_pointer(type)) {
        char* buffer = (char*)malloc(32);
        enum VariableType non_pointer_type = dereference_type(type);
        //fprintf(stderr, "NON POINTER TYPE: %s\n", debug_variable_type_name(non_pointer_type));
        snprintf(buffer, 128, "%s*", debug_variable_type_name(non_pointer_type));
        return buffer;
    }
    else if (is_array(type)) {
        char* buffer = (char*)malloc(32);
        enum VariableType non_pointer_type = dereference_type(dereference_type(type));
        //fprintf(stderr, "NON ARRAY TYPE: %s\n", debug_variable_type_name(non_pointer_type));
        snprintf(buffer, 128, "%s[]", debug_variable_type_name(non_pointer_type));
        return buffer;
    }

    return debug_variable_non_pointer_type_name(type);
}

enum VariableType set_bits(enum VariableType type, int pointer_bit, int array_bit, int const_bit) {
    int type_bits = type & ((1 << 8) - 1);
    type >>= 8;
    int array_bits = type & ((1 << 8) - 1);
    type >>= 8;
    int pointer_bits = type & ((1 << 8) - 1);

    pointer_bits <<= 1;
    array_bits <<= 1;
    if (pointer_bits > 256) {
        fprintf(stderr, "Too many levels of pointers\n");
        exit(1);
    }
    if (array_bits > 256) {
        fprintf(stderr, "Too many levels of arrays\n");
        exit(1);
    }
    array_bits |= array_bit;
    pointer_bits |= pointer_bit;
    //fprintf(stderr, "TYPE BITS: %d\n", type_bits);
    //fprintf(stderr, "ARRAY BITS: %d\n", array_bits);
    //fprintf(stderr, "POINTER BITS: %d\n", pointer_bits);
    return (const_bit << 24) | (pointer_bits << 16) | (array_bits << 8) | type_bits;
}
enum VariableType to_pointer(enum VariableType type) {
    return set_bits(type, 1, 0, 0);
}
enum VariableType to_array(enum VariableType type) {
    return set_bits(type, 0, 1, 0);
}
enum VariableType to_const (enum VariableType type) {
    return set_bits(type, 0, 0, 1);
}
bool is_struct(enum VariableType type) {
    return (type & (1 << 7)) != 0;
}
bool is_array(enum VariableType type) {
    return (type & (1 << 8)) != 0;
}
bool is_pointer(enum VariableType type) {
    return (type & (1 << 16)) != 0;
}
bool is_const(enum VariableType type) {
    return (type & (1 << 24)) != 0;
}

enum VariableType dereference_type(enum VariableType type) {
    int type_bits = type & ((1 << 8) - 1);
    type >>= 8;
    int array_bits = type & ((1 << 8) - 1);
    type >>= 8;
    int pointer_bits = type & ((1 << 8) - 1);

    //fprintf(stderr, "Type bits: %d\n", type_bits);
    //fprintf(stderr, "Array bits: %d\n", array_bits);
    //fprintf(stderr, "Pointer bits: %d\n", pointer_bits);

    if ((array_bits & 1) != 0) {
        array_bits &= ~1;
        pointer_bits |= 1;
    }
    else {
        pointer_bits >>= 1;
        array_bits >>= 1;
    }
    enum VariableType result = (pointer_bits << 16) | (array_bits << 8) | type_bits;
    //fprintf(stderr, "Dereferenced type is %s\n", debug_variable_type_name(result));
    return result;
}

enum VariableType get_underlying_type(enum VariableType type) { // TODO: find better name
    // remove const 
    type = type & (~(1 << 24));
    // if array, change to pointer
    if (is_array(type)) {
        type = dereference_type(type);
        type = to_pointer(type);
    }
    if (type == STRING_VARIABLE || type == STRING_LITERAL_VARIABLE || type == STRING_BUILDER_VARIABLE) {
        type = CHAR_VARIABLE;
        type = to_pointer(type);
    }
    return type;
}