#ifndef VARIABLE_H
#define VARIABLE_H

enum VariableType {
    INT_VARIABLE,
    CHAR_VARIABLE,
    BOOL_VARIABLE,
    STRING_VARIABLE,
};

struct StackVariable {
    const char* name;
    int offset;
    enum VariableType type;
};

struct GlobalVariable {
    const char* name;
    void* value;
    enum VariableType type;
};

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

extern struct GlobalScope* global_scope;

struct StackFrame* new_stack_frame(struct StackFrame* parent);
void add_variable(struct StackFrame* stack_frame, const char* name, int size, enum VariableType type, int offset);
struct StackVariable* get_variable(struct StackFrame* stack_frame, const char* name);

struct GlobalScope* new_global_scope();
void add_global_variable(struct GlobalScope* global_scope, const char* name, void* value, enum VariableType type);
struct GlobalVariable* get_global_variable(struct GlobalScope* global_scope, const char* name);



#endif // VARIABLE_H