#ifndef LEXER_H
#define LEXER_H

#include "variable.h"

enum TokenType {
    IDENT,
    INT,
    LONG,
    STRING,
    CHAR,

    ASSIGN,
    PLUS,
    MINUS,
    ASTERISK,
    SLASH,
    MODULO,
    BANG,

    COMMA,
    DOT,
    SEMICOLON,
    COLON,
    AT,
    AS,

    ARROW,

    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,
    LBRACKET,
    RBRACKET,

    IF,
    ELSE,
    ELSEIF,

    TRUE,
    FALSE,

    EQ,
    NEQ,
    LT,
    LTE,
    GT,
    GTE,

    LOGICAL_AND,
    LOGICAL_OR,
    LOGICAL_XOR,

    BITWISE_AND,
    BITWISE_OR,
    BITWISE_XOR,
    BITWISE_LEFT_SHIFT,
    BITWISE_RIGHT_SHIFT,

    FUNCTION,
    LET,
    CONST,
    RETURN,
    BREAK,
    CONTINUE,
    STRUCT,
    WHILE,
    FOR,

    INT_TYPE,
    LONG_TYPE,
    CHAR_TYPE,
    BOOL_TYPE,
    STRING_TYPE,
    PTR_TYPE,

    NEW,

    END
};

extern const char* input_text;

const char* debug_token_type_name(enum TokenType type);

struct Token {
    enum TokenType type;
    void *data;
    int line_count;
    int column_count;
};

char get_curr_character();
char get_next_character();

void skip_whitespace();
bool isCharacter();
bool isDigit();

void lex_all_tokens();

struct Token* get_next_token();
struct Token* peek_next_token();

void consume_next_token();
void unconsume_token();
struct Token* expect_token(enum TokenType type);

int get_token_index();

#endif // LEXER_H