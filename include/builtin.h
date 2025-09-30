#ifndef BUILTIN_H
#define BUILTIN_H

const char* print_asm_code =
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
        "\tret\n";

const char* strlen_internal_asm_code = 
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
        "\tret\n";
    
const char* long_to_str_asm_code =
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
        "\tleaq .long_fmt(%rip), %rdx\n"
        "\txor %al, %al\n"
        "\tmovq %rdi, %rbx\n"
        "\tcall snprintf\n"
        "\tmovq %rbx, %rax\n"
        "\tleave\n"
        "\tret\n";

const char* int_to_str_asm_code =
        ".globl int_to_str\n"
        "int_to_str:\n"
        "\tpush %rbp\n"
        "\tmovq %rsp, %rbp\n"
        "\tmovl %eax, %ebx\n"
        "\tmovq $16, %rdi\n"
        "\tcall malloc\n"
        "\tmovq %rax, %rdi\n"
        "\tmovslq %ebx, %rcx\n"
        "\tmovq $16, %rsi\n"
        "\tleaq .int_fmt(%rip), %rdx\n"
        "\txor %al, %al\n"
        "\tmovq %rdi, %rbx\n"
        "\tcall snprintf\n"
        "\tmovq %rbx, %rax\n"
        "\tleave\n"
        "\tret\n";

const char* char_to_str_asm_code =
        ".globl char_to_str\n"
        "char_to_str:\n"
        "\tpushq %rbp\n"
        "\tmovq %rsp, %rbp\n"
        "\tmovb %al, %bl\n"
        "\tmovq $16, %rdi\n"
        "\tcall malloc\n"
        "\tmovq %rax, %rdi\n"
        "\tmovb %bl, (%rdi)\n"
        "\tmovb $0, 1(%rdi)\n"
        "\tmovq %rdi, %rax\n"
        "\tleave\n"
        "\tret\n";

#endif
