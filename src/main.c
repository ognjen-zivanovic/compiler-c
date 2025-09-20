#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "lexer.h"
#include "ast.h"
#include "compiler.h"

void compile_statement(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstNode* node);

void put_qword_on_stack(struct TextBuffer* text_buffer, uint64_t value, int offset) {
    char buffer[32]; // TODO: buffer (remove it)
    snprintf(buffer, 32, "\tmovq $%ld, %d(%%rbp)\n", value, offset);
    add_to_text_buffer(text_buffer, buffer);
}

void put_register_on_stack(struct TextBuffer* text_buffer, const char* register_name, int offset) {
    char buffer[32]; // TODO: buffer (remove it)
    snprintf(buffer, 32, "\tmovq %s, %d(%%rbp)\n", register_name, offset);
    add_to_text_buffer(text_buffer, buffer);
}


void compile_assign(struct TextBuffer* text_buffer, struct AssignNode* assign_node, struct StackFrame* stack_frame, enum AstNodeType type) {
    const char* name = assign_node->name;

    // TODO: get the return type of the expression, store it here, and at the end of the function add to stack, and check if the type matches the variable we are trying to assign to
    if (assign_node->value->type == EXPRESSION_INT) {
        struct IntNode* int_node = (struct IntNode*)assign_node->value->node;
        if (type == STATEMENT_LET) {
            add_variable(stack_frame, name, 8, INT_VARIABLE, 0);
        }
        put_qword_on_stack(text_buffer, int_node->value, stack_frame->stack_size);
    }
    else if (assign_node->value->type == EXPRESSION_BINARY) {
        compile_binary_expression(text_buffer, (struct BinaryExpressionNode*)assign_node->value->node, stack_frame); // TODO: possible return INT or FLOAT depending on the expression
        if (type == STATEMENT_LET) {
            add_variable(stack_frame, name, 8, INT_VARIABLE, 0);
        }
        put_register_on_stack(text_buffer, "%rax", stack_frame->stack_size);
    }
    else if (assign_node->value->type == EXPRESSION_VARIABLE) {
        compile_expression_into_register(text_buffer, assign_node->value, stack_frame, "%rax");
        if (type == STATEMENT_LET) {
            add_variable(stack_frame, name, 8, INT_VARIABLE, 0);
        }
        put_register_on_stack(text_buffer, "%rax", stack_frame->stack_size);
    }
    else if (assign_node->value->type == EXPRESSION_FUNCTION_CALL) {
        struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)assign_node->value->node;
        for (int i = 0; i < function_call_node->argument_count; i++) {
            struct AstNode* argument = function_call_node->arguments[i];
            compile_expression_into_register(text_buffer, argument, stack_frame, "%rax");
            add_to_text_buffer(text_buffer, "\tpushq %rax\n");
            rsp_offset -= 8;
        }
        char buffer[128];
        snprintf(buffer, 128, "\tcall %s\n", function_call_node->name);
        rsp_offset -= 8;
        add_to_text_buffer(text_buffer, buffer);

        if (type == STATEMENT_LET) {
            add_variable(stack_frame, name, 8, INT_VARIABLE, 0);
        }

        put_register_on_stack(text_buffer, "%rax", stack_frame->stack_size);

        for (int i = 0; i < function_call_node->argument_count; i++) {
            //add_to_text_buffer(text_buffer, "\tpopq %rax\n");
            add_to_text_buffer(text_buffer, "\taddq $8, %rsp\n");
            rsp_offset += 8;
        }
    }
    else if (assign_node->value->type == EXPRESSION_STRING) {
        struct StringNode* string_node = (struct StringNode*)assign_node->value->node;
        struct GlobalVariable* global_variable = get_global_variable(global_scope, string_node->name);
        char buffer[128];
        snprintf(buffer, 128, "\tleaq .%s(%%rip), %%rax\n", global_variable->name);
        add_to_text_buffer(text_buffer, buffer);

        if (type == STATEMENT_LET) {
            add_variable(stack_frame, name, 8, INT_VARIABLE, 0);
        }
        
        put_register_on_stack(text_buffer, "%rax", stack_frame->stack_size);
    }
}

// void compile_assign(struct TextBuffer* text_buffer, struct AstNode* assign_node, struct StackFrame* stack_frame, enum ExpressionType type) {
//     const char* name = assign_node->name;
//     int offset = 0;
//     offset = get_variable(stack_frame, name)->offset;
//     if (assign_node->value->type == EXPRESSION_INT) {
//         struct IntNode* int_node = (struct IntNode*)assign_node->value->node;
//         char buffer[32];
//         snprintf(buffer, 32, "\tmovq $%d, %d(%%rbp)\n", int_node->value, offset);
//         add_to_text_buffer(text_buffer, buffer);
//     }
//     else if (assign_node->value->type == EXPRESSION_BINARY) {
//         compile_binary_expression(text_buffer, (struct BinaryExpressionNode*)assign_node->value->node, stack_frame);
//         char buffer[32];
//         snprintf(buffer, 32, "\tmovq %%rax, %d(%%rbp)\n", offset);
//         add_to_text_buffer(text_buffer, buffer);
//     }
//     else if (assign_node->value->type == EXPRESSION_VARIABLE) {
//         compile_expression_into_register(text_buffer, assign_node->value, stack_frame, "%rax");
//         char buffer[32];
//         snprintf(buffer, 32, "\tmovq %%rax, %d(%%rbp)\n", offset);
//         add_to_text_buffer(text_buffer, buffer);
//     }
//     else if (assign_node->value->type == EXPRESSION_FUNCTION_CALL) {
//         struct FunctionCallNode* function_call_node = (struct FunctionCallNode*)assign_node->value->node;
//         for (int i = 0; i < function_call_node->argument_count; i++) {
//             struct AstNode* argument = function_call_node->arguments[i];
//             compile_expression_into_register(text_buffer, argument, stack_frame, "%rax");
//             add_to_text_buffer(text_buffer, "\tpushq %rax\n");
//             rsp_offset -= 8;
//         }
//         char buffer[128];
//         snprintf(buffer, 128, "\tcall %s\n", function_call_node->name);
//         rsp_offset -= 8;
//         add_to_text_buffer(text_buffer, buffer);
//         char buffer2[128];
//         snprintf(buffer2, 128, "\tmovq %%rax, %d(%%rbp)\n", stack_frame->stack_size);
//         add_to_text_buffer(text_buffer, buffer2);
//         for (int i = 0; i < function_call_node->argument_count; i++) {
//             //add_to_text_buffer(text_buffer, "\tpopq %rax\n");
//             add_to_text_buffer(text_buffer, "\taddq $8, %rsp\n");
//             rsp_offset += 8;
//         }
//     }
//     else if (assign_node->value->type == EXPRESSION_STRING) {
//         struct StringNode* string_node = (struct StringNode*)assign_node->value->node;
//         struct GlobalVariable* global_variable = get_global_variable(global_scope, string_node->name);
//         char buffer[128];
//         snprintf(buffer, 128, "\tleaq .%s(%%rip), %%rax\n", global_variable->name);
//         add_to_text_buffer(text_buffer, buffer);
//         char buffer2[128];
//         snprintf(buffer2, 128, "\tmovq %%rax, %d(%%rbp)\n", stack_frame->stack_size);
//         add_to_text_buffer(text_buffer, buffer2);
//     }

// }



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
        printf("Unknown binary_expression type %s\n", debug_token_type_name(binary_expression_type));
        return "je";
    }
}

void compile_if(struct TextBuffer* text_buffer, struct IfStatementNode* if_statement_node, struct StackFrame* stack_frame) {
    struct ConditionalNode* conditional_node = if_statement_node->condition->node;

    int index = get_token_index();

    compile_expression_into_register(text_buffer,conditional_node->left, stack_frame, "%rax");

    if (conditional_node->right->type == EXPRESSION_BINARY || conditional_node->right->type == EXPRESSION_FUNCTION_CALL) {
        add_to_text_buffer(text_buffer, "\tpushq %rax\n");
        rsp_offset -= 8;
    }

    compile_expression_into_register(text_buffer, conditional_node->right, stack_frame, "%rdx");

    if (conditional_node->right->type == EXPRESSION_BINARY || conditional_node->right->type == EXPRESSION_FUNCTION_CALL) {
        add_to_text_buffer(text_buffer, "\tpopq %rax\n");
        rsp_offset += 8;
    }

    {
        add_to_text_buffer(text_buffer, "\tcmpq %rdx, %rax\n");

        const char* jump_instruction = get_jump_instruction(conditional_node->binary_expression_type);
        if (if_statement_node->else_if_count > 0) {
            char buffer[128];
            snprintf(buffer, 128, "\t%s .L%d_elseif_0\n", jump_instruction, index);
            add_to_text_buffer(text_buffer, buffer);
        }
        else if (if_statement_node->else_block) {
            char buffer[128];
            snprintf(buffer, 128, "\t%s .L%d_else\n", jump_instruction, index);
            add_to_text_buffer(text_buffer, buffer);
        }
        else {
            char buffer[128];
            snprintf(buffer, 128, "\t%s .L%d_end\n", jump_instruction, index);
            add_to_text_buffer(text_buffer, buffer);
        }
    }

    struct StackFrame* then_stack_frame = new_stack_frame(stack_frame);
    for (int i = 0; i < if_statement_node->then_block->statement_count; i++) {
        compile_statement(text_buffer, then_stack_frame, if_statement_node->then_block->statements[i]);
    }
    char buffer[128];
    snprintf(buffer, 128, "\tjmp .L%d_end\n", index);
    add_to_text_buffer(text_buffer, buffer);
    free(then_stack_frame);

    for (int i = 0; i < if_statement_node->else_if_count; i++) {
        struct ConditionalNode* elseif_conditional_node = if_statement_node->else_if_conditions[i];
        char buffer[128];
        snprintf(buffer, 128, ".L%d_elseif_%d:\n", index, i);
        add_to_text_buffer(text_buffer, buffer);
        compile_expression_into_register(text_buffer, elseif_conditional_node->left, stack_frame, "%rax");
        if (elseif_conditional_node->right->type == EXPRESSION_BINARY) {
            add_to_text_buffer(text_buffer, "\tpushq %rax\n");
            rsp_offset -= 8;
        }
        compile_expression_into_register(text_buffer, elseif_conditional_node->right, stack_frame, "%rdx");
        if (elseif_conditional_node->right->type == EXPRESSION_BINARY) {
            add_to_text_buffer(text_buffer, "\tpopq %rdx\n");
            rsp_offset += 8;
        }

        add_to_text_buffer(text_buffer, "\tcmpq %rdx, %rax\n");

        const char* jump_instruction = get_jump_instruction(elseif_conditional_node->binary_expression_type);

        if (if_statement_node->else_if_count > i + 1) {
            char buffer[128];
            snprintf(buffer, 128, "\t%s .L%d_elseif_%d\n", jump_instruction, index, i+1);
            add_to_text_buffer(text_buffer, buffer);
        }
        else if (if_statement_node->else_block) {
            char buffer[128];
            snprintf(buffer, 128, "\t%s .L%d_else\n", jump_instruction, index);
            add_to_text_buffer(text_buffer, buffer);
        }
        else {
            char buffer[128];
            snprintf(buffer, 128, "\t%s .L%d_end\n", jump_instruction, index);
            add_to_text_buffer(text_buffer, buffer);
        }


        struct StackFrame* elseif_stack_frame = new_stack_frame(stack_frame);
        for (int j = 0; j < if_statement_node->else_if_blocks[i]->statement_count; j++) {
            compile_statement(text_buffer, elseif_stack_frame, if_statement_node->else_if_blocks[i]->statements[j]);
        }

        char buffer2[128];
        snprintf(buffer2, 128, "\tjmp .L%d_end\n", index);
        add_to_text_buffer(text_buffer, buffer2);
        free(elseif_stack_frame);
    }

    if (if_statement_node->else_block) {
        printf(".L%d_else:\n", index);
        struct StackFrame* else_stack_frame = new_stack_frame(stack_frame);
        for (int j = 0; j < if_statement_node->else_block->statement_count; j++) {
            compile_statement(text_buffer, else_stack_frame, if_statement_node->else_block->statements[j]);
        }
        char buffer[128];
        snprintf(buffer, 128, "\tjmp .L%d_end\n", index);
        add_to_text_buffer(text_buffer, buffer);
        free(else_stack_frame);
    }

    char buffer3[128];
    snprintf(buffer3, 128, ".L%d_end:\n", index);
    add_to_text_buffer(text_buffer, buffer3);
}

void compile_function(struct FunctionNode* function_node, struct StackFrame* stack_frame) {
    struct StackFrame* function_stack_frame = new_stack_frame(NULL);
    struct TextBuffer* text_buffer = new_text_buffer();

    const char* name = function_node->name;

    // all of this in few lines


    for (int i = 0; i < function_node->parameter_count; i++) {
        struct StackVariable* parameter = &function_node->parameters[i];
        int size = 0;
        if (parameter->type == INT_VARIABLE) {
            size = 8;
        }
        add_variable(function_stack_frame, parameter->name, size, parameter->type, parameter->offset);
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
        rsp_offset -= stack_frame_size;
    }
    terminate_buffer(text_buffer);
    printf("%s", text_buffer->buffer);

    printf("\tleave\n");
    printf("\tret\n");
    rsp_offset += 16;
}

void compile_function_call(struct FunctionCallNode* function_call_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame) {
    for (int i = 0; i < function_call_node->argument_count; i++) {
        struct AstNode* argument = function_call_node->arguments[i];
        compile_expression_into_register(text_buffer, argument, stack_frame, "%rax");
        add_to_text_buffer(text_buffer, "\tpushq %rax\n");
        rsp_offset -= 8;
    }
    char buffer[128];
    snprintf(buffer, 128, "\tcall %s\n", function_call_node->name);
    rsp_offset -= 8;
    add_to_text_buffer(text_buffer, buffer);

    for (int i = 0; i < function_call_node->argument_count; i++) {
        //add_to_text_buffer(text_buffer, "\tpopq %rax\n");
        add_to_text_buffer(text_buffer, "\taddq $8, %rsp\n");
        rsp_offset += 8;
    }
}

void compile_return(struct ReturnNode* return_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame) {
    if (return_node->value->type == EXPRESSION_INT) {
        struct IntNode* int_node = (struct IntNode*)return_node->value->node;

        char buffer[32]; // is this big enough?
        snprintf(buffer, 32, "\tmovq $%d, %%rax\n", int_node->value);  // works for now
        add_to_text_buffer(text_buffer, buffer);
    }
    else if (return_node->value->type == EXPRESSION_BINARY) {
        compile_binary_expression(text_buffer, (struct BinaryExpressionNode*)return_node->value->node, stack_frame);
    }
    add_to_text_buffer(text_buffer, "\tleave\n");
    add_to_text_buffer(text_buffer, "\tret\n");
    rsp_offset += 16;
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
}


int main() {
    global_scope = new_global_scope();
    // generate ast tree (TODO)

    lex_all_tokens();

//TODO: use the global stack frame
    //struct StackFrame* stack_frame = new_stack_frame(NULL);


    struct TextBuffer* text_buffer = new_text_buffer();
    add_to_text_buffer(text_buffer, ".section .text\n");


    // walk ast tree (TODO)

    printf(".section .text\n");

    while(peek_next_token() && peek_next_token()->type != END) {
        struct AstNode* node = get_statement();
        //print_ast_node(node);
        compile_statement(NULL, NULL, node);
    }

    char *asm_code =
        ".globl print\n"
        "print:\n"
        "\tpushq %rbp\n"
        "\tmovq %rsp, %rbp\n"
        "\n"
        "\tmovq 16(%rbp), %rdi\n"
        "\tcall strlen_internal\n"
        "\n"
        "\tmovq %rax, %rdx\n"
        "\tmovq $1, %rax\n"
        "\tmovq $1, %rdi\n"
        "\tmovq 16(%rbp), %rsi\n"
        "\tsyscall\n"
        "\tleave\n"
        "\tret\n"
        "\n"
        ".globl slen\n"
        "strlen_internal:\n"
        "\txor %rcx, %rcx\n"
        ".loop:\n"
        "\tmovb (%rdi,%rcx,1), %al\n"
        "\ttest %al, %al\n"
        "\tje .done\n"
        "\tinc %rcx\n"
        "\tjmp .loop\n"
        ".done:\n"
        "\tmovq %rcx, %rax\n"
        "\tret\n";


    printf("%s", asm_code);

    printf(".section .data\n");
    for (int i = 0; i < global_scope->array_count; i++) {
        printf("\t.%s:\t", global_scope->variables[i].name);
        printf(".string \"%s\"\n", (char*)global_scope->variables[i].value);
    }

    // char buffer[128];
    // snprintf(buffer, 128, "\tmovq %d(%%rbp), %%rax\n", stack_frame->stack_size);
    // add_to_text_buffer(text_buffer, buffer);
    // add_to_text_buffer(text_buffer, "\tleave\n");
    // add_to_text_buffer(text_buffer, "\tret\n");


    //free(stack_frame);

// add default functions


    return 0;
}
