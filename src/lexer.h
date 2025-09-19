#ifndef LEXER_H
#define LEXER_H

enum TokenType {
    IDENT,
    INT,
    STRING,

    ASSIGN,
    PLUS,
    MINUS,
    ASTERISK,
    SLASH,
    BANG,

    COMMA,
    SEMICOLON,
    COLON,

    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,

    IF,
    ELSE,
    ELSEIF,

    TRUE,
    FALSE,

    EQ,
    NEQ,
    LT,
    GT,

    FUNCTION,
    LET,
    RETURN,

    INT_TYPE,//TODO: find better name

    END
};

const char* debug_token_type_name(enum TokenType type);

struct Token {
    enum TokenType type;
    void *data;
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
struct Token* expect_token(enum TokenType type);

// TODO: maybe find some better way to id stuff
int get_token_index();

#endif // LEXER_H