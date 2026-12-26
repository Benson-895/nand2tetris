#ifndef TOKENS_H
#define TOKENS_H

#include <stdio.h>

typedef enum
{
    KEYWORD,
    SYMBOL,
    IDENTIFIER,
    INT_CONST,
    STRING_CONST,
    ERROR
} TokenType;

typedef struct 
{
    TokenType type;
    char *start;
    int size;   // for printing
    int line;
} Token;

/*
 *  The scanner goes through the file buffer grabbing tokens whilst ignoring whitespace
 */
typedef struct
{
    char *start;
    char *current;
    int line;
} Scanner;


// loads jack symbols into an array for fast lookup
void load_symbols();

// ==========  scanner  ================
// initializes the scanner to the start of the file buffer and sets line to zero
void init_Scanner(char *file, Scanner *sc);
void remove_spaceNcomments(Scanner *sc);

// =========  token  =========
// consumes the next token through the scanner
Token next_token(Scanner *sc, char *cstr);
// outputs the current consumed token to the output .xml file
void print_token(Token *tk, FILE *outFile);

#endif  // TOKENS_H
