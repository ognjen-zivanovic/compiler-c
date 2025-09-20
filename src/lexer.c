#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "string.h"
#include "lexer.h"

const char* debug_token_type_name(enum TokenType type) {
    switch (type) {
    case IDENT:
        return "IDENT";
    case INT:
        return "INT";
    case STRING:
        return "STRING";
    case ASSIGN:
        return "ASSIGN";
    case PLUS:
        return "PLUS";
    case MINUS:
        return "MINUS";
    case ASTERISK:
        return "ASTERISK";
    case SLASH:
        return "SLASH";
    case BANG:
        return "BANG";
    case COMMA:
        return "COMMA";
    case SEMICOLON:
        return "SEMICOLON";
    case LPAREN:
        return "LPAREN";
    case RPAREN:
        return "RPAREN";
    case LBRACE:
        return "LBRACE";
    case RBRACE:
        return "RBRACE";
    case FUNCTION:
        return "FUNCTION";
    case LET:
        return "LET";
    case IF:
        return "IF";
    case ELSE:
        return "ELSE";
    case RETURN:
        return "RETURN";
    case TRUE:
        return "TRUE";
    case FALSE:
        return "FALSE";
    case EQ:
        return "EQ";
    case NEQ:
        return "NEQ";
    case LT:
        return "LT";
    case GT:
        return "GT";
    case COLON:
        return "COLON";
    case INT_TYPE:
        return "INT_TYPE";
    default:
        return "UNKNOWN";
    }
}

const char *input_text = "\
fn main() { \
    let a = 5 + add(7, 12); \
    print(\"Hello, World!\"); \
} \
fn add(x: int, y: int) { \
    return x + y; \
} \
";

//const char *input_text = "let a = 5; let b = a; let c = 2 * a + b;";

// const char *input_text = "let five = 5;"
//                       "let ten = 10;"
//                       "let add = fn(x, y) {"
//                       "x + y;"
//                       "};"
//                       "let result = add(five, ten);"
//                       "!-/*5;"
//                       "5 < 10 > 5;"
//                       "if (5 < 10) {"
//                       "return true;"
//                       "} else {"
//                       "return false;"
//                       "}"
//                       "10 == 10;"
//                       "10 != 10;";

int lexer_position = 0;
int text_size = 0;

// TODO: fix for EOF

char get_curr_character() {
    if (lexer_position >= text_size) {
        return '\0';
    }
    return input_text[lexer_position];
}
char get_next_character() {
    if (lexer_position >= text_size) {
        return '\0';
    }
    return input_text[lexer_position + 1];
}

void skip_whitespace() {
    while (lexer_position < strlen(input_text) &&
            (input_text[lexer_position] == ' ' || input_text[lexer_position] == '\t' || input_text[lexer_position] == '\n' || input_text[lexer_position] == '\r')) {
        lexer_position++;
    }
}

bool isCharacter() {
    char curr = get_curr_character();
    return (curr >= 'a' && curr <= 'z') || (curr >= 'A' && curr <= 'Z') ||
           curr == '_';
}

bool isDigit() {
    char curr = get_curr_character();
    return (curr >= '0' && curr <= '9');
}


struct Token* tokens;
int token_count = 0;
int token_capacity = 0;
int token_index = 0;

int get_token_index() {
    return token_index;
}

char* read_string() {
    char* value;
    int size = 0;
    if (get_next_character() != '"') {
        lexer_position++;
        value = malloc(1);
        value[0] = get_curr_character();
        lexer_position++;
        size++;
        while (get_curr_character() != '"') {
            value = realloc(value, size + 1);
            value[size] = get_curr_character();
            size++;
            lexer_position++;
        }
    }
    value = realloc(value, size + 1);
    value[size] = '\0';

    printf("LOADED STRING: %s\n", value);
    return value;
}

void lex_next_token(struct Token* new_token) {
    skip_whitespace();

    if (isCharacter()) {
        size_t capacity = 1;
        size_t length = 0;
        char *token_text = malloc(capacity);
        if (!token_text) {
            fprintf(stderr, "Initial malloc failed\n");
            exit(1);
        }
        while (lexer_position < strlen(input_text)) {
            char curr = get_curr_character();
            if (!isCharacter()) {
                break;
            }
            // Need to resize?
            if (length + 1 >= capacity) { // +1 to leave space for null terminator
                capacity *= 2;
                char *new_token_text = realloc(token_text, capacity);
                if (!new_token_text) {
                    fprintf(stderr, "Realloc failed\n");
                    free(token_text);
                    exit(1);
                }
                token_text = new_token_text;
            }

            token_text[length++] = curr;
            lexer_position++;
        }

        // Null-terminate
        token_text[length] = '\0';
        if (strcmp(token_text, "let") == 0) {
            new_token->type = LET;
        }
        else if (strcmp(token_text, "fn") == 0) {
            new_token->type = FUNCTION;
        }
        else if (strcmp(token_text, "if") == 0) {
            new_token->type = IF;
        }
        else if (strcmp(token_text, "else") == 0) {
            new_token->type = ELSE;
        }
        else if (strcmp(token_text, "elseif") == 0) {
            new_token->type = ELSEIF;
        }
        else if (strcmp(token_text, "return") == 0) {
            new_token->type = RETURN;
        }
        else if (strcmp(token_text, "int") == 0) {
            new_token->type = INT_TYPE;
        }
        else {
            new_token->type = IDENT;
            new_token->data = token_text;
        }

        if (!new_token->type == IDENT) {
            free(token_text);
        }
    }
    else if (isDigit()) {
        int* value = (int*)malloc(sizeof(int));
        *value = 0;
        while (lexer_position < strlen(input_text)) {
            char curr = get_curr_character();
            if (!(isDigit() || curr == '.')) {
                break;
            }

            int digit = curr - '0';
            *value *= 10;
            *value += digit;
            lexer_position++;
        }
        new_token->type = INT;
        new_token->data = value;
    }
    else {
        char curr = get_curr_character();

        if (curr == '"') {
            char* value = read_string();
            new_token->type = STRING;
            new_token->data = value;
        }
        else if (curr == '+') {
            new_token->type = PLUS;
        }
        else if (curr == '-') {
            new_token->type = MINUS;
        }
        else if (curr == '*') {
            new_token->type = ASTERISK;
        }
        else if (curr == '/') {
            new_token->type = SLASH;
        }
        else if (curr == ',') {
            new_token->type = COMMA;
        }
        else if (curr == '(') {
            new_token->type = LPAREN;
        }
        else if (curr == ')') {
            new_token->type = RPAREN;
        }
        else if (curr == '{') {
            new_token->type = LBRACE;
        }
        else if (curr == '}') {
            new_token->type = RBRACE;
        }
        else if (curr == '<') {
            new_token->type = LT;
        }
        else if (curr == '>') {
            new_token->type = GT;
        }
        else if (curr == ':') {
            new_token->type = COLON;
        }
        else if (curr == ';') {
            new_token->type = SEMICOLON;
        }
        else if (curr == '=') {
            char next = get_next_character();
            if (next == '=') {
                new_token->type = EQ;
                lexer_position++;
            }
            else {
                new_token->type = ASSIGN;
            }
        }
        else if (curr == '!') {
            char next = get_next_character();
            if (next == '=') {
                new_token->type = NEQ;
                lexer_position++;
            }
            else {
                new_token->type = BANG;
            }
        }
        else if (curr == '\0') {
            new_token->type = END;
        }
        else {
            printf("Unknown character %c\n", get_curr_character());
        }

        lexer_position++;
    }
    printf("TOKEN: %s\n", debug_token_type_name(new_token->type));
}

void lex_all_tokens() {
    text_size = strlen(input_text);
    while (lexer_position < text_size) {
        if (token_count >= token_capacity) {
            token_capacity *= 2;
            if (token_capacity == 0) {
                token_capacity = 1;
            }
            tokens = realloc(tokens, token_capacity * sizeof(struct Token));
        }
        lex_next_token(&tokens[token_count]);
        token_count++;
    }
}


struct Token* get_next_token() {
    if (token_index >= token_count) {
        return NULL;
    }
    return &tokens[token_index++];
}

struct Token* peek_next_token() {
    if (token_index >= token_count) {
        return NULL;
    }
    return &tokens[token_index];
}

struct Token* expect_token(enum TokenType type) {
    struct Token* token = get_next_token();
    if (token->type != type) {
        fprintf(stderr, "Expected token %s, got %s\n", debug_token_type_name(type), debug_token_type_name(token->type));
        int* a = NULL;
        *a = 5;
        exit(1);
    }
    return token;
}

void consume_next_token() {
    token_index++;
}