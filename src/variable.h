#ifndef VARIABLE_H
#define VARIABLE_H

enum VariableType {
    INT_VARIABLE,
    CHAR_VARIABLE,
    BOOL_VARIABLE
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

#endif // VARIABLE_H