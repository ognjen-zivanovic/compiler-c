#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "lexer.h"
#include "ast.h"
#include "compiler.h"

const char* read_file(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Could not open file %s\n", filename);
        exit(1);
    }
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    char* buffer = (char*)malloc(size + 1);
    fread(buffer, size, 1, file);
    fclose(file);
    buffer[size] = '\0';
    return buffer;
}

int main(int argc, char** argv) {
    fprintf(stderr, "=================== START OF COMPILER =======================\n");

    if (argc >= 1) {
        // load input file
        input_text = read_file(argv[1]);
    }
    else {
        fprintf(stderr, "No input file specified\n");
        exit(1);
    }
    fprintf(stderr, "Size of enum VariableType: %ld\n", sizeof(enum VariableType));
    global_scope = new_global_scope();

    struct_registry = (struct StructRegistry*)malloc(sizeof(struct StructRegistry));
    memset(struct_registry, 0, sizeof(struct StructRegistry));

    function_registry = (struct FunctionRegistry*)malloc(sizeof(struct FunctionRegistry));
    memset(function_registry, 0, sizeof(struct FunctionRegistry));

    struct FunctionSignature* print_signature = add_signature(function_registry);
    print_signature->name = "print";
    print_signature->return_type = VOID;
    add_parameter(print_signature, "str", STRING_VARIABLE);

    struct FunctionSignature* int_to_str_signature = add_signature(function_registry);
    int_to_str_signature->name = "int_to_str";
    int_to_str_signature->return_type = STRING_VARIABLE;
    add_parameter(int_to_str_signature, "int", INT_VARIABLE);

    //struct FunctionSignature* long_to_str_signature = add_signature(function_registry);
    //to_str_signature->name = "long_to_str";
    //to_str_signature->return_type = STRING_VARIABLE;
    //add_parameter(to_str_signature, "long", INT_VARIABLE);

    lex_all_tokens();

    //struct TextBuffer* text_buffer = new_text_buffer();
    //add_to_text_buffer(text_buffer, ".section .text\n");


    printf(".section .text\n");
    printf(".extern malloc\n");
    printf(".extern realloc\n");
    printf(".extern snprintf\n");
    printf(".extern strcmp\n");

    while(peek_next_token() && peek_next_token()->type != END) {
        struct AstNode* node = get_statement();
        //print_ast_node(node);
        compile_statement(NULL, NULL, node, NULL, NULL);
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

        ".globl strlen_internal\n"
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
        "\tret\n"

        ".globl long_to_str\n"
        "long_to_str:\n"
        "\tpush %rbp\n"
        "\tmovq %rsp, %rbp\n"
        "\tmovq %rax, %rbx\n"
        "\tmovq $16, %rdi\n"
        "\tcall malloc\n"
        "\tmovq %rax, %rdi\n"
        "\tmovq %rbx, %rcx\n"
        "\tmovq $16, %rsi\n"
        "\tleaq .snlong(%rip), %rdx\n"
        "\txor %al, %al\n"
        "\tmovq %rdi, %rbx\n"
        "\tcall snprintf\n"
        "\tmovq %rbx, %rax\n"
        "\tleave\n"
        "\tret\n"

        ".globl int_to_str\n"
        "int_to_str:\n"
        "\tpush %rbp\n"
        "\tmovq %rsp, %rbp\n"
        "\tmovl %eax, %ebx\n"
        "\tmovq $16, %rdi\n"
        "\tcall malloc\n"
        "\tmovq %rax, %rdi\n" // rdi = pointer to buffer
        "\tmovslq %ebx, %rcx\n" // rcx = value
        "\tmovq $16, %rsi\n" // rsi = size of buffer
        "\tleaq .snint(%rip), %rdx\n" // rdx = format string
        "\txor %al, %al\n" // al = 0 (zero)
        "\tmovq %rdi, %rbx\n" // rbx = pointer to buffer
        "\tcall snprintf\n" // call snprintf
        "\tmovq %rbx, %rax\n" // rax = pointer to buffer
        "\tleave\n" // restore stack frame
        "\tret\n"; // return



    //TODO TODO TODO TODO: add function declarations
    //TODO: add exit(1) and error() functions
    //TODO: add comments
    //TODO: add char_to_str
    //TODO: function overloading
    //TODO: add loading text from file

    printf("%s", asm_code);

    printf(".section .data\n");
    for (int i = 0; i < global_scope->array_count; i++) {
        enum VariableType variable_type = global_scope->variables[i].type;
        if (is_const(variable_type)) {
            continue;
        }
        printf("\t.%s:\t", global_scope->variables[i].name);
        if (is_pointer(variable_type) || is_array(variable_type)) {
            printf(".quad %ld\n", *(long*)global_scope->variables[i].value);
        }
        else if (variable_type == STRING_LITERAL_VARIABLE) {
            printf(".string \"%s\"\n", (char*)global_scope->variables[i].value);
        }
        else if (variable_type == STRING_VARIABLE) {
            printf(".quad .%s\n", (char*)global_scope->variables[i].value);
        }
        else if (variable_type == INT_VARIABLE) {
            printf(".quad %d\n", *(int*)global_scope->variables[i].value);
        }
        else if (variable_type == CHAR_VARIABLE) {
            fprintf(stderr, "Char %c in asscii is %d\n", *(char*)global_scope->variables[i].value, (int)(*(char*)global_scope->variables[i].value));
            printf(".byte %d\n", (int)(*(char*)global_scope->variables[i].value));
        }
    }
    printf("\t.snlong:\t.string \"%%ld\"\n"); // TODO: find a name better than snint
    printf("\t.snint:\t.string \"%%d\"\n"); // TODO: find a name better than snint

    // char buffer[128];
    // snprintf(buffer, 128, "\tmovq %d(%%rbp), %%rax\n", stack_frame->stack_size);
    // add_to_text_buffer(text_buffer, buffer);
    // add_to_text_buffer(text_buffer, "\tleave\n");
    // add_to_text_buffer(text_buffer, "\tret\n");

    //free(stack_frame);

// add default functions

    fprintf(stderr, "==================== END OF COMPILER ========================\n");

    return 0;
}
