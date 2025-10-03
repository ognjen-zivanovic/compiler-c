#ifndef VARIABLE_H
#define VARIABLE_H

enum ExpressionType {
    LVALUE,
    RVALUE,
};

enum VariableType {
    UNDEFINED_VARIABLE,
    INT_VARIABLE,
    LONG_VARIABLE,
    CHAR_VARIABLE,
    BOOL_VARIABLE,
    STRING_VARIABLE,
    STRING_BUILDER_VARIABLE,
    STRING_LITERAL_VARIABLE,
    PTR_VARIABLE,
    VOID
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
    int stack_size; // TODO: add total and local stack size

    struct StackFrame* parent;
};
struct GlobalScope {
    struct GlobalVariable* variables;
    int array_count;
    int array_capacity;
};

extern struct GlobalScope* global_scope;

struct StackFrame* new_stack_frame(struct StackFrame* parent);
struct StackVariable* add_variable(struct StackFrame* stack_frame, const char* name, enum VariableType type, int offset);
struct StackVariable* get_variable(struct StackFrame* stack_frame, const char* name);

struct GlobalScope* new_global_scope();
void add_global_variable(struct GlobalScope* global_scope, const char* name, void* value, enum VariableType type);
struct GlobalVariable* get_global_variable(struct GlobalScope* global_scope, const char* name);

int get_size(enum VariableType type);
char get_word_size(int size);

struct StructDefinition {
    const char* name;
    int size;
    enum VariableType type;
    struct StructMember* members;
    int member_count;
    int member_capacity;
};

struct StructMember {
    const char* name;
    int offset;
    enum VariableType type;
};

struct StructRegistry {
    struct StructDefinition* definitions;
    int definition_count;
    int definition_capacity;
};

extern struct StructRegistry* struct_registry;

void add_member(struct StructDefinition* struct_definition, const char* name, enum VariableType type);
struct StructMember* get_struct_member(struct StructDefinition* struct_definition, const char* name);
struct StructDefinition* add_struct(struct StructRegistry* struct_registry);
struct StructDefinition* get_struct(struct StructRegistry* struct_registry, const char* name);
struct StructDefinition* get_struct_with_index(struct StructRegistry* struct_registry, int index);

const char* debug_variable_type_name(enum VariableType type);

enum VariableType to_pointer(enum VariableType type);
enum VariableType to_array(enum VariableType type);
enum VariableType to_const (enum VariableType type);

bool is_struct(enum VariableType type);
bool is_pointer(enum VariableType type);
bool is_array(enum VariableType type);
bool is_const(enum VariableType type);

enum VariableType dereference_type(enum VariableType type);
enum VariableType get_underlying_type(enum VariableType type);

#endif // VARIABLE_H