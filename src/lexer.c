#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <limits.h>
#include "string.h"
#include "lexer.h"

const char* debug_token_type_name(enum TokenType type) {
    // this can be an array
    switch (type) {
    case IDENT:
        return "IDENT";
    case INT:
        return "INT";
    case LONG:
        return "LONG";
    case STRING:
        return "STRING";
    case CHAR:
        return "CHAR";
    case ASSIGN:
        return "ASSIGN";
    case PLUS:
        return "PLUS";
    case MINUS:
        return "MINUS";
    case ASTERISK:
        return "ASTERISK";
    case AT:
        return "AT";
    case AS:
        return "AS";
    case SLASH:
        return "SLASH";
    case MODULO:
        return "MODULO";
    case BANG:
        return "BANG";
    case COMMA:
        return "COMMA";
    case DOT:
        return "DOT";
    case ARROW:
        return "ARROW";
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
    case LBRACKET:
        return "LBRACKET";
    case RBRACKET:
        return "RBRACKET";
    case FUNCTION:
        return "FUNCTION";
    case CONST:
        return "CONST";
    case LET:
        return "LET";
    case WHILE:
        return "WHILE";
    case FOR:
        return "FOR";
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
    case LTE:
        return "LTE";
    case GT:
        return "GT";
    case GTE:
        return "GTE";
    case COLON:
        return "COLON";
    case INT_TYPE:
        return "INT_TYPE";
    case LONG_TYPE:
        return "LONG_TYPE";
    case CHAR_TYPE:
        return "CHAR_TYPE";
    case BOOL_TYPE:
        return "BOOL_TYPE";
    case STRING_TYPE:
        return "STRING_TYPE";
    case LOGICAL_AND:
        return "LOGICAL_AND";
    case LOGICAL_OR:
        return "LOGICAL_OR";
    case LOGICAL_XOR:
        return "LOGICAL_XOR";
    case BITWISE_AND:
        return "BITWISE_AND";
    case BITWISE_OR:
        return "BITWISE_OR";
    case BITWISE_XOR:
        return "BITWISE_XOR";
    case BITWISE_LEFT_SHIFT:
        return "BITWISE_LEFT_SHIFT";
    case BITWISE_RIGHT_SHIFT:
        return "BITWISE_RIGHT_SHIFT";
    case NEW:
        return "NEW";
    case STRUCT:
        return "STRUCT";
    default:
        fprintf(stderr, "Unknown token type %d\n", type);
        return "UNKNOWN";
    }
}

/*
"\
fn main() {\
    for (let i = 0; i < 10; i = i + 1) {\
        let s = \"\\t\" + \"Five moree: \" + int_to_str(i) + \"Hello\" + \" world\" + \"test\" + int_to_str(i) + \"\\n\";\
        print(s);\
    }\
    print(\"\\n\");\
}\
";

const char* input_text_ne_veruj = "\
let a = \"Global string\\n\";\
fn main() {\
    print(a);\
    a = \"New string\\n\";\
    print(a);\
}\
";

const char* input_text_pr = "\
struct Test {\
    a: int,\
    b: int*,\
    c: char,\
    d: int,\
}\
let cnt = 0;\
fn main() {\
    let test = new Test*;\
    test->a = 55;\
    test->b = new int*;\
    *(test->b) = 69;\
    test->d = (test->a) * (*(test->b));\
    cnt = cnt + 129;\
    print(int_to_str(test->d));\
    print(\"\\n\");\
    print(int_to_str(cnt));\
\
    for (let i = 0; i < 10; i = i + 1) {\
        print(int_to_str(i));\
        print(\"\\n\");\
    }\
}\
";

const char *input_text_big = "\
fn fib(x: int): int {\
    if (x < 2) {\
        return 1;\
    }\
    return fib(x - 1) + fib(x - 2);\
}\
\
fn my_fav_str(x: int): str {\
    if (x < 10) {\
        return \"My favorite number is less than 10\\n\";\
    } \
    else {\
        return \"My favorite number is greater than 10\\n\";\
    } \
}\
let a = 5; \
fn main() { \
    let b = 26 * 6;\
    let c = a | b; \
\
    let d = 216 / 19; \
    print(int_to_str(d));\
    print(\"\\n\");\
\
    let first = my_fav_str(18);\
    print(first); \
    print(my_fav_str(2)); \
\
    let ff = fib(20) * c;\
    print(int_to_str(ff));\
\
}\
";

const char *input_text_hello = "\
fn main() { \
    print(\"HELLO WORLD\\n\"); \
}";
*/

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

const char* input_text;
int lexer_position = 0;
int text_size = 0;

int line_number = 1;
int index_of_last_newline = -1;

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
    while (lexer_position < text_size &&
            (input_text[lexer_position] == ' ' || input_text[lexer_position] == '\t' || input_text[lexer_position] == '\n' || input_text[lexer_position] == '\r')) {
        if (input_text[lexer_position] == '\n') {
            index_of_last_newline = lexer_position;
            line_number++;
        }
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

void unconsume_token() {
    token_index--;
}



char* read_string() {
    int size = 0;
    int capacity = 4;
    char* value = malloc(capacity);
    lexer_position++;
    char prev = '\0';
    char curr = get_curr_character();
    while (prev == '\\' || curr != '\"') {
        if (size + 2 >= capacity) {
            capacity *= 2;
            value = realloc(value, capacity);
        }
        value[size] = curr;
        size++;
        lexer_position++;
        if (prev == '\\') {
            prev = '\0';
        } 
        else {
            prev = curr;
        }
        curr = get_curr_character();
    }
    value[size] = '\0';
    return value;
}

char* read_char() {
    lexer_position++;
    char curr = get_curr_character();
    char* value = (char*)malloc(1);
    if (curr == '\\') {
        lexer_position++;
        char curr = get_curr_character();
        if (curr == '\'') {
            *value = '\'';
        }
        else if (curr == '"') {
            *value = '"';
        }
        else if (curr == '\\') {
            *value = '\\';
        }
        else if (curr == 'n') {
            *value = '\n';
        }
        else if (curr == 't') {
            *value = '\t';
        }
        else if (curr == 'r') {
            *value = '\r';
        }
        else if (curr == '0') {
            *value = '\0';
        }
        else {
            fprintf(stderr, "Unknown escape sequence \\%c\n", curr);
            exit(1);
        }
    }
    else {
        *value = curr; 
    }
    lexer_position++;
    if (get_curr_character() != '\'') {
        fprintf(stderr, "Too many characters in char literal\n");
        exit(1);
    }

    return value;
}

void lex_next_token(struct Token* new_token) {
    skip_whitespace();

    new_token->line_count = line_number;
    new_token->column_count = lexer_position - index_of_last_newline;

    if (isCharacter()) {
        size_t capacity = 1;
        size_t length = 0;
        char *token_text = malloc(capacity);
        if (!token_text) {
            fprintf(stderr, "Initial malloc failed\n");
            exit(1);
        }
        while (lexer_position < text_size) {
            char curr = get_curr_character();
            if (!(isCharacter() || isDigit())) {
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
        else if (strcmp(token_text, "const") == 0) {
            new_token->type = CONST;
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
        else if (strcmp(token_text, "break") == 0) {
            new_token->type = BREAK;
        }
        else if (strcmp(token_text, "continue") == 0) {
            new_token->type = CONTINUE;
        }
        else if (strcmp(token_text, "while") == 0) {
            new_token->type = WHILE;
        }
        else if (strcmp(token_text, "for") == 0) {
            new_token->type = FOR;
        }
        else if (strcmp(token_text, "new") == 0) {
            new_token->type = NEW;
        }
        else if (strcmp(token_text, "struct") == 0) {
            new_token->type = STRUCT;
        }
        else if (strcmp(token_text, "int") == 0) {
            new_token->type = INT_TYPE;
        }
        else if (strcmp(token_text, "long") == 0) {
            new_token->type = LONG_TYPE;
        }
        else if (strcmp(token_text, "char") == 0) {
            new_token->type = CHAR_TYPE;
        }
        else if (strcmp(token_text, "bool") == 0) {
            new_token->type = BOOL_TYPE;
        }
        else if (strcmp(token_text, "str") == 0) {
            new_token->type = STRING_TYPE;
        }
        else if (strcmp(token_text, "ptr") == 0) {
            new_token->type = PTR_TYPE;
        }
        else if (strcmp(token_text, "as") == 0) {
            new_token->type = AS;
        }
        else if (strcmp(token_text, "true") == 0) {
            new_token->type = TRUE;
        }
        else if (strcmp(token_text, "false") == 0) {
            new_token->type = FALSE;
        }
        else {
            new_token->type = IDENT;
            new_token->data = token_text;
        }

        if (new_token->type != IDENT) {
            free(token_text);
        }
    }
    else if (isDigit()) {
        long long* value = (long long*)malloc(sizeof(long long));
        *value = 0;
        while (lexer_position < text_size) {
            char curr = get_curr_character();
            if (!(isDigit() || curr == '.')) {
                break;
            }

            long long digit = curr - '0';
            *value *= 10;
            *value += digit;
            lexer_position++;
        }
        if (*value > INT_MAX || *value < INT_MIN) {
            new_token->type = LONG;
            new_token->data = value;
        }
        else {
            new_token->type = INT;
            new_token->data = value;
        }
    }
    else {
        char curr = get_curr_character();
        if (curr == '"') {
            char* value = read_string();
            new_token->type = STRING;
            new_token->data = value;
        }
        else if (curr == '\'') {
            char* value = read_char();
            new_token->type = CHAR;
            new_token->data = value;
        }
        else if (curr == '+') {
            new_token->type = PLUS;
        }
        else if (curr == '-') {
            char next = get_next_character();
            if (next == '>') {
                lexer_position++;
                new_token->type = ARROW;
            }
            else {
                new_token->type = MINUS;
            }
        }
        else if (curr == '*') {
            new_token->type = ASTERISK;
        }
        else if (curr == '/') {
            new_token->type = SLASH;
        }
        else if (curr == '%') {
            new_token->type = MODULO;
        }
        else if (curr == ',') {
            new_token->type = COMMA;
        }
        else if (curr == '.') {
            new_token->type = DOT;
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
        else if (curr == '[') {
            new_token->type = LBRACKET;
        }
        else if (curr == ']') {
            new_token->type = RBRACKET;
        }
        else if (curr == '@') {
            new_token->type = AT;
        }
        else if (curr == '<') {
            char next = get_next_character();
            if (next == '=') {
                new_token->type = LTE;
                lexer_position++;
            }
            else if (next == '<') {
                new_token->type = BITWISE_LEFT_SHIFT;
                lexer_position++;
            }
            else {
                new_token->type = LT;
            }
        }
        else if (curr == '>') {
            char next = get_next_character();
            if (next == '=') {
                new_token->type = GTE;
                lexer_position++;
            }
            else if (next == '>') {
                new_token->type = BITWISE_RIGHT_SHIFT;
                lexer_position++;
            }
            else {
                new_token->type = GT;
            }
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
        else if (curr == '&') {
            char next = get_next_character();
            if (next == '&') {
                new_token->type = LOGICAL_AND;
                lexer_position++;
            }
            else {
                new_token->type = BITWISE_AND;
            }
        }
        else if (curr == '|') {
            char next = get_next_character();
            if (next == '|') {
                new_token->type = LOGICAL_OR;
                lexer_position++;
            }
            else {
                new_token->type = BITWISE_OR;
            }
        }
        else if (curr == '^') {
            char next = get_next_character();
            if (next == '^') {
                new_token->type = LOGICAL_XOR;
                lexer_position++;
            }
            else {
                new_token->type = BITWISE_XOR;
            }
        }
        else if (curr == '\0') {
            new_token->type = END;
        }
        else {
            fprintf(stderr, "Unknown character %c\n", get_curr_character());
        }

        lexer_position++;
    }
    //fprintf(stderr, "TOKEN: %s %d %d\n", debug_token_type_name(new_token->type), new_token->line_count, new_token->column_count);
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
        fprintf(stderr, "Line %d, column %d\n", token->line_count, token->column_count);
        int* a = NULL;
        *a = 5;
        exit(1);
    }
    return token;
}

void consume_next_token() {
    token_index++;
}