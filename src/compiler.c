#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "compiler.h"

void add_variable(struct StackFrame* stack_frame, char* name, int offset) {
    if (stack_frame->array_count == stack_frame->array_capacity) {
        stack_frame->array_capacity *= 2;
        if (stack_frame->array_capacity == 0) {
            stack_frame->array_capacity = 1;
        }
        printf("Realloc next size: %ld\n", stack_frame->array_capacity * sizeof(struct StackVariable));
        stack_frame->variables = realloc(stack_frame->variables, stack_frame->array_capacity * sizeof(struct StackVariable));
    }
    stack_frame->variables[stack_frame->array_count].name = name;
    stack_frame->variables[stack_frame->array_count].offset = offset;
    stack_frame->array_count++;
}

void compile_operator_expression(struct OperatorNode* operator_node, struct StackFrame* stack_frame) {
    if (operator_node->left->type == EXPRESSION_INT) {
        printf("movq $%d, %%rax\n", ((struct IntNode*)operator_node->left->node)->value);
    }
    else if (operator_node->left->type == EXPRESSION_VARIABLE) {
        char* name = ((struct VariableNode*)operator_node->left->node)->name;
        //printf("MY NAME IS: %s\n", name);
        for (int i = 0; i < stack_frame->array_count; i++) {
            if (strcmp(name, stack_frame->variables[i].name) == 0) {
                printf("movq -%d(%%rbp), %%rax\n", stack_frame->variables[i].offset);
                break;
            }
        }
    }
    else if (operator_node->left->type == EXPRESSION_OPERATOR) {
        compile_operator_expression((struct OperatorNode*)operator_node->left->node, stack_frame);
    }

	// TODO: fix this for the case where left is an expression and on the right its not
    if (operator_node->left->type == EXPRESSION_OPERATOR || operator_node->right->type == EXPRESSION_OPERATOR) {
        printf("pushq %%rax\n");
    }
    if (operator_node->right->type == EXPRESSION_INT) {
        struct IntNode* int_node = (struct IntNode*)operator_node->right->node;
        printf("movq $%d, %%rdx\n", int_node->value);
    }
    else if (operator_node->right->type == EXPRESSION_VARIABLE) {
        char* name = ((struct VariableNode*)operator_node->right->node)->name;
        for (int i = 0; i < stack_frame->array_count; i++) {
            if (strcmp(name, stack_frame->variables[i].name) == 0) {
                printf("movq -%d(%%rbp), %%rdx\n", stack_frame->variables[i].offset);
                break;
            }
        }
    }
    else if (operator_node->right->type == EXPRESSION_OPERATOR) {
        compile_operator_expression((struct OperatorNode*)operator_node->right->node, stack_frame);
    }

    if (operator_node->left->type == EXPRESSION_OPERATOR && operator_node->right->type != EXPRESSION_OPERATOR) {
        printf("popq %%rax\n");
    }
	else if (operator_node->left->type == EXPRESSION_OPERATOR || operator_node->right->type == EXPRESSION_OPERATOR) {
        printf("popq %%rdx\n");
	}
    if (operator_node->operator_type == PLUS) {
        printf("addq %%rdx, %%rax\n");
    }
    else if (operator_node->operator_type == MINUS) {
        printf("subq %%rdx, %%rax\n");
    }
    else if (operator_node->operator_type == ASTERISK) {
        printf("imulq %%rdx, %%rax\n");
    }
    else if (operator_node->operator_type == SLASH) {
        printf("movq %%rdx, %%rbx\n");
        printf("cqo\n");
        printf("idivq %%rbx\n");
    }
}


