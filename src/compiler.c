#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "compiler.h"

int rsp_offset = 0;

enum VariableType compile_expression_into_register(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, char reg, enum ExpressionType type) {
    if (node->type == EXPRESSION_INT) {
        if (type == LVALUE) fprintf(stderr, "Int expression is not allowed as lvalue\n");
        const char* register_name = get_register_for_type(reg, INT_VARIABLE);
        char buffer[128];
        snprintf(buffer, 128, "\tmovl $%d, %s\n", ((struct IntNode*)node->node)->value, register_name);
        add_to_text_buffer(text_buffer, buffer);
        return INT_VARIABLE;
    }
    else if (node->type == EXPRESSION_VARIABLE) {
        const char* name = ((struct VariableNode*)node->node)->name;
        struct StackVariable* variable;
        if (stack_frame && (variable = get_variable(stack_frame, name))) {
            enum VariableType variable_type = variable->type;
            if (type == LVALUE) variable_type = to_pointer(variable_type);
            const char* register_name = get_register_for_type(reg, variable_type);
            char buffer[128];
            char word_size = get_word_size(get_size(variable_type));
            if (type == RVALUE) {
                snprintf(buffer, 128, "\tmov%c %d(%%rbp), %s\n", word_size, variable->offset, register_name);
            }
            else if (type == LVALUE) {
                snprintf(buffer, 128, "\tlea%c %d(%%rbp), %s\n", word_size, variable->offset, register_name);
            }
            add_to_text_buffer(text_buffer, buffer);
            return variable_type;
        }
        else {
            struct GlobalVariable* global_variable = get_global_variable(global_scope, name);
            if (global_variable != NULL) {
                enum VariableType variable_type = global_variable->type;
                if (type == LVALUE) variable_type = to_pointer(variable_type);
                const char* register_name = get_register_for_type(reg, variable_type);
                char buffer1[128];
                char word_size = get_word_size(get_size(variable_type));
                if (type == RVALUE) {
                    if (is_const(variable_type)) {
                        variable_type = variable_type ^ (1 << 24); // TODO: remove hard coded 24

                        if (variable_type == INT_VARIABLE) {
                            snprintf(buffer1, 128, "\tmovl $%d, %s\n", *(int*)global_variable->value, register_name);
                        }
                        else if (variable_type == LONG_VARIABLE) {
                            snprintf(buffer1, 128, "\tmovq $%ld, %s\n", *(long*)global_variable->value, register_name);
                        }
                        else {
                            fprintf(stderr, "Unknown const variable type %s\n", debug_variable_type_name(variable_type));
                            exit(1);
                        }
                    }
                    else {
                        snprintf(buffer1, 128, "\tmov%c .%s, %s\n", word_size, global_variable->name, register_name);
                    }
                }
                else if (type == LVALUE) {
                    if (is_const(variable_type)) {
                        fprintf(stderr, "Const variables cannot be lvalues\n");
                        exit(1);
                    }
                    snprintf(buffer1, 128, "\tlea%c .%s, %s\n", word_size, global_variable->name, register_name);
                }
                add_to_text_buffer(text_buffer, buffer1);
            }
            else {
                fprintf(stderr, "Global Variable %s not found\n", name);
                exit(1);
            }
            return global_variable->type;
        }
    }
    else if (node->type == EXPRESSION_BINARY) {
        if (type == LVALUE) fprintf(stderr, "Binary expression is not allowed as lvalue\n");
        enum VariableType expression_type = compile_binary_expression(text_buffer,(struct BinaryExpressionNode*)node->node, stack_frame);
        const char* register_name = get_register_for_type(reg, expression_type);
        char buffer[128];
        snprintf(buffer, 128, "\tmov%c %s, %s\n", get_word_size(get_size(expression_type)), get_register_for_type('a', expression_type),register_name);
        add_to_text_buffer(text_buffer, buffer);
        return expression_type;
    }
    else if (node->type == EXPRESSION_UNARY) {
        enum VariableType expression_type = compile_unary_expression(text_buffer,(struct UnaryExpressionNode*)node->node, stack_frame, type);
        const char* register_name = get_register_for_type(reg, expression_type);
        char buffer[128];
        snprintf(buffer, 128, "\tmov%c %s, %s\n", get_word_size(get_size(expression_type)), get_register_for_type('a', expression_type),register_name);
        add_to_text_buffer(text_buffer, buffer);
        return expression_type;
    }
    else if (node->type == EXPRESSION_STRING_LITERAL) {
        if (type == LVALUE) fprintf(stderr, "String literal is not allowed as lvalue\n");
        struct StringLiteralNode* string_node = (struct StringLiteralNode*)node->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, string_node->name);
        const char* register_name = get_register_for_type(reg, global_variable->type);
        char buffer[128];
        snprintf(buffer, 128, "\tleaq .%s(%%rip), %s\n", global_variable->name, register_name);
        add_to_text_buffer(text_buffer, buffer);
        return global_variable->type;
    }
    else if (node->type == EXPRESSION_CHAR) {
        if (type == LVALUE) fprintf(stderr, "Char is not allowed as lvalue\n");
        struct CharNode* char_node = (struct CharNode*)node->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, char_node->name);
        const char* register_name = get_register_for_type(reg, global_variable->type);
        char buffer[128];
        snprintf(buffer, 128, "\tmovb .%s, %s\n", global_variable->name, register_name);
        add_to_text_buffer(text_buffer, buffer);
        return global_variable->type;
    }
    else if (node->type == EXPRESSION_FUNCTION_CALL) {
        if (type == LVALUE) fprintf(stderr, "Function call is not allowed as lvalue\n"); // TODO: maybe
        struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)node->node;
        enum VariableType return_type = compile_function_call(function_call_node, text_buffer, stack_frame);
        if (return_type == VOID) {
            fprintf(stderr, "Can't assign to void\n");
            exit(1);
        }
        char buffer[128];

        const char* register_name = get_register_for_type(reg, return_type);

        snprintf(buffer, 128, "\tmov%c %s, %s\n", get_word_size(get_size(return_type)), get_register_for_type('a', return_type),register_name);
        add_to_text_buffer(text_buffer, buffer);
        return return_type;
    }
    else if (node->type == EXPRESSION_NEW) {
        if (type == LVALUE) fprintf(stderr, "New is not allowed as lvalue\n");
        struct NewNode* new_node = (struct NewNode*)node->node;
        enum VariableType type = new_node->type;
        fprintf(stderr, "STACK ALIGNMENT IS: %d\n", rsp_offset);
        // TODO TODO TODO: align the stack
        char buffer[128];
        snprintf(buffer, 128, "\tmovq $%d, %%rdi\n", get_size(type));
        add_to_text_buffer(text_buffer, buffer);
        snprintf(buffer, 128, "\tcall malloc\n");
        add_to_text_buffer(text_buffer, buffer);
        type = to_pointer(type);
        snprintf(buffer, 128, "\tmovq %%rax, %s\n", get_register_for_type(reg, type));
        add_to_text_buffer(text_buffer, buffer);
        return type;
    }
    else if (node->type == EXPRESSION_ARROW) {
        struct ArrowNode* arrow_node = (struct ArrowNode*)node->node;
        enum VariableType left_type = compile_expression_into_register(text_buffer, arrow_node->left, stack_frame, 'a', RVALUE);
        const char* pointer_register_name = get_register_for_type('a', left_type);
        if (!is_pointer(left_type)) {
            fprintf(stderr, "Expected pointer type, got %s\n", debug_variable_type_name(left_type));
            exit(1);
        }
        fprintf(stderr, "LEFT TYPE: %s\n", debug_variable_type_name(left_type));
        left_type = dereference_type(left_type);
        fprintf(stderr, "LEFT TYPE after dereference: %s\n", debug_variable_type_name(left_type));
        if (!(!is_pointer(left_type) && !is_array(left_type) && is_struct(left_type))) {
            fprintf(stderr, "Expected struct type, got %s\n", debug_variable_type_name(left_type));
            exit(1);
        }
        struct StructDefinition* struct_definition = get_struct_with_index(struct_registry, left_type ^ (1 << 7)); // TODO: maybe just use the type directly, or maybe use a function
        struct StructMember* member = get_struct_member(struct_definition, ((struct StructMemberNode*)arrow_node->member->node)->name);
        enum VariableType member_type = member->type;
        if (type == LVALUE) member_type = to_pointer(member_type); // TODO: add multiple dereference levels
        int member_offset = member->offset;

        const char* register_name = get_register_for_type(reg, member_type);
        char word_size = get_word_size(get_size(member_type));
        char buffer[128];
        if (type == RVALUE) {
            snprintf(buffer, 128, "\tmov%c %d(%s), %s\n", word_size, member_offset, pointer_register_name, register_name);
        } else if (type == LVALUE) {
            snprintf(buffer, 128, "\tlea%c %d(%s), %s\n", word_size, member_offset, pointer_register_name, register_name);
        }
        add_to_text_buffer(text_buffer, buffer);
        return member_type;
    }

    fprintf(stderr, "Unknown expression type %d\n", node->type);
    return VOID;
}

enum VariableType compile_unary_expression(struct TextBuffer* text_buffer, struct UnaryExpressionNode* unary_expression_node, struct StackFrame* stack_frame, enum ExpressionType type) {
    enum VariableType value_type = compile_expression_into_register(text_buffer, unary_expression_node->value, stack_frame, 'a', RVALUE);
    const char* pointer_register_name = get_register_for_type('a', value_type);


    if (unary_expression_node->unary_expression_type == ASTERISK && type == RVALUE) {
        if (!is_pointer(value_type)) {
            fprintf(stderr, "Unary * must have a pointer as a type\n");
        }
        value_type = dereference_type(value_type);
    }
    const char* register_name = get_register_for_type('a', value_type);
    char word_size = get_word_size(get_size(value_type));

    char buffer[128];
    switch (unary_expression_node->unary_expression_type) {
    case MINUS:
        if (type == LVALUE) fprintf(stderr, "Unary minus is not allowed as lvalue\n");
        snprintf(buffer, 128, "\tneg %s\n", register_name);
        add_to_text_buffer(text_buffer, buffer);
        break;
    case PLUS:
        if (type == LVALUE) fprintf(stderr, "Unary plus is not allowed as lvalue\n");
        // does nothing
        break;
    case ASTERISK:
        if (type == RVALUE) {
            snprintf(buffer, 128, "\tmov%c (%s), %s\n", word_size, pointer_register_name, register_name);
        }
        else if (type == LVALUE) {
            snprintf(buffer, 128, "\tlea%c (%s), %s\n", word_size, pointer_register_name, register_name); // TODO: is lea (%s) the same as mov %s? is lea needed here, because we dereference and then instanyly reference the pointer
        }
        add_to_text_buffer(text_buffer, buffer);
        break;
    default:
        fprintf(stderr, "Unknown unary expression type %s\n", debug_token_type_name(unary_expression_node->unary_expression_type));
        exit(1);
    }

    return value_type;
}

int string_builder_index = 0;
int get_string_builder_index() {
    return ++string_builder_index;
}

void compile_string_into_builder(struct TextBuffer* text_buffer) {
    int index = get_string_builder_index();

    int alignment_offset = ((rsp_offset % 16) + 16) % 16;
    if (alignment_offset != 0) {
        char align_buf[64];
        snprintf(align_buf, 64, "\tsubq $%d, %%rsp\n", alignment_offset);
        add_to_text_buffer(text_buffer, align_buf);
        rsp_offset -= alignment_offset;
    }
    char buffer[128];
    // get input length into %rbx
    add_to_text_buffer(text_buffer, "\tmovq %r12, %rdi\n");
    add_to_text_buffer(text_buffer, "\tcall strlen\n");
    add_to_text_buffer(text_buffer, "\tmovq %rax, %rbx\n");

    // need = len + in_len + 1  -> %rax
    add_to_text_buffer(text_buffer, "\tmovq %r14, %rax\n");
    add_to_text_buffer(text_buffer, "\taddq %rbx, %rax\n");
    add_to_text_buffer(text_buffer, "\tincq %rax\n");

    // if need <= cap (%r13) skip grow
    add_to_text_buffer(text_buffer, "\tcmpq %r13, %rax\n");
    snprintf(buffer, 128, "\tjbe .L%d_after_grow\n", index);
    add_to_text_buffer(text_buffer, buffer);

    // grow: compute new_cap by doubling r13 until >= need (uses rdi as new_cap temp)
    snprintf(buffer, 128, ".L%d_grow:\n", index);
    add_to_text_buffer(text_buffer, buffer);
    add_to_text_buffer(text_buffer, "\taddq %r13, %r13\n");        // new_cap = cap*2
    add_to_text_buffer(text_buffer, "\tcmpq %rax, %r13\n");
    snprintf(buffer, 128, "\tjb .L%d_grow\n", index);
    add_to_text_buffer(text_buffer, buffer);


    // realloc(ptr=%r11, size=new_cap)
    add_to_text_buffer(text_buffer, "\tmovq %r13, %rsi\n");        // size
    add_to_text_buffer(text_buffer, "\tmovq %r15, %rdi\n");        // ptr
    add_to_text_buffer(text_buffer, "\tcall realloc\n");
    add_to_text_buffer(text_buffer, "\tmovq %rax, %r15\n");        // update base
    // after grow or if no grow needed, perform copy and finalize
    snprintf(buffer, 128, ".L%d_after_grow:\n", index);
    add_to_text_buffer(text_buffer, buffer);
    add_to_text_buffer(text_buffer, "\tleaq (%r15,%r14), %rdi\n"); // dest
    add_to_text_buffer(text_buffer, "\tmovq %r12, %rsi\n");      // src
    add_to_text_buffer(text_buffer, "\tmovq %rbx, %rdx\n");      // n
    add_to_text_buffer(text_buffer, "\taddq %rbx, %r14\n");      // advance len
    add_to_text_buffer(text_buffer, "\tcall memcpy\n");
    add_to_text_buffer(text_buffer, "\tmovb $0, (%r15,%r14)\n");  // NUL

    if (alignment_offset != 0) {
        char unalign_buf[64];
        snprintf(unalign_buf, 64, "\taddq $%d, %%rsp\n", alignment_offset);
        add_to_text_buffer(text_buffer, unalign_buf);
        rsp_offset += alignment_offset;
    }
}

enum VariableType compile_binary_expression(struct TextBuffer* text_buffer, struct BinaryExpressionNode* binary_expression_node, struct StackFrame* stack_frame) {
    enum TokenType operator = binary_expression_node->binary_expression_type;
    enum AstNodeType right_expression_type = binary_expression_node->right->type;
    //enum AstNodeType left_expression_type = binary_expression_node->left->type;
    bool preserve_rax = right_expression_type == EXPRESSION_BINARY || right_expression_type == EXPRESSION_FUNCTION_CALL || right_expression_type == EXPRESSION_ARROW || right_expression_type == EXPRESSION_UNARY;

    enum VariableType left_type = compile_expression_into_register(text_buffer, binary_expression_node->left, stack_frame, 'a', RVALUE);



    // we push the whole rax register, because we dont know how big the right expression is, but its guaranteed (by me) to fit in rax
    if (preserve_rax) {
        add_to_text_buffer(text_buffer, "\tpushq %rax\n");
        rsp_offset -= 8;
    }

    enum VariableType right_type = compile_expression_into_register(text_buffer, binary_expression_node->right, stack_frame, 'd', RVALUE);

    if (preserve_rax) {
        add_to_text_buffer(text_buffer, "\tpopq %rax\n");
        rsp_offset += 8;
    }


    // when adding strings, at this point we have the pointer to left string in rax, and the pointer to right string in rdx
    if (operator == PLUS 
        && (left_type == STRING_VARIABLE || left_type == STRING_LITERAL_VARIABLE) 
        && (right_type == STRING_VARIABLE || right_type == STRING_LITERAL_VARIABLE)) {
        // push them both on the stack
        add_to_text_buffer(text_buffer, "\tpushq %rdx\n");
        rsp_offset -= 8;
        add_to_text_buffer(text_buffer, "\tpushq %rax\n");
        rsp_offset -= 8;
        add_to_text_buffer(text_buffer, "\tmovq $64, %rdi\n");
        add_to_text_buffer(text_buffer, "\tcall malloc\n");
        add_to_text_buffer(text_buffer, "\tmovq %rax, %r15\n");  // builder base ptr
        add_to_text_buffer(text_buffer, "\tmovq $0, %r14\n");    // builder len
        add_to_text_buffer(text_buffer, "\tmovq $64, %r13\n");   // builder cap

        add_to_text_buffer(text_buffer, "\tpopq %r12\n");
        rsp_offset += 8;
        compile_string_into_builder(text_buffer);

        add_to_text_buffer(text_buffer, "\tpopq %r12\n");
        rsp_offset += 8;
        compile_string_into_builder(text_buffer);

        add_to_text_buffer(text_buffer, "\tmovq %r15, %rax\n");

        return STRING_BUILDER_VARIABLE;
    }

    if (operator == PLUS && left_type == STRING_BUILDER_VARIABLE && (right_type == STRING_VARIABLE || right_type == STRING_LITERAL_VARIABLE)) {
        add_to_text_buffer(text_buffer, "\tmovq %rdx, %r12\n");
        compile_string_into_builder(text_buffer);

        // copy string from r15 into rax
        add_to_text_buffer(text_buffer, "\tmovq %r15, %rax\n");
        return STRING_BUILDER_VARIABLE;
    }

    fprintf(stderr, "Left type is %s\n", debug_ast_node_type_name(binary_expression_node->left->type));
    fprintf(stderr, "Right type is %s\n", debug_ast_node_type_name(binary_expression_node->right->type));
    if (left_type != right_type) {
        // TODO: implement implicit conversions
        fprintf(stderr, "Implicit conversion not implemented\n");
        exit(1);
    }

    // TODO: guarantee that after this point both types are equal
    enum VariableType type = left_type;

    const char* left_register = get_register_for_type('a', left_type);
    const char* right_register = get_register_for_type('d', right_type);


    char buffer[128];
    char word_size = get_word_size(get_size(left_type));
    switch (operator) {
    case PLUS:
        snprintf(buffer, 128, "\tadd%c %s, %s\n", word_size, right_register, left_register);
        break;
    case MINUS:
        snprintf(buffer, 128, "\tsub%c %s, %s\n", word_size, right_register, left_register);
        break;
    case ASTERISK:
        snprintf(buffer, 128, "\timul%c %s, %s\n", word_size, right_register, left_register);
        break;
    case SLASH:
        if (type != INT_VARIABLE) {
            fprintf(stderr, "Division not implemented for non-int types\n");
            exit(1);
        }
        // TODO: fix division
        if (get_size(type) == 4) {
            add_to_text_buffer(text_buffer, "\tmovl %edx, %ebx\n");
            add_to_text_buffer(text_buffer, "\tcdq\n");
            add_to_text_buffer(text_buffer, "\tidivl %ebx\n");
        }
        else if (get_size(type) == 8) {
            add_to_text_buffer(text_buffer, "\tmovq %rdx, %rbx\n");
            add_to_text_buffer(text_buffer, "\tcqo\n");
            add_to_text_buffer(text_buffer, "\tidivq %rbx\n");
        }
        break;
    case LT:
        snprintf(buffer, 128, "\tcmp%c %s, %s\n\tsetl %%al\n", word_size, right_register, left_register);
        break;
    case GT:
        snprintf(buffer, 128, "\tcmp%c %s, %s\n\tsetg %%al\n", word_size, right_register, left_register);
        break;
    case EQ:
        snprintf(buffer, 128, "\tcmp%c %s, %s\n\tsete %%al\n", word_size, right_register, left_register);
        break;
    case NEQ:
        snprintf(buffer, 128, "\tcmp%c %s, %s\n\tsetne %%al\n", word_size, right_register, left_register);
        break;
    case LOGICAL_AND:
        snprintf(buffer, 128, "\tand%c %s, %s\n", word_size, right_register, left_register);
        break;
    case LOGICAL_OR:
        snprintf(buffer, 128, "\tor%c %s, %s\n", word_size, right_register, left_register);
        break;
    case LOGICAL_XOR:
        snprintf(buffer, 128, "\txor%c %s, %s\n", word_size, right_register, left_register);
        break;
    case BITWISE_AND:
        snprintf(buffer, 128, "\tand%c %s, %s\n", word_size, right_register, left_register);
        break;
    case BITWISE_OR:
        snprintf(buffer, 128, "\tor%c %s, %s\n", word_size, right_register, left_register);
        break;
    case BITWISE_XOR:
        snprintf(buffer, 128, "\txor%c %s, %s\n", word_size, right_register, left_register);
        break;
    default:
        fprintf(stderr,"Unknown binary_expression type %s\n", debug_token_type_name(binary_expression_node->binary_expression_type));
        exit(1);
    }
    add_to_text_buffer(text_buffer, buffer);

    switch (operator) {
    case PLUS:
    case MINUS:
    case ASTERISK:
    case SLASH:
    case BITWISE_AND:
    case BITWISE_OR:
    case BITWISE_XOR:
        return left_type;
    case LT:
    case GT:
    case EQ:
    case LOGICAL_AND:
    case LOGICAL_OR:
    case LOGICAL_XOR:
    case NEQ:
        return BOOL_VARIABLE;
    default:
        fprintf(stderr, "Unknown binary_expression type %s\n", debug_token_type_name(operator));
        exit(1);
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


void put_qword_on_stack(struct TextBuffer* text_buffer, uint64_t value, int offset) {
    char buffer[32]; // TODO: buffer (remove it)
    snprintf(buffer, 32, "\tmovq $%ld, %d(%%rbp)\n", value, offset);
    add_to_text_buffer(text_buffer, buffer);
}

void put_lword_on_stack(struct TextBuffer* text_buffer, uint32_t value, int offset) {
    char buffer[32]; // TODO: buffer (remove it)
    snprintf(buffer, 32, "\tmovl $%d, %d(%%rbp)\n", value, offset);
    add_to_text_buffer(text_buffer, buffer);
}

void put_byte_on_stack(struct TextBuffer* text_buffer, uint8_t value, int offset) {
    char buffer[32]; // TODO: buffer (remove it)
    snprintf(buffer, 32, "\tmovb $%d, %d(%%rbp)\n", value, offset);
    add_to_text_buffer(text_buffer, buffer);
}

void put_register_on_stack(struct TextBuffer* text_buffer, char reg, enum VariableType type, int offset) {
    const char* register_name = get_register_for_type(reg, type);
    char word_size = get_word_size(get_size(type));
    char buffer[32]; // TODO: buffer (remove it)
    snprintf(buffer, 32, "\tmov%c %s, %d(%%rbp)\n", word_size, register_name, offset);
    add_to_text_buffer(text_buffer, buffer);
}

void put_qword_on_heap(struct TextBuffer* text_buffer, uint64_t value, int offset) {
    char buffer[128];
    snprintf(buffer, 128, "\tmovq %d(%%rbp), %%rdx\n\tmovq $%ld, (%%rdx)\n", offset, value);
    add_to_text_buffer(text_buffer, buffer);
}

void put_lword_on_heap(struct TextBuffer* text_buffer, uint32_t value, int offset) {
    char buffer[128];
    snprintf(buffer, 128, "\tmovq %d(%%rbp), %%rdx\n\tmovl $%d, (%%rdx)\n", offset, value);
    add_to_text_buffer(text_buffer, buffer);
}

void put_byte_on_heap(struct TextBuffer* text_buffer, uint8_t value, int offset) {
    char buffer[128];
    snprintf(buffer, 128, "\tmovq %d(%%rbp), %%rdx\n\tmovb $%d, (%%rdx)\n", offset, value);
    add_to_text_buffer(text_buffer, buffer);
}

void put_register_on_heap(struct TextBuffer* text_buffer, char reg, enum VariableType type, int offset) {
    // TODO: is rdx ok here because we only call this with rax, eax...
    const char* register_name = get_register_for_type(reg, type);
    char word_size = get_word_size(get_size(type));
    char buffer[128]; // TODO: buffer (remove it)
    snprintf(buffer, 128, "\tmovq %d(%%rbp), %%rdx\n\tmov%c %s, (%%rdx)\n", offset, word_size, register_name);
    add_to_text_buffer(text_buffer, buffer);
}

const char* get_register_for_type(char reg, enum VariableType type) {
    int size = get_size(type);
    return get_register_for_size(reg, size);
}

const char* get_register_for_size(char reg, int size) {
    char* buffer = malloc(16);
    if (size == 1) {
        snprintf(buffer, 16, "%%%cl", reg);
    }
    else if (size == 4) {
        snprintf(buffer, 16, "%%e%cx", reg);
    }
    else if (size == 8) {
        snprintf(buffer, 16, "%%r%cx", reg);
    }
    else {
        fprintf(stderr, "Unknown size %d\n", size);
        exit(1);
    }
    return buffer;
}

// TODO: create a get_expression_value_constexpr for global variables

void compile_assign(struct TextBuffer* text_buffer, struct AssignNode* assign_node, struct StackFrame* stack_frame, enum AstNodeType type) {
    const char* name = assign_node->name;
    //int value_of_int_literal = 0;

    enum VariableType variable_type = 0;
    if (text_buffer) {
        if (type == STATEMENT_ASSIGN) {
            variable_type = compile_expression_into_register(text_buffer, assign_node->lvalue, stack_frame, 'a', LVALUE);
            fprintf(stderr, "Just for fun, type of lvalue is %s\n", debug_variable_type_name(variable_type));
            // how pointer is in rax
            // safest way to do this is to push it on the stack
            // then pop it into rax
            char buffer[128];
            snprintf(buffer, 128, "\tpushq %%rax\n");
            add_to_text_buffer(text_buffer, buffer);
            rsp_offset -= 8;

        }
    }


    enum VariableType expression_type;
    // TODO: get the return type of the expression, store it here, and at the end of the function add to stack, and check if the type matches the variable we are trying to assign to
    if (assign_node->rvalue->type == EXPRESSION_INT) {
        expression_type = INT_VARIABLE;

        struct IntNode* int_node = (struct IntNode*)assign_node->rvalue->node;
        //value_of_int_literal = int_node->value;
        if (text_buffer) {
            char buffer[128];
            snprintf(buffer, 128, "\tmovl $%d, %%eax\n", int_node->value);// TODO: this is not very performant
            add_to_text_buffer(text_buffer, buffer);
        }
        else {
            if (assign_node->is_const) {
                expression_type = to_const(expression_type);
                fprintf(stderr, "Int expression is const!\n");
            }
            add_global_variable(global_scope, name, (void*)&int_node->value, expression_type);
        }
    }
    else if (assign_node->rvalue->type == EXPRESSION_BINARY) {
        expression_type = compile_binary_expression(text_buffer, (struct BinaryExpressionNode*)assign_node->rvalue->node, stack_frame);
    }
    else if (assign_node->rvalue->type == EXPRESSION_VARIABLE) {
        expression_type = compile_expression_into_register(text_buffer, assign_node->rvalue, stack_frame, 'a', RVALUE);
    }
    else if (assign_node->rvalue->type == EXPRESSION_FUNCTION_CALL) {
        struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)assign_node->rvalue->node;
        enum VariableType return_type = compile_function_call(function_call_node, text_buffer, stack_frame);
        if (return_type == VOID) {
            fprintf(stderr, "Can't assign to void\n");
            exit(1);
        }
        expression_type = return_type;
    }
    else if (assign_node->rvalue->type == EXPRESSION_STRING_LITERAL) {
        expression_type = STRING_VARIABLE;

        struct StringLiteralNode* string_node = (struct StringLiteralNode*)assign_node->rvalue->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, string_node->name);

        if (text_buffer) {
            char buffer[128];
            snprintf(buffer, 128, "\tleaq .%s(%%rip), %%rax\n", global_variable->name);
            add_to_text_buffer(text_buffer, buffer);
        }
        else {
            //if (assign_node->is_const) expression_type = to_const(expression_type);
            add_global_variable(global_scope, name, (void*)global_variable->name, expression_type);
        }
    }
    else if (assign_node->rvalue->type == EXPRESSION_CHAR) {
        struct CharNode* char_node = (struct CharNode*)assign_node->rvalue->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, char_node->name);
        expression_type = CHAR_VARIABLE;
        if (text_buffer) {
            char buffer[128];
            snprintf(buffer, 128, "\tmovb .%s, %%al\n", global_variable->name);
            add_to_text_buffer(text_buffer, buffer);
        }
        else {
            global_variable->name = name;
            //if (assign_node->is_const) expression_type = to_const(expression_type);
            //global_variable->type = expression_type; // TODO: maybe put this in if statement
        }
    }
    else if (assign_node->rvalue->type == EXPRESSION_NEW) {
        expression_type = compile_expression_into_register(text_buffer, assign_node->rvalue, stack_frame, 'a', RVALUE);
    }

    // now in rax should be the value of the expression
    // and the last thing on the stack should be the pointer to the variable
    // so we can just pop it into rbx and then mov the value into the variable
    if (text_buffer && type == STATEMENT_ASSIGN) {
        variable_type = dereference_type(variable_type);
        char buffer[128];
        snprintf(buffer, 128, "\tpopq %%rbx\n");
        rsp_offset += 8;
        add_to_text_buffer(text_buffer, buffer);

        snprintf(buffer, 128, "\tmov%c %s, (%%rbx)\n", get_word_size(get_size(variable_type)), get_register_for_type('a', variable_type));
        add_to_text_buffer(text_buffer, buffer);
    }
    if (text_buffer && type == STATEMENT_LET) {
        struct StackVariable* variable_node = get_variable(stack_frame, name);
        if (variable_node) {
            fprintf(stderr, "Variable %s already declared\n", name);
            exit(1);
        }
        variable_node = add_variable(stack_frame, name, expression_type, 0);
        // the value is in rax, or eax...
        fprintf(stderr, "Creating a variable with let that is named: %s and type: %s\n", name, debug_variable_type_name(expression_type));
        char buffer[128];
        snprintf(buffer, 128, "\tmov%c %s, %d(%%rbp)\n", get_word_size(get_size(expression_type)), get_register_for_type('a', expression_type), variable_node->offset);
        add_to_text_buffer(text_buffer, buffer);
    }


//     if (assign_node->dereference == true) {
//         fprintf(stderr, "DEREFERENCED VARIABLE\n");
//         if (assign_node->rvalue->type == EXPRESSION_INT) {
//             put_lword_on_heap(text_buffer, value_of_int_literal, variable_node->offset);
//         }
//         else {
//             put_register_on_heap(text_buffer, 'a', variable_type, variable_node->offset);
//         }
//     }
//     else {
//         if (assign_node->rvalue->type == EXPRESSION_INT) {
//             put_lword_on_stack(text_buffer, value_of_int_literal, variable_node->offset);
//         }
//         else {
//             put_register_on_stack(text_buffer, 'a', variable_type, variable_node->offset);
//         }
//     }
// }
// else {
//     struct GlobalVariable* global_variable = get_global_variable(global_scope, name);
//     if (global_variable) {
//         enum VariableType variable_type = global_variable->type;
//         const char* register_name = get_register_for_type('a', variable_type);
//         char word_size = get_word_size(get_size(variable_type));
//         char buffer[128]; // TODO: buffer (remove it)
//         snprintf(buffer, 128, "\tmov%c %s, .%s\n", word_size, register_name, global_variable->name);
//         add_to_text_buffer(text_buffer, buffer);
//     }
//     else {
//         fprintf(stderr, "Global Variable %s not found\n", name);
//         exit(1);
//     }
// }

}




const char* get_jump_instruction(enum TokenType binary_expression_type) {
    if (binary_expression_type == LT) {
        return "jge";
    }
    else if (binary_expression_type == GT) {
        return "jle";
    }
    else if (binary_expression_type == EQ) {
        return "jne";
    }
    else if (binary_expression_type == NEQ) {
        return "je";
    }
    else {
        fprintf(stderr, "Unknown binary_expression type %s\n", debug_token_type_name(binary_expression_type));
        return "je";
    }
}

void compile_block(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstBlock* block) {
    for (int i = 0; i < block->statement_count; i++) {
        compile_statement(text_buffer, stack_frame, block->statements[i]);
    }
}

static int if_index = 0;
int get_if_index() {
    if_index++;
    return if_index;
}

void compile_if_jump(struct TextBuffer* text_buffer, struct IfStatementNode* if_statement_node, int index, int i) {
    if (if_statement_node->else_if_count > i + 1) {
        char buffer[128];
        snprintf(buffer, 128, "\tjz .L%d_elseif_%d\n", index, i+1);
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (if_statement_node->else_block) {
        char buffer[128];
        snprintf(buffer, 128, "\tjz .L%d_else\n", index);
        add_to_text_buffer(text_buffer, buffer);
    }
    else {
        char buffer[128];
        snprintf(buffer, 128, "\tjz .L%d_end\n", index);
        add_to_text_buffer(text_buffer, buffer);
    }
}

// print out the block stack frame recursively
void print_stack_frame(struct StackFrame* stack_frame) {
    if (stack_frame) {
        fprintf(stderr, "STACK FRAME\n");
        fprintf(stderr, "STACK SIZE: %d\n", stack_frame->stack_size);
        fprintf(stderr, "ARRAY COUNT: %d\n", stack_frame->array_count);
        for (int i = 0; i < stack_frame->array_count; i++) {
            fprintf(stderr, "STACK VARIABLE %d: %s\n", i, stack_frame->variables[i].name);
        }
        print_stack_frame(stack_frame->parent);
    }
}

void compile_if_block(struct TextBuffer* text_buffer, struct AstBlock* if_block, struct StackFrame* stack_frame, int index) {
    struct StackFrame* block_stack_frame = new_stack_frame(stack_frame);
    struct TextBuffer* block_text_buffer = new_text_buffer();

    compile_block(block_text_buffer, block_stack_frame, if_block);

    char buffer[128];
    snprintf(buffer, 128, "\tjmp .L%d_end\n", index);
    add_to_text_buffer(block_text_buffer, buffer);
    fprintf(stderr, "--------\n");
    print_stack_frame(block_stack_frame);
    fprintf(stderr, "--------\n");
    int stack_frame_size = -block_stack_frame->stack_size; // this is the entire stack size, not just the block size
    if (stack_frame_size > 0) {
        stack_frame_size = (stack_frame_size + 15) & ~15;
        char buffer2[128];
        snprintf(buffer2, 128, "\tsubq $%d, %%rsp\n", stack_frame_size);
        add_to_text_buffer(text_buffer, buffer2);
        rsp_offset -= stack_frame_size;
    }
    terminate_buffer(block_text_buffer);
    add_to_text_buffer(text_buffer, block_text_buffer->buffer);

    free(block_stack_frame);
    free(block_text_buffer);
}


void add_label(struct TextBuffer* text_buffer, const char* fstring, int index) {
    char buffer[128];
    snprintf(buffer, 128, fstring, index);
    add_to_text_buffer(text_buffer, buffer);
}

void compile_if(struct TextBuffer* text_buffer, struct IfStatementNode* if_statement_node, struct StackFrame* stack_frame) {
    struct AstNode* conditional_node = if_statement_node->condition;

    int index = get_if_index();

    enum VariableType condition_type = compile_expression_into_register(text_buffer, conditional_node, stack_frame, 'a', RVALUE);
    add_to_text_buffer(text_buffer, "\tcmp $0, ");
    add_to_text_buffer(text_buffer, get_register_for_type('a', condition_type));
    add_to_text_buffer(text_buffer, "\n");
    compile_if_jump(text_buffer, if_statement_node, index, -1);

    compile_if_block(text_buffer, if_statement_node->then_block, stack_frame, index);

    for (int i = 0; i < if_statement_node->else_if_count; i++) {
        struct AstNode* elseif_conditional_node = if_statement_node->else_if_conditions[i];
        add_label(text_buffer, ".L%d_elseif_%d:\n", index);

        enum VariableType elseif_conditional_type = compile_expression_into_register(text_buffer, elseif_conditional_node, stack_frame, 'a', RVALUE);
        add_to_text_buffer(text_buffer, "\tcmp $0, ");
        add_to_text_buffer(text_buffer, get_register_for_type('a', elseif_conditional_type));
        add_to_text_buffer(text_buffer, "\n");
        compile_if_jump(text_buffer, if_statement_node, index, i);

        compile_if_block(text_buffer, if_statement_node->else_if_blocks[i], stack_frame, index);
    }

    if (if_statement_node->else_block) {
        add_label(text_buffer, ".L%d_else:\n", index);

        compile_if_block(text_buffer, if_statement_node->else_block, stack_frame, index);
    }

    add_label(text_buffer, ".L%d_end:\n", index);
}


void compile_function(struct FunctionNode* function_node, struct StackFrame* stack_frame) {
    struct StackFrame* function_stack_frame = new_stack_frame(NULL);
    struct TextBuffer* text_buffer = new_text_buffer();
    struct FunctionSignature* function_signature = get_signature(function_registry, function_node->name); // TODO: maybe already store this in FunctionNode

    const char* name = function_node->name;

    for (int i = 0; i < function_signature->parameter_count; i++) {
        struct StackVariable* parameter = &function_signature->parameters[i];
        add_variable(function_stack_frame, parameter->name, parameter->type, parameter->offset);
    }

    for (int i = 0; i < function_node->body->statement_count; i++) {
        compile_statement(text_buffer, function_stack_frame, function_node->body->statements[i]);
    }
    printf(".globl ");
    printf(name);
    printf("\n");
    printf(name);
    printf("%s", ":\n\tpushq %rbp\n\tmovq %rsp, %rbp\n");
    rsp_offset = 0;

    int stack_frame_size = -function_stack_frame->stack_size;
    if (stack_frame_size > 0) {
        // make it a multiple of 16
        stack_frame_size = (stack_frame_size + 15) & ~15;
        printf("\tsubq $%d, %%rsp\n", stack_frame_size);
        if (stack_frame_size % 16 != 0) {
            fprintf(stderr, "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n\n\n\n");
        }
    }
    terminate_buffer(text_buffer);
    printf("%s", text_buffer->buffer);

    printf("\tleave\n");
    printf("\tret\n");
}

enum VariableType compile_function_call(struct FunctionCallNode* function_call_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame) {
    struct FunctionSignature* function_signature = get_signature(function_registry, function_call_node->name);
    int arguments_size = 0;
    for (int i = 0; i < function_signature->parameter_count; i++) {
        arguments_size += get_size(function_signature->parameters[i].type);
    }
    int alignment_offset = (((rsp_offset - arguments_size) % 16 + 16) % 16);
    char stack_alignment_buffer[128];
    if (alignment_offset != 0) {
        snprintf(stack_alignment_buffer, 128, "\tsubq $%d, %%rsp\n", alignment_offset);
        rsp_offset -= alignment_offset;
    }
    // fprintf(stderr, "ALIGNMENT OFFSET: %d\n", alignment_offset);
    // if ((rsp_offset - arguments_size) % 16 != 0) {
    //     fprintf(stderr, "%d", rsp_offset - arguments_size);
    //     fprintf(stderr, "i aligned it wron :( \n\n\n");
    // }
    add_to_text_buffer(text_buffer, stack_alignment_buffer);
    for (int i = 0; i < function_call_node->argument_count; i++) {
        struct AstNode* argument = function_call_node->arguments[i];
        enum VariableType argument_type = compile_expression_into_register(text_buffer, argument, stack_frame, 'a', RVALUE);
        fprintf(stderr, "Argument number %d in definition is %s and found in call is %s\n", i, debug_variable_type_name(function_signature->parameters[i].type), debug_variable_type_name(argument_type));
        // TODO: extract this into a push function
        int size = get_size(argument_type);
        char word_size = get_word_size(size);
        char buffer[128];
        snprintf(buffer, 128, "\tsubq $%d, %%rsp\n\tmov%c %s, (%%rsp)\n", size, word_size, get_register_for_type('a', argument_type));
        add_to_text_buffer(text_buffer, buffer);
        rsp_offset -= size;
    }
    char buffer[128];
    //fprintf(stderr, "STACK ALIGNMENT BEFORE FUNCTION NAMED %s: %d\n", function_call_node->name, rsp_offset);
    snprintf(buffer, 128, "\tcall %s\n", function_call_node->name);
    add_to_text_buffer(text_buffer, buffer);

    // TODO TODO TODO TODO: add function declarations and then check if the function is correct before calling
    // then use the types in the declaration to increment the stack pointer

    // then combine all the addq into one
    for (int i = 0; i < function_signature->parameter_count; i++) {
        //add_to_text_buffer(text_buffer, "\tpopq %rax\n");
        int argument_size = get_size(function_signature->parameters[i].type);
        char buffer[128];
        snprintf(buffer, 128, "\taddq $%d, %%rsp\n", argument_size);
        add_to_text_buffer(text_buffer, buffer);
        rsp_offset += argument_size;
    }

    if (alignment_offset != 0) {
        snprintf(stack_alignment_buffer, 128, "\taddq $%d, %%rsp\n", alignment_offset);
        add_to_text_buffer(text_buffer, stack_alignment_buffer);
        rsp_offset += alignment_offset;
    }
    // TODO: guarantee that the return call in function is correct and all paths return a value
    return function_signature->return_type;
}

void compile_return(struct ReturnNode* return_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame) {
    compile_expression_into_register(text_buffer, return_node->value, stack_frame, 'a', RVALUE);

    add_to_text_buffer(text_buffer, "\tleave\n");
    add_to_text_buffer(text_buffer, "\tret\n");
}

int while_index = 0;
int get_while_index() {
    return ++while_index;
}

void compile_while(struct WhileStatementNode* while_statement_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame) {
    int index = get_while_index();
    add_label(text_buffer, ".L%d_while_start:\n", index);
    enum VariableType condition_type = compile_expression_into_register(text_buffer, while_statement_node->condition, stack_frame, 'a', RVALUE);
    add_to_text_buffer(text_buffer, "\tcmp $0, ");
    add_to_text_buffer(text_buffer, get_register_for_type('a', condition_type));
    add_to_text_buffer(text_buffer, "\n");

    char buffer[128];
    snprintf(buffer, 128, "\tjz .L%d_while_end\n", index);
    add_to_text_buffer(text_buffer, buffer);

    compile_block(text_buffer, stack_frame, while_statement_node->body);

    snprintf(buffer, 128, "\tjmp .L%d_while_start\n", index);
    add_to_text_buffer(text_buffer, buffer);

    add_label(text_buffer, ".L%d_while_end:\n", index);
}

void compile_for(struct ForStatementNode* for_statement_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame) {
    struct AstNode* init_node = for_statement_node->initializer;
    struct AstNode* condition_node = for_statement_node->condition;
    struct AstNode* increment_node = for_statement_node->increment;
    struct AstBlock* body_block = for_statement_node->body;

    compile_statement(text_buffer, stack_frame, init_node);

    int index = get_while_index();

    add_label(text_buffer, ".L%d_for_start:\n", index);
    compile_expression_into_register(text_buffer, condition_node, stack_frame, 'a', RVALUE);
    add_to_text_buffer(text_buffer, "\tcmp $0, ");
    add_to_text_buffer(text_buffer, get_register_for_type('a', condition_node->type));
    add_to_text_buffer(text_buffer, "\n");

    char buffer[128];
    snprintf(buffer, 128, "\tjz .L%d_for_end\n", index);
    add_to_text_buffer(text_buffer, buffer);

    compile_block(text_buffer, stack_frame, body_block);
    compile_statement(text_buffer, stack_frame, increment_node);
    snprintf(buffer, 128, "\tjmp .L%d_for_start\n", index);
    add_to_text_buffer(text_buffer, buffer);

    add_label(text_buffer, ".L%d_for_end:\n", index);

}

void compile_statement(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstNode* node) {
    if (node->type == STATEMENT_LET) {
        struct AssignNode* let_node = (struct AssignNode*)node->node;
        compile_assign(text_buffer, let_node, stack_frame, node->type);
    }
    else if (node->type == STATEMENT_ASSIGN) {
        struct AssignNode* assign_node = (struct AssignNode*)node->node;
        compile_assign(text_buffer, assign_node, stack_frame, node->type);
    }
    else if (node->type == STATEMENT_IF) {
        struct IfStatementNode* if_statement_node = (struct IfStatementNode*)node->node;
        compile_if(text_buffer, if_statement_node, stack_frame);
    }
    else if (node->type == STATEMENT_FUNCTION) {
        if (text_buffer) {
            fprintf(stderr, "Nested functions are not supported\n");
            exit(1);
        }
        struct FunctionNode* function_node = (struct FunctionNode*)node->node;
        compile_function(function_node, stack_frame);
    }
    else if (node->type == STATEMENT_RETURN) {
        struct ReturnNode* return_node = (struct ReturnNode*)node->node;
        compile_return(return_node, text_buffer, stack_frame);
    }
    else if (node->type == EXPRESSION_FUNCTION_CALL) {
        struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)node->node;
        compile_function_call(function_call_node, text_buffer, stack_frame);
    }
    else if (node->type == STATEMENT_STRUCT) {
        // nothin much to do here
    }
    else if (node->type == STATEMENT_WHILE) {
        struct WhileStatementNode* while_statement_node = (struct WhileStatementNode*)node->node;
        compile_while(while_statement_node, text_buffer, stack_frame);
    }
    else if (node->type == STATEMENT_FOR) {
        struct ForStatementNode* for_statement_node = (struct ForStatementNode*)node->node;
        compile_for(for_statement_node, text_buffer, stack_frame);
    }
}


