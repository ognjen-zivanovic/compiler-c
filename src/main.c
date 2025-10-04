#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "lexer.h"
#include "ast.h"
#include "compiler.h"
#include "builtin.h"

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

    struct FunctionSignature* long_to_str_signature = add_signature(function_registry);
    long_to_str_signature->name = "long_to_str";
    long_to_str_signature->return_type = STRING_VARIABLE;
    add_parameter(long_to_str_signature, "long", LONG_VARIABLE);

    struct FunctionSignature* char_to_str_signature = add_signature(function_registry);
    char_to_str_signature->name = "char_to_str";
    char_to_str_signature->return_type = STRING_VARIABLE;
    add_parameter(char_to_str_signature, "char", CHAR_VARIABLE);

    struct FunctionSignature* read_signature = add_signature(function_registry);
    read_signature->name = "read_file";
    read_signature->return_type = STRING_VARIABLE;
    add_parameter(read_signature, "str", STRING_VARIABLE);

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


    //TODO TODO TODO TODO: add function declarations
    //TODO: add exit(1) and error() functions
    //TODO: add comments
    //TODO: add loading text from file
    //TODO: make new zero out data
    //TODO: add null as global 

    printf("%s", print_asm_code);
    printf("%s", strlen_internal_asm_code);
    printf("%s", long_to_str_asm_code);
    printf("%s", int_to_str_asm_code);
    printf("%s", char_to_str_asm_code);
    printf("%s", read_asm_code);

    printf(".section .data\n");
    for (int i = 0; i < global_scope->array_count; i++) {
        enum VariableType variable_type = global_scope->variables[i].type;
        if (is_const(variable_type)) {
            continue;
        }
        if (variable_type == STRING_LITERAL_VARIABLE) {
            continue;
        }
        printf("\t.%s:\t", global_scope->variables[i].name);
        if (is_pointer(variable_type) || is_array(variable_type)) {
            printf(".quad %ld\n", *(long*)global_scope->variables[i].value);
        }
        else if (variable_type == STRING_VARIABLE) {
            printf(".quad .%s\n", (char*)global_scope->variables[i].value);
        }
        else if (variable_type == INT_VARIABLE) {
            printf(".quad %d\n", *(int*)global_scope->variables[i].value);
        }
        else if (variable_type == LONG_VARIABLE) {
            printf(".quad %lld\n", *(long long*)global_scope->variables[i].value);
        }
        else if (variable_type == CHAR_VARIABLE) {
            printf(".byte %d\n", (int)(*(char*)global_scope->variables[i].value));
        }
    }
    printf(".section .rodata\n");
    for (int i = 0; i < global_scope->array_count; i++) {
        enum VariableType variable_type = global_scope->variables[i].type;
        if (is_const(variable_type)) {
            continue;
        }
        if (variable_type == STRING_LITERAL_VARIABLE) {
            printf("\t.%s:\t", global_scope->variables[i].name);
            printf(".string \"%s\"\n", (char*)global_scope->variables[i].value);
        }
    }
    printf("\t.long_fmt:\t.string \"%%ld\"\n");
    printf("\t.int_fmt:\t.string \"%%d\"\n");

    printf(".section .bss\n");
    printf("\tfile_statbuf:\t.skip 144\n");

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
