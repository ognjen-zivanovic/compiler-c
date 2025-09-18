#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "ast.h"
#include "compiler.h"


int main() {



    // struct AstBlock* block = malloc(sizeof(struct AstBlock));
    // memset(block, 0, sizeof(struct AstBlock));

    // generate ast tree (TODO)

    lex_all_tokens();

    struct StackFrame* stack_frame = malloc(sizeof(struct StackFrame));
    memset(stack_frame, 0, sizeof(struct StackFrame));


    printf("    .section .text\n.globl main\n");
    printf("main:\n");
    printf("pushq %%rbp\n");
    printf("movq %%rsp, %%rbp\n");

    // walk ast tree (TODO)



    while(peek_next_token() && peek_next_token()->type != END) {
        struct AstNode* node = get_statement();
        print_ast_node(node);
        // if (node->type == STATEMENT_LET) {
        //     struct LetNode* let_node = (struct LetNode*)node->node;
        //     char* name = let_node->name;
        //     if (let_node->value->type == EXPRESSION_INT) {
        //         struct IntNode* int_node = (struct IntNode*)let_node->value->node;
        //         stack_frame->stack_size += 8;
        //         printf("movq $%d, -%d(%%rbp)\n", int_node->value, stack_frame->stack_size);

        //         add_variable(stack_frame, name, stack_frame->stack_size);
        //     }
        //     else if (let_node->value->type == EXPRESSION_OPERATOR) {
        //         compile_operator_expression((struct OperatorNode*)let_node->value->node, stack_frame);

        //         stack_frame->stack_size += 8;
        //         printf("movq %%rax, -%d(%%rbp)\n", stack_frame->stack_size);
        //         add_variable(stack_frame, name, stack_frame->stack_size);
        //     }
        // }
		// else if (node->type == STATEMENT_ASSIGN) {
		// 	struct AssignNode* assign_node = (struct AssignNode*)node->node;
		// 	char* name = assign_node->name;
		// 	int offset = -1;
		// 	for (int i = 0; i < stack_frame->array_count; i++) {
		// 		if (strcmp(name, stack_frame->variables[i].name) == 0) {
		// 			offset = stack_frame->variables[i].offset;
		// 			break;
		// 		}
		// 	}
		// 	if (assign_node->value->type == EXPRESSION_INT) {
		// 		struct IntNode* int_node = (struct IntNode*)assign_node->value->node;
		// 		printf("movq $%d, -%d(%%rbp)\n", int_node->value, offset);
		// 	}
		// 	else if (assign_node->value->type == EXPRESSION_OPERATOR) {
		// 		compile_operator_expression((struct OperatorNode*)assign_node->value->node, stack_frame);

		// 		printf("movq %%rax, -%d(%%rbp)\n", offset);
		// 	}
		// }
    }



    printf("movq -%d(%%rbp), %%rax\n", stack_frame->stack_size);
    printf("leave\n");
    printf("ret\n");

    free(stack_frame);


    return 0;
}
