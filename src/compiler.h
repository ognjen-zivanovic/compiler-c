#ifndef COMPILER_H
#define COMPILER_H

#include <stdint.h> 
#include "ast.h"
#include "variable.h"

struct TextBuffer {
    char* buffer;
    int buffer_size;
    int buffer_capacity;
};

extern int rsp_offset;

struct TextBuffer* new_text_buffer();
void add_to_text_buffer_impl(struct TextBuffer* buffer, const char* text);
void add_to_text_buffer_impl_debug(struct TextBuffer* buffer, const char* text, const char* file, int line);
void terminate_buffer(struct TextBuffer* buffer);

enum VariableType compile_expression_into_register(struct TextBuffer* text_buffer, struct AstNode* node, struct StackFrame* stack_frame, char reg, enum ExpressionType type);
enum VariableType compile_binary_expression(struct TextBuffer* text_buffer, struct BinaryExpressionNode* binary_expression_node, struct StackFrame* stack_frame);
enum VariableType compile_unary_expression(struct TextBuffer* text_buffer, struct UnaryExpressionNode* unary_expression_node, struct StackFrame* stack_frame, enum ExpressionType type);

void put_qword_on_stack(struct TextBuffer* text_buffer, uint64_t value, int offset);
void put_lword_on_stack(struct TextBuffer* text_buffer, uint32_t value, int offset);
void put_byte_on_stack(struct TextBuffer* text_buffer, uint8_t value, int offset);
void put_register_on_stack(struct TextBuffer* text_buffer, char reg, enum VariableType type, int offset);

const char* get_register_for_type(char reg, enum VariableType type);
const char* get_register_for_size(char reg, int size);

void compile_assign(struct TextBuffer* text_buffer, struct AssignNode* assign_node, struct StackFrame* stack_frame, enum AstNodeType type);

const char* get_jump_instruction(enum TokenType binary_expression_type);
void compile_block(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstBlock* block);

void compile_if_jump(struct TextBuffer* text_buffer, struct IfStatementNode* if_statement_node, int index, int i);
void compile_if_block(struct TextBuffer* text_buffer, struct AstBlock* if_block, struct StackFrame* stack_frame, int index);

void compile_function(struct FunctionNode* function_node, struct StackFrame* stack_frame);
enum VariableType compile_function_call(struct FunctionCallNode* function_call_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame, char reg, enum ExpressionType type);

void compile_return(struct ReturnNode* return_node, struct TextBuffer* text_buffer, struct StackFrame* stack_frame);

void compile_statement(struct TextBuffer* text_buffer, struct StackFrame* stack_frame, struct AstNode* node);
#endif // COMPILER_H