#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "lexer.h"
#include "compiler.h"

#define add_to_text_buffer(buffer, text) add_to_text_buffer_impl_debug(buffer, text, __FILE__, __LINE__)
//#define add_to_text_buffer(buffer, text) add_to_text_buffer_impl(buffer, text)


char arena[128];
const int arena_size = 128;
int rsp_offset = 0;

int align_stack(struct TextBuffer* text_buffer, int offset) {
    int alignment_offset = (((offset) % 16 + 16) % 16);

    if (alignment_offset != 0) {
        snprintf(arena, arena_size, "\tsubq $%d, %%rsp\n", alignment_offset);
        add_to_text_buffer(text_buffer, arena);
        rsp_offset -= alignment_offset;
    }
    return alignment_offset;
}

void dealign_stack(struct TextBuffer* text_buffer, int offset) {
    if (offset != 0) {
        snprintf(arena, arena_size, "\taddq $%d, %%rsp\n", offset);
        add_to_text_buffer(text_buffer, arena);
        rsp_offset += offset;
    }
}

// this is missing in the self compiling compiler version
void print_stack_frame_size(struct TextBuffer* text_buffer, struct StackFrame* stack_frame) {
    int stack_frame_size = -stack_frame->stack_size; // this is the entire stack size, not just the block size,  TODO: fix this, add total_stack_size and local_stack_size
    if (stack_frame_size > 0) {
        stack_frame_size = (stack_frame_size + 15) & ~15;
        snprintf(arena, arena_size, "\tsubq $%d, %%rsp\n", stack_frame_size);
        if (text_buffer) {
            add_to_text_buffer(text_buffer, arena);
        }
        else {
            printf("%s", arena);
        }
        assert(stack_frame_size % 16 == 0);
        
        // rsp_offset -= stack_frame_size; this line should not be needed because we are aligning it to 16 bytes already
    }
}

static int label_index = 0;
int get_label_index() {
    label_index++;
    return label_index;
}


enum VariableType compile_expression_into_register(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, char reg, enum ExpressionType type) {
    if (node->type == EXPRESSION_INT) {
        if (type == LVALUE) fprintf(stderr, "Int expression is not allowed as lvalue\n");
        const char* register_name = get_register_for_type(reg, INT_VARIABLE);
        snprintf(arena, arena_size, "\tmovl $%d, %s\n", ((struct IntNode*)node->node)->value, register_name);
        add_to_text_buffer(text_buffer, arena);
        return INT_VARIABLE;
    }
    else if (node->type == EXPRESSION_LONG) {
        if (type == LVALUE) fprintf(stderr, "Long expression is not allowed as lvalue\n");
        const char* register_name = get_register_for_type(reg, LONG_VARIABLE);
        snprintf(arena, arena_size, "\tmovq $%lld, %s\n", ((struct LongNode*)node->node)->value, register_name);
        add_to_text_buffer(text_buffer, arena);
        return LONG_VARIABLE;
    }
    else if (node->type == EXPRESSION_VARIABLE) {
        const char* name = ((struct VariableNode*)node->node)->name;
        struct StackVariable* variable;
        if (stack_frame && (variable = get_variable(stack_frame, name))) {
            enum VariableType variable_type = variable->type;
            if (type == LVALUE) variable_type = to_pointer(variable_type);
            const char* register_name = get_register_for_type(reg, variable_type);
            char word_size = get_word_size(get_size(variable_type));
            if (type == RVALUE) {
                snprintf(arena, arena_size, "\tmov%c %d(%%rbp), %s\n", word_size, variable->offset, register_name);
            }
            else if (type == LVALUE) {
                snprintf(arena, arena_size, "\tlea%c %d(%%rbp), %s\n", word_size, variable->offset, register_name);
            }
            add_to_text_buffer(text_buffer, arena);
            return variable_type;
        }
        else {
            struct GlobalVariable* global_variable = get_global_variable(global_scope, name);
            enum VariableType variable_type = UNDEFINED_VARIABLE;
            if (global_variable != NULL) {
                variable_type = global_variable->type;
                if (type == LVALUE) variable_type = to_pointer(variable_type);
                const char* register_name = get_register_for_type(reg, variable_type);
                char word_size = get_word_size(get_size(variable_type));
                if (type == RVALUE) {
                    if (is_const(variable_type)) {
                        variable_type = variable_type ^ (1 << 24); // TODO: remove hard coded 24

                        if (variable_type == INT_VARIABLE) {
                            snprintf(arena, arena_size, "\tmovl $%d, %s\n", *(int*)global_variable->value, register_name);
                        }
                        else if (variable_type == LONG_VARIABLE) {
                            snprintf(arena, arena_size, "\tmovq $%lld, %s\n", *(long long*)global_variable->value, register_name);
                        }
                        else {
                            fprintf(stderr, "Unknown const variable type %s\n", debug_variable_type_name(variable_type));
                            exit(1);
                        }
                    }
                    else {
                        snprintf(arena, arena_size, "\tmov%c .%s(%%rip), %s\n", word_size, global_variable->name, register_name);
                    }
                }
                else if (type == LVALUE) {
                    if (is_const(variable_type)) {
                        fprintf(stderr, "Const variables cannot be lvalues\n");
                        exit(1);
                    }
                    snprintf(arena, arena_size, "\tlea%c .%s(%%rip), %s\n", word_size, global_variable->name, register_name);
                }
                add_to_text_buffer(text_buffer, arena);
                //if (type == LVALUE) fprintf(stderr, "\x1b[33mUsing global variable with name %s and type %s as lvalue\x1b[0m\n", name, debug_variable_type_name(variable_type));
            }
            else {
                fprintf(stderr, "Global Variable %s not found\n", name);
                exit(1);
            }
            return variable_type;
        }
    }
    else if (node->type == EXPRESSION_BINARY) {
        if (type == LVALUE) fprintf(stderr, "Binary expression is not allowed as lvalue\n");
        enum VariableType expression_type = compile_binary_expression(text_buffer, node, stack_frame);
        const char* register_name = get_register_for_type(reg, expression_type);
        snprintf(arena, arena_size, "\tmov%c %s, %s\n", get_word_size(get_size(expression_type)), get_register_for_type('a', expression_type),register_name);
        add_to_text_buffer(text_buffer, arena);
        return expression_type;
    }
    else if (node->type == EXPRESSION_UNARY) {
        enum VariableType expression_type = compile_unary_expression(text_buffer, node, stack_frame, type);
        const char* register_name = get_register_for_type(reg, expression_type);
        snprintf(arena, arena_size, "\tmov%c %s, %s\n", get_word_size(get_size(expression_type)), get_register_for_type('a', expression_type),register_name);
        add_to_text_buffer(text_buffer, arena);
        return expression_type;
    }
    else if (node->type == EXPRESSION_STRING_LITERAL) {
        if (type == LVALUE) fprintf(stderr, "String literal is not allowed as lvalue\n");
        struct StringLiteralNode* string_node = (struct StringLiteralNode*)node->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, string_node->name);
        const char* register_name = get_register_for_type(reg, global_variable->type);
        snprintf(arena, arena_size, "\tleaq .%s(%%rip), %s\n", global_variable->name, register_name);
        add_to_text_buffer(text_buffer, arena);
        return global_variable->type;
    }
    else if (node->type == EXPRESSION_CHAR) {
        if (type == LVALUE) fprintf(stderr, "Char is not allowed as lvalue\n");
        struct CharNode* char_node = (struct CharNode*)node->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, char_node->name);
        const char* register_name = get_register_for_type(reg, global_variable->type);
        snprintf(arena, arena_size, "\tmovb .%s(%%rip), %s\n", global_variable->name, register_name);
        add_to_text_buffer(text_buffer, arena);
        return global_variable->type;
    }
    else if (node->type == EXPRESSION_FUNCTION_CALL) {
        enum VariableType return_type = compile_function_call(node, text_buffer, stack_frame, reg, type);
        if (return_type == VOID) {
            fprintf(stderr, "Can't assign to void\n");
            exit(1);
        }
        return return_type;
    }
    else if (node->type == EXPRESSION_NEW) {
        if (type == LVALUE) fprintf(stderr, "New is not allowed as lvalue\n");
        struct NewNode* new_node = (struct NewNode*)node->node;
        enum VariableType type = new_node->type;
        int alignment_offset = align_stack(text_buffer, rsp_offset);

        if (is_pointer(type)) {
            enum VariableType element_type = dereference_type(type); // TODO: find better name
            snprintf(arena, arena_size, "\tmovq $%d, %%rdi\n", get_size(element_type));
            add_to_text_buffer(text_buffer, arena);
            snprintf(arena, arena_size, "\tcall malloc\n");
            add_to_text_buffer(text_buffer, arena);
            // memset the data to 0
            add_to_text_buffer(text_buffer, "\tmovq %rax, %rdi\n");
            add_to_text_buffer(text_buffer, "\tmovq $0, %rsi\n");
            snprintf(arena, arena_size, "\tmovq $%d, %%rdx\n", get_size(element_type));
            add_to_text_buffer(text_buffer, arena);
            add_to_text_buffer(text_buffer, "\tcall memset\n");

            snprintf(arena, arena_size, "\tmovq %%rax, %s\n", get_register_for_type(reg, type));
            add_to_text_buffer(text_buffer, arena);
        }
        else if (is_array(type)) {
            snprintf(arena, arena_size, "\tmovq $%d, %%rdi\n", 16);
            add_to_text_buffer(text_buffer, arena);
            snprintf(arena, arena_size, "\tcall malloc\n");
            add_to_text_buffer(text_buffer, arena);

            // at rax + 0 is pointer to array, rax + 8 is size, rax + 12 is capacity
            // set capacity to 4, size to 0, then call malloc
            enum VariableType element_type = dereference_type(dereference_type(type)); // because arrays are like type**;
            int base_capacity = 4;
            snprintf(arena, arena_size, "\tmovq %%rax, %%rbx\n");
            add_to_text_buffer(text_buffer, arena);
            snprintf(arena, arena_size, "\tmovl $0, %d(%%rbx)\n", 8);
            add_to_text_buffer(text_buffer, arena);
            snprintf(arena, arena_size, "\tmovl $%d, %d(%%rbx)\n", base_capacity, 12);
            add_to_text_buffer(text_buffer, arena);
            snprintf(arena, arena_size, "\tmovq $%d, %%rdi\n", get_size(element_type) * base_capacity);
            add_to_text_buffer(text_buffer, arena);
            snprintf(arena, arena_size, "\tcall malloc\n");
            add_to_text_buffer(text_buffer, arena);
            // memset the data to 0
            add_to_text_buffer(text_buffer, "\tmovq %rax, %rdi\n");
            add_to_text_buffer(text_buffer, "\tmovq $0, %rsi\n");
            snprintf(arena, arena_size, "\tmovq $%d, %%rdx\n", get_size(element_type) * base_capacity);
            add_to_text_buffer(text_buffer, arena);
            add_to_text_buffer(text_buffer, "\tcall memset\n");

            snprintf(arena, arena_size, "\tmovq %%rax, %d(%%rbx)\n", 0);
            add_to_text_buffer(text_buffer, arena);

            snprintf(arena, arena_size, "\tmovq %%rbx, %s\n", get_register_for_type(reg, type));
            add_to_text_buffer(text_buffer, arena);
        }
        else {
            fprintf(stderr, "New keyword can only be used to create pointers and arrays\n");
            exit(1);
        }
        dealign_stack(text_buffer, alignment_offset);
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
        left_type = dereference_type(left_type);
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
        if (type == RVALUE) {
            snprintf(arena, arena_size, "\tmov%c %d(%s), %s\n", word_size, member_offset, pointer_register_name, register_name);
        } else if (type == LVALUE) {
            snprintf(arena, arena_size, "\tlea%c %d(%s), %s\n", word_size, member_offset, pointer_register_name, register_name);
        }
        add_to_text_buffer(text_buffer, arena);
        return member_type;
    }
    else if (node->type == EXPRESSION_INDEX) {
        struct IndexNode* index_node = (struct IndexNode*)node->node;
        enum VariableType left_type = compile_expression_into_register(text_buffer, index_node->left, stack_frame, 'a', RVALUE);
        //const char* pointer_register_name = get_register_for_type('a', left_type);
        if (left_type != STRING_VARIABLE && !is_array(left_type)) {
            fprintf(stderr, "Expected string or an array type, got %s\n", debug_variable_type_name(left_type));
            exit(1);
        }
        if (is_array(left_type)) {
            add_to_text_buffer(text_buffer, "\tmovq (%rax), %rax\n");
        }

        add_to_text_buffer(text_buffer, "\tpushq %rax\n");
        rsp_offset -= 8;
        enum VariableType index_type = compile_expression_into_register(text_buffer, index_node->index, stack_frame, 'd', RVALUE);

        // mov instruction should by default zero out higher bits of rdx, so we dont need to extend it manually for ints
        if (index_type != INT_VARIABLE && index_type != LONG_VARIABLE) {
            fprintf(stderr, "Expected int type, got %s\n", debug_variable_type_name(index_type));
            exit(1);
        }
        add_to_text_buffer(text_buffer, "\tpopq %rax\n");
        rsp_offset += 8;

        enum VariableType element_type = (is_array(left_type) == true) ? dereference_type(dereference_type(left_type)) : CHAR_VARIABLE;
        // now string pointer is in rax, index is in rdx

        snprintf(arena, arena_size, "\tleaq (%%rax, %%rdx, %d), %%rax\n", get_size(element_type));
        add_to_text_buffer(text_buffer, arena);
        // now we have the pointer to the character in rax
        if (type == LVALUE) element_type = to_pointer(element_type);
        if (type == RVALUE) {
            snprintf(arena, arena_size, "\tmov%c (%%rax), %s\n", get_word_size(get_size(element_type)), get_register_for_type(reg, element_type));
            add_to_text_buffer(text_buffer, arena);
        }
        else if (type == LVALUE) {
            snprintf(arena, arena_size, "\tmovq %%rax, %s\n", get_register_for_type(reg, element_type));
            add_to_text_buffer(text_buffer, arena);
        }
        return element_type;
    }
    else if (node->type == EXPRESSION_AS) {
        struct AsNode* as_node = (struct AsNode*)node->node;
        enum VariableType value_type = compile_expression_into_register(text_buffer, as_node->value, stack_frame, reg, RVALUE);
        enum VariableType cast_type = as_node->type;

        int value_size = get_size(value_type);
        int cast_size = get_size(cast_type);
        if (value_size == cast_size) {
            return cast_type;
        }

        if (cast_size > value_size) {
            snprintf(arena, arena_size, "\tmovs%c%c %s, %s\n", get_word_size(value_size), get_word_size(cast_size), get_register_for_type(reg, value_type), get_register_for_type(reg, cast_type));
            add_to_text_buffer(text_buffer, arena);
        }
        else {
            fprintf(stderr, "\x1b[33mNarrowing conversion from %s to %s\x1b[0m\n", debug_variable_type_name(value_type), debug_variable_type_name(cast_type));
        }
        // print in blue
        fprintf(stderr, "\x1b[34mCasting from %s to %s\x1b[0m\n", debug_variable_type_name(value_type), debug_variable_type_name(cast_type));
        return cast_type;
    }

    fprintf(stderr, "Unknown expression type %d\n", node->type);
    return VOID;
}

enum VariableType compile_unary_expression(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, enum ExpressionType type) {
    struct UnaryExpressionNode* unary_expression_node = (struct UnaryExpressionNode*)node->node;
    enum VariableType value_type = compile_expression_into_register(text_buffer, unary_expression_node->value, stack_frame, 'a', (unary_expression_node->unary_expression_type == AT) ? LVALUE : RVALUE);
    const char* pointer_register_name = get_register_for_type('a', value_type);


    if (unary_expression_node->unary_expression_type == ASTERISK && type == RVALUE) {
        if (is_pointer(value_type) || is_array(value_type)) {
            value_type = dereference_type(value_type);
        }
        else {
            fprintf(stderr, "Unary * must have a pointer or an array as a type\n");
        }
    }

    // print this in light gray
    //fprintf(stderr, "\x1b[37mUnary expression type is %s\n", debug_token_type_name(unary_expression_node->unary_expression_type));
    //fprintf(stderr, "\tValue type is %s\x1b[0m\n", debug_variable_type_name(value_type));

    const char* register_name = get_register_for_type('a', value_type);
    char word_size = get_word_size(get_size(value_type));

    switch (unary_expression_node->unary_expression_type) {
    case MINUS:
        if (type == LVALUE) fprintf(stderr, "Unary minus is not allowed as lvalue\n");
        snprintf(arena, arena_size, "\tneg %s\n", register_name);
        add_to_text_buffer(text_buffer, arena);
        break;
    case PLUS:
        if (type == LVALUE) fprintf(stderr, "Unary plus is not allowed as lvalue\n");
        // does nothing
        break;
    case ASTERISK:
        if (type == RVALUE) {
            snprintf(arena, arena_size, "\tmov%c (%s), %s\n", word_size, pointer_register_name, register_name);
        }
        else if (type == LVALUE) {
            snprintf(arena, arena_size, "\tlea%c (%s), %s\n", word_size, pointer_register_name, register_name); // TODO: is lea (%s) the same as mov %s? is lea needed here, because we dereference and then instanyly reference the pointer
        }
        add_to_text_buffer(text_buffer, arena);
        break;
    case AT:
        // do nothing, because we compiled the expression as lvalue, so pointer should already be in the correct register
        break;
    case BANG:
        if (value_type == BOOL_VARIABLE) {
            snprintf(arena, arena_size, "\ttestb %s, %s\n\tsetz %%al\n", register_name, register_name);
            add_to_text_buffer(text_buffer, arena);
        }
        else {
            snprintf(arena, arena_size, "\tnot %s\n", register_name);
            add_to_text_buffer(text_buffer, arena);
        }
        break;
    default:
        fprintf(stderr, "Unknown unary expression type %s\n", debug_token_type_name(unary_expression_node->unary_expression_type));
        exit(1);
    }

    return value_type;
}

void compile_char_into_builder(struct TextBuffer* text_buffer) {
    int index = get_label_index();

    int alignment_offset = align_stack(text_buffer, rsp_offset);
    // char is in r12, lower 8 bits are the char
    // len is 1, so put it in rbx
    add_to_text_buffer(text_buffer, "\tmovq $1, %rbx\n");
    // need = len + in_len + 1  -> %rax
    add_to_text_buffer(text_buffer, "\tmovq %r14, %rax\n");
    add_to_text_buffer(text_buffer, "\taddq %rbx, %rax\n");
    add_to_text_buffer(text_buffer, "\tincq %rax\n");
    // if need <= cap (%r13) skip grow
    add_to_text_buffer(text_buffer, "\tcmpq %r13, %rax\n");
    snprintf(arena, arena_size, "\tjbe .L%d_after_grow\n", index);
    add_to_text_buffer(text_buffer, arena);

    // grow: compute new_cap by doubling r13 until >= need (uses rdi as new_cap temp)
    snprintf(arena, arena_size, ".L%d_grow:\n", index);
    add_to_text_buffer(text_buffer, arena);
    add_to_text_buffer(text_buffer, "\taddq %r13, %r13\n");        // new_cap = cap*2
    add_to_text_buffer(text_buffer, "\tcmpq %rax, %r13\n");
    snprintf(arena, arena_size, "\tjb .L%d_grow\n", index);
    add_to_text_buffer(text_buffer, arena);

    add_to_text_buffer(text_buffer, "\tmovq %r13, %rsi\n");        // size
    add_to_text_buffer(text_buffer, "\tmovq %r15, %rdi\n");        // ptr
    add_to_text_buffer(text_buffer, "\tcall realloc\n");
    add_to_text_buffer(text_buffer, "\tmovq %rax, %r15\n");        // update base
    // after grow or if no grow needed, perform copy and finalize
    snprintf(arena, arena_size, ".L%d_after_grow:\n", index);
    add_to_text_buffer(text_buffer, arena);

    add_to_text_buffer(text_buffer, "\tleaq (%r15,%r14), %rdi\n"); // dest
    add_to_text_buffer(text_buffer, "\tmovb %r12b, (%r15,%r14)\n");
    add_to_text_buffer(text_buffer, "\taddq %rbx, %r14\n");      // advance len
    add_to_text_buffer(text_buffer, "\tmovb $0, (%r15,%r14)\n");  // NUL
    dealign_stack(text_buffer, alignment_offset);


}


void compile_string_into_builder(struct TextBuffer* text_buffer) {
    int index = get_label_index();

    int alignment_offset = align_stack(text_buffer, rsp_offset);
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
    snprintf(arena, arena_size, "\tjbe .L%d_after_grow\n", index);
    add_to_text_buffer(text_buffer, arena);

    // grow: compute new_cap by doubling r13 until >= need (uses rdi as new_cap temp)
    snprintf(arena, arena_size, ".L%d_grow:\n", index);
    add_to_text_buffer(text_buffer, arena);
    add_to_text_buffer(text_buffer, "\taddq %r13, %r13\n");        // new_cap = cap*2
    add_to_text_buffer(text_buffer, "\tcmpq %rax, %r13\n");
    snprintf(arena, arena_size, "\tjb .L%d_grow\n", index);
    add_to_text_buffer(text_buffer, arena);


    // realloc(ptr=%r11, size=new_cap)
    add_to_text_buffer(text_buffer, "\tmovq %r13, %rsi\n");        // size
    add_to_text_buffer(text_buffer, "\tmovq %r15, %rdi\n");        // ptr
    add_to_text_buffer(text_buffer, "\tcall realloc\n");
    add_to_text_buffer(text_buffer, "\tmovq %rax, %r15\n");        // update base
    // after grow or if no grow needed, perform copy and finalize
    snprintf(arena, arena_size, ".L%d_after_grow:\n", index);
    add_to_text_buffer(text_buffer, arena);
    add_to_text_buffer(text_buffer, "\tleaq (%r15,%r14), %rdi\n"); // dest
    add_to_text_buffer(text_buffer, "\tmovq %r12, %rsi\n");      // src
    add_to_text_buffer(text_buffer, "\tmovq %rbx, %rdx\n");      // n
    add_to_text_buffer(text_buffer, "\taddq %rbx, %r14\n");      // advance len
    add_to_text_buffer(text_buffer, "\tcall memcpy\n");
    add_to_text_buffer(text_buffer, "\tmovb $0, (%r15,%r14)\n");  // NUL

    dealign_stack(text_buffer, alignment_offset);
}

enum VariableType compile_binary_expression(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame) {
    struct BinaryExpressionNode* binary_expression_node = (struct BinaryExpressionNode*)node->node;
    enum TokenType operator = binary_expression_node->binary_expression_type;
    enum AstNodeType right_expression_type = binary_expression_node->right->type;
    //enum AstNodeType left_expression_type = binary_expression_node->left->type;
    bool preserve_rax = right_expression_type == EXPRESSION_BINARY || right_expression_type == EXPRESSION_FUNCTION_CALL || right_expression_type == EXPRESSION_ARROW || right_expression_type == EXPRESSION_UNARY || right_expression_type == EXPRESSION_INDEX || right_expression_type == EXPRESSION_AS;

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
    enum VariableType right_underlying_type = get_underlying_type(right_type);
    bool is_right_char = (right_underlying_type == to_pointer(CHAR_VARIABLE)) || (right_underlying_type == CHAR_VARIABLE);

    enum VariableType left_underlying_type = get_underlying_type(left_type);
    bool is_left_char = (left_underlying_type == to_pointer(CHAR_VARIABLE)) || (left_underlying_type == CHAR_VARIABLE);

    if (operator == PLUS && left_type == STRING_BUILDER_VARIABLE && is_right_char && right_expression_type != EXPRESSION_FUNCTION_CALL) {
        add_to_text_buffer(text_buffer, "\tmovq %rdx, %r12\n");
        if (right_type == CHAR_VARIABLE) {
            compile_char_into_builder(text_buffer);
        }
        else {
            compile_string_into_builder(text_buffer);
        }

        // copy string from r15 into rax
        add_to_text_buffer(text_buffer, "\tmovq %r15, %rax\n");
        return STRING_BUILDER_VARIABLE;
    }
    else if (operator == PLUS && is_left_char && is_right_char) {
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
        if (left_type == CHAR_VARIABLE) {
            compile_char_into_builder(text_buffer);
        }
        else {
            compile_string_into_builder(text_buffer);
        }

        add_to_text_buffer(text_buffer, "\tpopq %r12\n");
        rsp_offset += 8;
        if (right_type == CHAR_VARIABLE) {
            compile_char_into_builder(text_buffer);
        }
        else {
            compile_string_into_builder(text_buffer);
        }

        add_to_text_buffer(text_buffer, "\tmovq %r15, %rax\n");

        return STRING_BUILDER_VARIABLE;
    }
    if ((operator == EQ || operator == NEQ) && 
        (get_underlying_type(left_type) == to_pointer(CHAR_VARIABLE)) &&
        (get_underlying_type(right_type) == to_pointer(CHAR_VARIABLE))) {

        // pointer to left string is in rax, pointer to right string is in rdx
        // use strcmp 
        // move rax to rdi, and rdx to rsi
        add_to_text_buffer(text_buffer, "\tmovq %rax, %rdi\n");
        add_to_text_buffer(text_buffer, "\tmovq %rdx, %rsi\n");
        // call strcmp

        // do i need to align the stack, probably
        int alignment_offset = align_stack(text_buffer, rsp_offset);
        add_to_text_buffer(text_buffer, "\tcall strcmp\n");
        add_to_text_buffer(text_buffer, "\tcmpq $0, %rax\n");
        if (operator == EQ) {
            add_to_text_buffer(text_buffer, "\tsete %al\n");
        }
        else if (operator == NEQ) {
            add_to_text_buffer(text_buffer, "\tsetne %al\n");
        }
        else {
            fprintf(stderr, "Unknown operator to compare 2 strings %d\n", operator);
            exit(1);
        }

        dealign_stack(text_buffer, alignment_offset);
        return BOOL_VARIABLE;
    }

    left_type = get_underlying_type(left_type);
    right_type = get_underlying_type(right_type);
   // fprintf(stderr, "Operator is %s\n", debug_token_type_name(operator));
   // fprintf(stderr, "Left node type is %s\n", debug_ast_node_type_name(binary_expression_node->left->type));
   // fprintf(stderr, "Right node type is %s\n", debug_ast_node_type_name(binary_expression_node->right->type));
   // fprintf(stderr, "Left type is %s\n", debug_variable_type_name(left_type));
   // fprintf(stderr, "Right type is %s\n", debug_variable_type_name(right_type));
    if (left_type != right_type) {
        if ((left_type == CHAR_VARIABLE || left_type == INT_VARIABLE || left_type == LONG_VARIABLE) &&
            (right_type == CHAR_VARIABLE || right_type == INT_VARIABLE || right_type == LONG_VARIABLE)) {
            int left_size = get_size(left_type);
            int right_size = get_size(right_type);

            if (left_size < right_size) {
                const char* source_register = get_register_for_type('a', left_type);
                const char* destination_register = get_register_for_type('a', right_type);
              //  fprintf(stderr, "Implicit conversion from %s to %s\n", debug_variable_type_name(left_type), debug_variable_type_name(right_type));
                snprintf(arena, arena_size, "\tmovs%c%c %s, %s\n", get_word_size(left_size), get_word_size(right_size), source_register, destination_register);
                add_to_text_buffer(text_buffer, arena);
                left_type = right_type;
            }
            else if (right_size < left_size) {
                const char* source_register = get_register_for_type('d', right_type);
                const char* destination_register = get_register_for_type('d', left_type);
                //fprintf(stderr, "Implicit conversion from %s to %s\n", debug_variable_type_name(right_type), debug_variable_type_name(left_type));
                snprintf(arena, arena_size, "\tmovs%c%c %s, %s\n", get_word_size(right_size), get_word_size(left_size), source_register, destination_register);
                add_to_text_buffer(text_buffer, arena);
                right_type = left_type;
            }
        }
        else if ((is_pointer(left_type) || left_type == PTR_VARIABLE) && (is_pointer(right_type) || right_type == PTR_VARIABLE)) {
            left_type = PTR_VARIABLE;
            right_type = PTR_VARIABLE;
        }
        else {
            fprintf(stderr, "Implicit conversion of non numeric types not implemented\n");
            int* a = NULL;
            *a = 5;
            exit(1);
        }
    }

    // TODO: guarantee that after this point both types are equal
    enum VariableType type = left_type;

    const char* left_register = get_register_for_type('a', left_type);
    const char* right_register = get_register_for_type('d', right_type);


    char word_size = get_word_size(get_size(left_type));
    switch (operator) {
    case PLUS:
        snprintf(arena, arena_size, "\tadd%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case MINUS:
        snprintf(arena, arena_size, "\tsub%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case ASTERISK:
        snprintf(arena, arena_size, "\timul%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case SLASH:
        if (type != INT_VARIABLE && type != LONG_VARIABLE) {
            fprintf(stderr, "Division not implemented for non-int types\n");
            exit(1);
        }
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
    case MODULO:
        if (type != INT_VARIABLE && type != LONG_VARIABLE) {
            fprintf(stderr, "Modulo not implemented for non-int types\n");
            exit(1);
        }
        if (get_size(type) == 4) {
            add_to_text_buffer(text_buffer, "\tmovl %edx, %ebx\n");
            add_to_text_buffer(text_buffer, "\tcdq\n");
            add_to_text_buffer(text_buffer, "\tidivl %ebx\n");
            add_to_text_buffer(text_buffer, "\tmovl %edx, %eax\n");
        }
        else if (get_size(type) == 8) {
            add_to_text_buffer(text_buffer, "\tmovq %rdx, %rbx\n");
            add_to_text_buffer(text_buffer, "\tcqo\n");
            add_to_text_buffer(text_buffer, "\tidivq %rbx\n");
            add_to_text_buffer(text_buffer, "\tmovq %rdx, %rax\n");
        }
        break;
    case LT:
        snprintf(arena, arena_size, "\tcmp%c %s, %s\n\tsetl %%al\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case LTE:
        snprintf(arena, arena_size, "\tcmp%c %s, %s\n\tsetle %%al\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case GT:
        snprintf(arena, arena_size, "\tcmp%c %s, %s\n\tsetg %%al\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case GTE:
        snprintf(arena, arena_size, "\tcmp%c %s, %s\n\tsetge %%al\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case EQ:
        snprintf(arena, arena_size, "\tcmp%c %s, %s\n\tsete %%al\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case NEQ:
        snprintf(arena, arena_size, "\tcmp%c %s, %s\n\tsetne %%al\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case LOGICAL_AND:
        snprintf(arena, arena_size, "\tand%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case LOGICAL_OR:
        snprintf(arena, arena_size, "\tor%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case LOGICAL_XOR:
        snprintf(arena, arena_size, "\txor%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case BITWISE_AND:
        snprintf(arena, arena_size, "\tand%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case BITWISE_OR:
        snprintf(arena, arena_size, "\tor%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case BITWISE_XOR:
        snprintf(arena, arena_size, "\txor%c %s, %s\n", word_size, right_register, left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case BITWISE_LEFT_SHIFT:
        add_to_text_buffer(text_buffer, "\tmovb %dl, %cl\n");
        snprintf(arena, arena_size, "\tshll %%cl, %s\n", left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    case BITWISE_RIGHT_SHIFT:
        add_to_text_buffer(text_buffer, "\tmovb %dl, %cl\n");
        snprintf(arena, arena_size, "\tshrl %%cl, %s\n", left_register);
        add_to_text_buffer(text_buffer, arena);
        break;
    default:
        fprintf(stderr,"Unknown binary_expression type %s\n", debug_token_type_name(binary_expression_node->binary_expression_type));
        exit(1);
    }

    switch (operator) {
    case PLUS:
    case MINUS:
    case ASTERISK:
    case SLASH:
    case MODULO:
    case BITWISE_AND:
    case BITWISE_OR:
    case BITWISE_XOR:
    case BITWISE_LEFT_SHIFT:
    case BITWISE_RIGHT_SHIFT:
        return left_type;
    case LT:
    case LTE:
    case GT:
    case GTE:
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

void add_to_text_buffer_impl(struct TextBuffer* buffer, const char* text) {
    int text_length = strlen(text);
    while (buffer->buffer_size + text_length + 1 >= buffer->buffer_capacity) { // +1 for null terminator
        buffer->buffer_capacity *= 2;
        if (buffer->buffer_capacity == 0) {
            buffer->buffer_capacity = 1;
        }
        buffer->buffer = realloc(buffer->buffer, buffer->buffer_capacity);
    }
    memcpy(buffer->buffer + buffer->buffer_size, text, text_length);
    buffer->buffer_size += text_length;
}
void add_to_text_buffer_impl_debug(struct TextBuffer* buffer, const char* text, const char* file, int line) {
    // if text ends with a newline, remove it
    // copy string to buffer, to make it mutable
    add_to_text_buffer_impl(buffer, text);
    return;

    size_t ss = strlen(text) + 20;
    char mutable_text[ss];
    snprintf(mutable_text, ss, "%s", text);

    if (mutable_text[strlen(mutable_text) - 1] == '\n') {
        mutable_text[strlen(mutable_text) - 1] = '\0';
        char buffer_debug[2 * ss];
        snprintf(buffer_debug, 2 * ss, "%s # %s:%d\n", mutable_text, file, line);
        add_to_text_buffer_impl(buffer, buffer_debug);
    }
    else {
        add_to_text_buffer_impl(buffer, mutable_text);
    }
}

void terminate_buffer(struct TextBuffer* buffer) {
    buffer->buffer[buffer->buffer_size] = '\0';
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

void compile_assign(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, enum AstNodeType type) {
    struct AssignNode* assign_node = (struct AssignNode*)node->node;
    const char* name = assign_node->name;

    //int value_of_int_literal = 0;

    enum VariableType variable_type = 0;
    if (text_buffer) {
        if (type == STATEMENT_ASSIGN) {
            variable_type = compile_expression_into_register(text_buffer, assign_node->lvalue, stack_frame, 'a', LVALUE);
            //fprintf(stderr, "Just for fun, type of lvalue is %s\n", debug_variable_type_name(variable_type));
            // how pointer is in rax
            // safest way to do this is to push it on the stack
            // then pop it into rbx
            snprintf(arena, arena_size, "\tpushq %%rax\n");
            add_to_text_buffer(text_buffer, arena);
            rsp_offset -= 8;

        }
    }

    if (assign_node->rvalue) {
        enum VariableType expression_type;

        enum AstNodeType rvalue_type = assign_node->rvalue->type;
        if (rvalue_type == EXPRESSION_INT) {
            expression_type = INT_VARIABLE;

            struct IntNode* int_node = (struct IntNode*)assign_node->rvalue->node;

            if (text_buffer) {
                snprintf(arena, arena_size, "\tmovl $%d, %%eax\n", int_node->value);// TODO: this is not very performant, becasue we set it to eax and then use eax instead of directly using the value
                add_to_text_buffer(text_buffer, arena);
            }
            else {
                if (assign_node->is_const) {
                    expression_type = to_const(expression_type);
                }
                add_global_variable(global_scope, name, (void*)&int_node->value, expression_type);
            }
        }
        else if (rvalue_type == EXPRESSION_LONG) {
            expression_type = LONG_VARIABLE;

            struct LongNode* long_node = (struct LongNode*)assign_node->rvalue->node;

            if (text_buffer) {
                snprintf(arena, arena_size, "\tmovq $%lld, %%rax\n", long_node->value);// TODO: this is not very performant
                add_to_text_buffer(text_buffer, arena);
            }
            else {
                if (assign_node->is_const) {
                    expression_type = to_const(expression_type);
                }
                add_global_variable(global_scope, name, (void*)&long_node->value, expression_type);
            }
        }
        else if (rvalue_type == EXPRESSION_BINARY) {
            expression_type = compile_binary_expression(text_buffer, assign_node->rvalue, stack_frame);
        }
        else if (rvalue_type == EXPRESSION_UNARY) {
            expression_type = compile_unary_expression(text_buffer, assign_node->rvalue, stack_frame, RVALUE);
        }
        else if (rvalue_type == EXPRESSION_VARIABLE) {
            expression_type = compile_expression_into_register(text_buffer, assign_node->rvalue, stack_frame, 'a', RVALUE);
        }
        else if (rvalue_type == EXPRESSION_INDEX) {
            expression_type = compile_expression_into_register(text_buffer, assign_node->rvalue, stack_frame, 'a', RVALUE);
        }
        else if (rvalue_type == EXPRESSION_AS) {
            expression_type = compile_expression_into_register(text_buffer, assign_node->rvalue, stack_frame, 'a', RVALUE);
        }
        else if (rvalue_type == EXPRESSION_FUNCTION_CALL) {
            enum VariableType return_type = compile_function_call(assign_node->rvalue, text_buffer, stack_frame, 'a', RVALUE);
            if (return_type == VOID) {
                fprintf(stderr, "Can't assign to void\n");
                exit(1);
            }
            expression_type = return_type;
        }
        else if (rvalue_type == EXPRESSION_STRING_LITERAL) {
            expression_type = STRING_VARIABLE;

            struct StringLiteralNode* string_node = (struct StringLiteralNode*)assign_node->rvalue->node;
            struct GlobalVariable* global_variable = get_global_variable(global_scope, string_node->name);

            if (text_buffer) {
                snprintf(arena, arena_size, "\tleaq .%s(%%rip), %%rax\n", global_variable->name);
                add_to_text_buffer(text_buffer, arena);
            }
            else {
                //if (assign_node->is_const) expression_type = to_const(expression_type);
                add_global_variable(global_scope, name, (void*)global_variable->name, expression_type);
            }
        }
        else if (rvalue_type == EXPRESSION_CHAR) {
            struct CharNode* char_node = (struct CharNode*)assign_node->rvalue->node;
            struct GlobalVariable* global_variable = get_global_variable(global_scope, char_node->name);
            expression_type = CHAR_VARIABLE;
            if (text_buffer) {
                snprintf(arena, arena_size, "\tmovb .%s(%%rip), %%al\n", global_variable->name);
                add_to_text_buffer(text_buffer, arena);
            }
            else {
                global_variable->name = name;
                //if (assign_node->is_const) expression_type = to_const(expression_type);
                //global_variable->type = expression_type; // TODO: maybe put this in if statement
            }
        }
        else if (rvalue_type == EXPRESSION_NEW) {
            expression_type = compile_expression_into_register(text_buffer, assign_node->rvalue, stack_frame, 'a', RVALUE);
        }
        else if (rvalue_type == EXPRESSION_ARROW) {
            expression_type = compile_expression_into_register(text_buffer, assign_node->rvalue, stack_frame, 'a', RVALUE);
        }

        // now in rax should be the value of the expression
        // and the last thing on the stack should be the pointer to the variable
        // so we can just pop it into rbx and then mov the value into the variable
        if (text_buffer && type == STATEMENT_ASSIGN) {
            variable_type = dereference_type(variable_type);
            if (get_underlying_type(variable_type) != get_underlying_type(expression_type)) {
                if (!(variable_type == PTR_VARIABLE && (is_pointer(expression_type) || is_array(expression_type)))) {
                    //fprintf(stderr, "Line number %d, column number %d\n", peek_next_token()->line_count, peek_next_token()->column_count);
                    fprintf(stderr, "\033[1;31mImplicit conversion not possible. Trying to assign type %s to variable type %s\033[0m\n", debug_variable_type_name(expression_type), debug_variable_type_name(variable_type));
                    exit(1);
                }
            }

            snprintf(arena, arena_size, "\tpopq %%rbx\n");
            rsp_offset += 8;
            add_to_text_buffer(text_buffer, arena);

            snprintf(arena, arena_size, "\tmov%c %s, (%%rbx)\n", get_word_size(get_size(variable_type)), get_register_for_type('a', variable_type));
            add_to_text_buffer(text_buffer, arena);
        }
        if (text_buffer && type == STATEMENT_LET) {
            struct StackVariable* variable_node = get_variable(stack_frame, name);
            if (variable_node) {
                fprintf(stderr, "Variable %s already declared\n", name);
                exit(1);
            }
            //fprintf(stderr, "\x1b[35mCreating a variable with let that is named: %s and type: %s\x1b[0m\n", name, debug_variable_type_name(expression_type));
            variable_node = add_variable(stack_frame, name, expression_type, 0);
            // the value is in rax, or eax...
            snprintf(arena, arena_size, "\tmov%c %s, %d(%%rbp)\n", get_word_size(get_size(expression_type)), get_register_for_type('a', expression_type), variable_node->offset);
            add_to_text_buffer(text_buffer, arena);
        }
    }
    else {
        if (assign_node->type == UNDEFINED_VARIABLE) {
            fprintf(stderr, "Cannot create/assign to a variable because neither the value nor the type was provided\n");
            exit(1);
        }


        int size_of_type = get_size(assign_node->type);
        void* zeroed_out_value = malloc(size_of_type);
        memset(zeroed_out_value, 0, size_of_type);

        add_global_variable(global_scope, assign_node->name, (void*)zeroed_out_value, assign_node->type);
    }
}






void compile_block(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstBlock* block, struct FunctionSignature* curr_func, struct LoopSignature* curr_loop) {
    for (int i = 0; i < block->statement_count; i++) {
        compile_statement(text_buffer, stack_frame, block->statements[i], curr_func, curr_loop);
    }
}


void compile_if_jump(struct TextBuffer* text_buffer, struct IfStatementNode* if_statement_node, int index, int i) {
    if (if_statement_node->else_if_count > i + 1) {
        snprintf(arena, arena_size, "\tjz .L%d_elseif_%d\n", index, i+1);
        add_to_text_buffer(text_buffer, arena);
    }
    else if (if_statement_node->else_block) {
        snprintf(arena, arena_size, "\tjz .L%d_else\n", index);
        add_to_text_buffer(text_buffer, arena);
    }
    else {
        snprintf(arena, arena_size, "\tjz .L%d_end\n", index);
        add_to_text_buffer(text_buffer, arena);
    }
}

// print out the block stack frame recursively
void print_stack_frame(struct StackFrame* stack_frame) {
    if (stack_frame) {
        fprintf(stderr, "---------------------------STACK FRAME-----------------------\n");
        fprintf(stderr, "STACK SIZE: %d\n", stack_frame->stack_size);
        fprintf(stderr, "ARRAY COUNT: %d\n", stack_frame->array_count);
        for (int i = 0; i < stack_frame->array_count; i++) {
            fprintf(stderr, "STACK VARIABLE %d: %s\n", i, stack_frame->variables[i].name);
        }
        print_stack_frame(stack_frame->parent);
        fprintf(stderr, "-----------------------------------------------------\n");
    }
}

void compile_if_block(struct TextBuffer* text_buffer, struct AstBlock* if_block, struct StackFrame* stack_frame, int index, struct FunctionSignature* curr_func, struct LoopSignature* curr_loop) {
    struct StackFrame* block_stack_frame = new_stack_frame(stack_frame);
    struct TextBuffer* block_text_buffer = new_text_buffer();

    compile_block(block_text_buffer, block_stack_frame, if_block, curr_func, curr_loop);

    snprintf(arena, arena_size, "\tjmp .L%d_end\n", index);
    add_to_text_buffer(block_text_buffer, arena);
    //fprintf(stderr, "--------\n");
    //print_stack_frame(block_stack_frame);
    //fprintf(stderr, "--------\n");
  

    print_stack_frame_size(text_buffer, block_stack_frame);
    terminate_buffer(block_text_buffer);
    add_to_text_buffer(text_buffer, block_text_buffer->buffer);

    free(block_stack_frame);
    free(block_text_buffer);
}


void add_label(struct TextBuffer* text_buffer, const char* fstring, int index) {
    snprintf(arena, arena_size, fstring, index);
    add_to_text_buffer(text_buffer, arena);
}

void compile_if(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, struct FunctionSignature* curr_func, struct LoopSignature* curr_loop) {
    struct IfStatementNode* if_statement_node = (struct IfStatementNode*)node->node;
    struct AstNode* conditional_node = if_statement_node->condition;

    int index = get_label_index();

    enum VariableType condition_type = compile_expression_into_register(text_buffer, conditional_node, stack_frame, 'a', RVALUE);
    add_to_text_buffer(text_buffer, "\tcmp $0, ");
    add_to_text_buffer(text_buffer, get_register_for_type('a', condition_type));
    add_to_text_buffer(text_buffer, "\n");
    compile_if_jump(text_buffer, if_statement_node, index, -1);

    compile_if_block(text_buffer, if_statement_node->then_block, stack_frame, index, curr_func, curr_loop);

    for (int i = 0; i < if_statement_node->else_if_count; i++) {
        struct AstNode* elseif_conditional_node = if_statement_node->else_if_conditions[i];

        snprintf(arena, arena_size, ".L%d_elseif_%d:\n", index, i);
        add_to_text_buffer(text_buffer, arena);

        enum VariableType elseif_conditional_type = compile_expression_into_register(text_buffer, elseif_conditional_node, stack_frame, 'a', RVALUE);
        add_to_text_buffer(text_buffer, "\tcmp $0, ");
        add_to_text_buffer(text_buffer, get_register_for_type('a', elseif_conditional_type));
        add_to_text_buffer(text_buffer, "\n");
        compile_if_jump(text_buffer, if_statement_node, index, i);

        compile_if_block(text_buffer, if_statement_node->else_if_blocks[i], stack_frame, index, curr_func, curr_loop);
    }

    if (if_statement_node->else_block) {
        add_label(text_buffer, ".L%d_else:\n", index);

        compile_if_block(text_buffer, if_statement_node->else_block, stack_frame, index, curr_func, curr_loop);
    }

    add_label(text_buffer, ".L%d_end:\n", index);
}


void compile_function(struct AstNode* node, struct StackFrame* stack_frame) {
    // print in yellow text and pink background
    struct FunctionNode* function_node = (struct FunctionNode*)node->node;
    fprintf(stderr, "\033[1;4;33;45mCompiling function %s\x1b[0m\n", function_node->name);
    if (!function_node->body) {
        return;
    }
    struct StackFrame* function_stack_frame = new_stack_frame(NULL);
    struct TextBuffer* text_buffer = new_text_buffer();
    struct FunctionSignature* function_signature = function_node->function_signature;

    rsp_offset = 0;
    const char* name = function_node->name;

    for (int i = 0; i < function_signature->parameter_count; i++) {
        struct StackVariable* parameter = &function_signature->parameters[i];
        add_variable(function_stack_frame, parameter->name, parameter->type, parameter->offset);
    }
    for (int i = 0; i < function_node->body->statement_count; i++) {
        if (function_node->body->statements[i]->type == STATEMENT_RETURN) {
            enum VariableType return_type = compile_return(function_node->body->statements[i], text_buffer, function_stack_frame, function_signature);
            if (return_type != function_signature->return_type) {
                // print in orange
                fprintf(stderr, "\x1b[40mReturned type was %s, but function is declared to return %s\x1b[0m\n", debug_variable_type_name(return_type), debug_variable_type_name(function_signature->return_type));
            }
        }
        else {
            compile_statement(text_buffer, function_stack_frame, function_node->body->statements[i], function_signature, NULL);
        }
    }
    printf(".globl ");
    printf(name);
    printf("\n");
    printf(name);
    printf("%s", ":\n\tpushq %rbp\n\tmovq %rsp, %rbp\n");

    print_stack_frame_size(NULL, function_stack_frame);
    terminate_buffer(text_buffer);
    printf("%s", text_buffer->buffer);

    printf("\tleave\n");
    printf("\tret\n");

    free(function_stack_frame);
}
enum VariableType compile_function_call(struct AstNode* node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame, char reg, enum ExpressionType type) {
    struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)node->node;

    if (strcmp(function_call_node->name, "len") == 0) {
        if (type == LVALUE) {
            fprintf(stderr, "len function is not allowed as lvalue\n");
            exit(1);
        }
        if (function_call_node->argument_count != 1) {
            fprintf(stderr, "len function takes exactly one argument\n");
            exit(1);
        }
        struct AstNode* argument = function_call_node->arguments[0];
        enum VariableType argument_type = compile_expression_into_register(text_buffer, argument, stack_frame, 'a', RVALUE);
        if (argument_type == STRING_VARIABLE || argument_type == STRING_LITERAL_VARIABLE || argument_type == STRING_BUILDER_VARIABLE) {
            // string is in rax
            // align stack
            int alignment_offset = align_stack(text_buffer, rsp_offset);
            add_to_text_buffer(text_buffer, "\tmovq %rax, %rdi\n");
            add_to_text_buffer(text_buffer, "\tcall strlen\n");

            snprintf(arena, arena_size, "\tmovl %%eax, %s\n", get_register_for_type(reg, INT_VARIABLE));
            add_to_text_buffer(text_buffer, arena);
            dealign_stack(text_buffer, alignment_offset);
            return INT_VARIABLE; 
        }
        else if (is_array(argument_type)) {
            snprintf(arena, arena_size, "\tmovl 8(%%rax), %s\n", get_register_for_type(reg, INT_VARIABLE));
            add_to_text_buffer(text_buffer, arena);
            return INT_VARIABLE;
        }
        else {
            fprintf(stderr, "len function can only be used on strings and arrays\n");
            exit(1);
        }
    }
    else if (strcmp(function_call_node->name, "capacity") == 0) {
        if (type == LVALUE) {
            fprintf(stderr, "capacity function is not allowed as lvalue\n");
            exit(1);
        }
        if (function_call_node->argument_count != 1) {
            fprintf(stderr, "capacity function takes exactly one argument\n");
            exit(1);
        }
        struct AstNode* argument = function_call_node->arguments[0];
        enum VariableType argument_type = compile_expression_into_register(text_buffer, argument, stack_frame, 'a', RVALUE);
        if (is_array(argument_type)) {
            snprintf(arena, arena_size, "\tmovl 12(%%rax), %s\n", get_register_for_type(reg, INT_VARIABLE)); 
            add_to_text_buffer(text_buffer, arena);
            return INT_VARIABLE;
        }
        else {
            fprintf(stderr, "capacity function can only be used on arrays\n");
            exit(1);
        }
    }
    else if (strcmp(function_call_node->name, "append") == 0) { // TODO: is "add" a better name?
        if (function_call_node->argument_count != 2) {
            fprintf(stderr, "append function takes exactly two arguments\n");
            exit(1);
        }

        int alignment_offset = align_stack(text_buffer, rsp_offset);
        // first argument is the pointer to the array object
        // pointer to the array is (%rax)
        // size is 8(%rax)
        // capacity is 12(%rax)
        enum VariableType array_type = compile_expression_into_register(text_buffer, function_call_node->arguments[0], stack_frame, 'a', RVALUE);
        // push rax on the stack
        add_to_text_buffer(text_buffer, "\tpushq %rax\n");
        rsp_offset -= 8;

        // element to add is in rdx
        enum VariableType element_type = compile_expression_into_register(text_buffer, function_call_node->arguments[1], stack_frame, 'b', RVALUE);

        // pop rax from the stack
        add_to_text_buffer(text_buffer, "\tpopq %rax\n");
        rsp_offset += 8;

        // if array size plus one is greater than capacity, realloc
        // put capacity in edx
        int index = get_label_index();
        // save rax into r12
        add_to_text_buffer(text_buffer, "\tmovq %rax, %r12\n"); //r12 is array object
        add_to_text_buffer(text_buffer, "\tmovl 12(%r12), %edx\n");
        add_to_text_buffer(text_buffer, "\tmovl 8(%r12), %ecx\n");
        add_to_text_buffer(text_buffer, "\taddl $1, %ecx\n");
        add_to_text_buffer(text_buffer, "\tcmpl %ecx, %edx\n");
        // if size(ecx) < capacity(edx) skip realloc

        snprintf(arena, arena_size, "\tjge .L%d_after_grow\n", index);
        add_to_text_buffer(text_buffer, arena);

        // duplicate capacity
        add_to_text_buffer(text_buffer, "\taddl %edx, %edx\n");
        add_to_text_buffer(text_buffer, "\tmovl %edx, 12(%r12)\n");
        add_to_text_buffer(text_buffer, "\tmovslq %edx, %rsi\n");        // size
        snprintf(arena, arena_size, "\timulq $%d, %%rsi\n", get_size(element_type));
        add_to_text_buffer(text_buffer, arena);
        add_to_text_buffer(text_buffer, "\tmovq (%r12), %rdi\n");        // ptr
        add_to_text_buffer(text_buffer, "\tcall realloc\n");
        // save rax into (r12)
        add_to_text_buffer(text_buffer, "\tmovq %rax, (%r12)\n");
        // return r12 into rax
        add_to_text_buffer(text_buffer, "\tmovq %r12, %rax\n");

        add_label(text_buffer, ".L%d_after_grow:\n", index);


        // how we have resized array in rax, and element in rbx
        // load size into edx
        add_to_text_buffer(text_buffer, "\tmovslq 8(%rax), %rdx\n");
        // load array pointer into rax
        add_to_text_buffer(text_buffer, "\tmovq (%rax), %rax\n");
        snprintf(arena, arena_size, "\tleaq (%%rax, %%rdx, %d), %%rax\n", get_size(element_type));
        add_to_text_buffer(text_buffer, arena);
        // now we have the pointer to the element in rax
        snprintf(arena, arena_size, "\tmov%c %s, (%%rax)\n", get_word_size(get_size(element_type)), get_register_for_type('b', element_type));
        add_to_text_buffer(text_buffer, arena);

        if (type == LVALUE) element_type = to_pointer(element_type);
        if (type == RVALUE) {
            snprintf(arena, arena_size, "\tmov%c (%%rax), %s\n", get_word_size(get_size(element_type)), get_register_for_type(reg, element_type));
            add_to_text_buffer(text_buffer, arena);
        }
        else if (type == LVALUE) {
            snprintf(arena, arena_size, "\tlea%c (%%rax), %s\n", get_word_size(get_size(element_type)), get_register_for_type(reg, element_type));
            add_to_text_buffer(text_buffer, arena);
        }

        add_to_text_buffer(text_buffer, "\taddl $1, 8(%r12)\n");
        dealign_stack(text_buffer, alignment_offset);
        // we return the added element, instead of the array, design choice, because its easier to implement
        return element_type;
    }
    else {
        if (type == LVALUE) {
            fprintf(stderr, "User defined function call is not allowed as lvalue\n");
            exit(1);
        }
        struct FunctionSignature* function_signature = get_signature(function_registry, function_call_node->name);
        int arguments_size = 0;
        for (int i = 0; i < function_signature->parameter_count; i++) {
            arguments_size += get_size(function_signature->parameters[i].type);
        }

        int alignment_offset = align_stack(text_buffer, rsp_offset - arguments_size);

        if (function_call_node->argument_count != function_signature->parameter_count) {
            fprintf(stderr, "Function call %s has %d arguments, but the function signature has %d parameters\n", function_call_node->name, function_call_node->argument_count, function_signature->parameter_count);
            exit(1);
        }

        for (int i = 0; i < function_call_node->argument_count; i++) {
            struct AstNode* argument = function_call_node->arguments[i];
            enum VariableType argument_type = compile_expression_into_register(text_buffer, argument, stack_frame, 'a', RVALUE);
        //    fprintf(stderr, "function name %s\n", function_call_node->name);
        //    fprintf(stderr, "Argument number %d in definition is %s and found in call is %s\n", i, debug_variable_type_name(function_signature->parameters[i].type), debug_variable_type_name(argument_type));
            // TODO: extract this into a push function
            int size = get_size(argument_type);
            char word_size = get_word_size(size);
            snprintf(arena, arena_size, "\tsubq $%d, %%rsp\n\tmov%c %s, (%%rsp)\n", size, word_size, get_register_for_type('a', argument_type));
            add_to_text_buffer(text_buffer, arena);
            rsp_offset -= size;
        }
        //fprintf(stderr, "\x1b[35mStack alignment before calling function %s is %d\x1b[0m\n", function_call_node->name, rsp_offset);
        enum VariableType return_type = function_signature->return_type;
        snprintf(arena, arena_size, "\tcall %s\n", function_call_node->name);
        add_to_text_buffer(text_buffer, arena);
        // this will return in rax
        if (return_type != VOID) {
            snprintf(arena, arena_size, "\tmov%c %s, %s\n", get_word_size(get_size(return_type)),get_register_for_type('a', return_type),  get_register_for_type(reg, return_type));
            add_to_text_buffer(text_buffer, arena);
        }// TODO TODO: this is not in the translated version

        // TODO TODO TODO TODO: add function declarations and then check if the function is correct before calling
        // then use the types in the declaration to increment the stack pointer

        // then combine all the addq into one
        for (int i = 0; i < function_signature->parameter_count; i++) {
            //add_to_text_buffer(text_buffer, "\tpopq %rax\n");
            int argument_size = get_size(function_signature->parameters[i].type);
            snprintf(arena, arena_size, "\taddq $%d, %%rsp\n", argument_size);
            add_to_text_buffer(text_buffer, arena);
            rsp_offset += argument_size;
        }

        dealign_stack(text_buffer, alignment_offset);
        // TODO: guarantee that the return call in function is correct and all paths return a value
        return return_type;
    }
}

enum VariableType compile_return(struct AstNode* node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct FunctionSignature* curr_func) {
    struct ReturnNode* return_node = (struct ReturnNode*)node->node;
    if (!curr_func) {
        fprintf(stderr, "Return called from outside of a function\n");
        exit(1);
    }
    if (return_node->value == NULL) {
        add_to_text_buffer(text_buffer, "\tleave\n");
        add_to_text_buffer(text_buffer, "\tret\n");
        return VOID;
    }
    enum VariableType return_type = curr_func->return_type;
    enum VariableType return_expression_type = compile_expression_into_register(text_buffer, return_node->value, stack_frame, 'a', RVALUE);

    //fprintf(stderr, "Expected return type: %s, got %s\n", debug_variable_type_name(return_type), debug_variable_type_name(return_expression_type));

    add_to_text_buffer(text_buffer, "\tleave\n");
    add_to_text_buffer(text_buffer, "\tret\n");
    return return_expression_type;
}

void compile_break(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct LoopSignature* curr_loop) {
    if (!curr_loop) {
        fprintf(stderr, "Break called from outside of a loop\n");
        exit(1);
    }

    if (curr_loop->type == STATEMENT_FOR) {
        snprintf(arena, arena_size, "\tjmp .L%d_for_end\n", curr_loop->index);
        add_to_text_buffer(text_buffer, arena);
    }
    else if (curr_loop->type == STATEMENT_WHILE) {
        snprintf(arena, arena_size, "\tjmp .L%d_while_end\n", curr_loop->index);
        add_to_text_buffer(text_buffer, arena);
    }
    else {
        fprintf(stderr, "Unknown loop type %d\n", curr_loop->type);
        exit(1);
    }
}

void compile_continue(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct LoopSignature* curr_loop) {
    if (!curr_loop) {
        fprintf(stderr, "Continue called from outside of a loop\n");
        exit(1);
    }

    if (curr_loop->type == STATEMENT_FOR) {
        snprintf(arena, arena_size, "\tjmp .L%d_for_inc\n", curr_loop->index);
        add_to_text_buffer(text_buffer, arena);
    }
    else if (curr_loop->type == STATEMENT_WHILE) {
        snprintf(arena, arena_size, "\tjmp .L%d_while_start\n", curr_loop->index);
        add_to_text_buffer(text_buffer, arena);
    }
    else {
        fprintf(stderr, "Unknown loop type %d\n", curr_loop->type);
        exit(1);
    }
}


void compile_while(struct AstNode* node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct FunctionSignature* curr_func) {
    struct WhileStatementNode* while_statement_node = (struct WhileStatementNode*)node->node;
    struct StackFrame* while_stack_frame = new_stack_frame(stack_frame);
    struct TextBuffer* while_text_buffer = new_text_buffer();
    struct LoopSignature* loop_signature = malloc(sizeof(struct LoopSignature));

    int index = get_label_index();
    loop_signature->type = node->type;
    loop_signature->index = index;

    add_label(while_text_buffer, ".L%d_while_start:\n", index);
     
    enum VariableType condition_type = compile_expression_into_register(while_text_buffer, while_statement_node->condition, while_stack_frame, 'a', RVALUE);
    snprintf(arena, arena_size, "\tcmp $0, %s\n", get_register_for_type('a', condition_type));
    add_to_text_buffer(while_text_buffer, arena);

    snprintf(arena, arena_size, "\tjz .L%d_while_end\n", index);
    add_to_text_buffer(while_text_buffer, arena);

    compile_block(while_text_buffer, while_stack_frame, while_statement_node->body, curr_func, loop_signature);

    snprintf(arena, arena_size, "\tjmp .L%d_while_start\n", index);
    add_to_text_buffer(while_text_buffer, arena);

    add_label(while_text_buffer, ".L%d_while_end:\n", index);

    print_stack_frame_size(text_buffer, while_stack_frame);
    terminate_buffer(while_text_buffer);
    add_to_text_buffer(text_buffer, while_text_buffer->buffer);

    //print_stack_frame(while_stack_frame);
    
    free(while_stack_frame);
    free(while_text_buffer);
}

void compile_for(struct AstNode* node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct FunctionSignature* curr_func) {
    struct ForStatementNode* for_statement_node = (struct ForStatementNode*)node->node;

    struct StackFrame* for_stack_frame = new_stack_frame(stack_frame);
    struct TextBuffer* for_text_buffer = new_text_buffer();

    struct AstNode* init_node = for_statement_node->initializer;
    struct AstNode* condition_node = for_statement_node->condition;
    struct AstNode* increment_node = for_statement_node->increment;
    struct AstBlock* body_block = for_statement_node->body;

    compile_statement(for_text_buffer, for_stack_frame, init_node, curr_func, NULL);

    int index = get_label_index();
    struct LoopSignature* loop_signature = malloc(sizeof(struct LoopSignature));
    loop_signature->type = node->type;
    loop_signature->index = index;

    add_label(for_text_buffer, ".L%d_for_start:\n", index);
    enum VariableType condition_type = compile_expression_into_register(for_text_buffer, condition_node, for_stack_frame, 'a', RVALUE);
    add_to_text_buffer(for_text_buffer, "\tcmp $0, ");

    add_to_text_buffer(for_text_buffer, get_register_for_type('a', condition_type));
    add_to_text_buffer(for_text_buffer, "\n");

    snprintf(arena, arena_size, "\tjz .L%d_for_end\n", index);
    add_to_text_buffer(for_text_buffer, arena);

    compile_block(for_text_buffer, for_stack_frame, body_block, curr_func, loop_signature);
    add_label(for_text_buffer, ".L%d_for_inc:\n", index);
    compile_statement(for_text_buffer, for_stack_frame, increment_node, curr_func, loop_signature);
    snprintf(arena, arena_size, "\tjmp .L%d_for_start\n", index);
    add_to_text_buffer(for_text_buffer, arena);

    add_label(for_text_buffer, ".L%d_for_end:\n", index);

    print_stack_frame_size(text_buffer, for_stack_frame);
    terminate_buffer(for_text_buffer);
    add_to_text_buffer(text_buffer, for_text_buffer->buffer);

    free(for_stack_frame);
    free(for_text_buffer);
}


void compile_statement(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstNode* node, struct FunctionSignature* curr_func, struct LoopSignature* curr_loop) {
    if (node->type == STATEMENT_LET) {
        compile_assign(text_buffer, node, stack_frame, node->type);
    }
    else if (node->type == STATEMENT_ASSIGN) {
        compile_assign(text_buffer, node, stack_frame, node->type);
    }
    else if (node->type == STATEMENT_IF) {
        compile_if(text_buffer, node, stack_frame, curr_func, curr_loop);
    }
    else if (node->type == STATEMENT_FUNCTION) {
        if (text_buffer) {
            fprintf(stderr, "Nested functions are not supported\n");
            exit(1);
        }
        compile_function(node, stack_frame);
    }
    else if (node->type == STATEMENT_RETURN) {
        compile_return(node, text_buffer, stack_frame, curr_func);
    }
    else if (node->type == STATEMENT_BREAK) {
        compile_break(text_buffer, stack_frame, curr_loop);
    }
    else if (node->type == STATEMENT_CONTINUE) {
        compile_continue(text_buffer, stack_frame, curr_loop);
    }
    else if (node->type == EXPRESSION_FUNCTION_CALL) {
        compile_function_call(node, text_buffer, stack_frame, 'a', RVALUE); // we store a return value even tho we dont use it
    }
    else if (node->type == STATEMENT_STRUCT) {
        // nothin much to do here
    }
    else if (node->type == STATEMENT_WHILE) {
        compile_while(node, text_buffer, stack_frame, curr_func);
    }
    else if (node->type == STATEMENT_FOR) {
        compile_for(node, text_buffer, stack_frame, curr_func);
    }
    else if (node->type == STATEMENT_NONE) {
        // chill out for a bit
    }
    else {
        fprintf(stderr, "Unknown statement type %d\n", node->type);
        exit(1);
    }
}


