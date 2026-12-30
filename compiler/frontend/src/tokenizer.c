#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#include "tokenizer.h"

void init_Scanner(char *file, Scanner *sc)
{
    sc->start = file;
    sc->current = file;
    sc->line = 1;
}

static const char *keywords[] = {
    "class",
    "constructor",
    "function",
    "method",
    "field",
    "static",
    "var",
    "int",
    "char",
    "boolean",
    "void",
    "true",
    "false",
    "null",
    "this",
    "let",
    "do",
    "if",
    "else",
    "while",
    "return"
};

static int lookup_keyword(Scanner *sc)
{
    long size = 0;
    for (size_t i=0; i<21; i++)
    {
        size = strlen(keywords[i]);
        if (size != (sc->current - sc->start))
           continue; 

        if(memcmp(keywords[i], sc->start, size) == 0)
            return 1;
    }
    return 0;
}

char symbols[256];
void load_symbols()
{
    const char jackSymbols[] = { 
        '{', '}', '(', ')', '[', ']',
        '.', ',', ';', '+', '-', '*', '/',
        '&', '|', '<', '>', '=', '~'
    };
    for (size_t i=0; i<19; i++)
        symbols[(unsigned char) jackSymbols[i]] = 1;
}

static int is_int_const(Scanner *sc, char *cstr)
{
   long size = sc->current - sc->start;
    // 32767 is 5 chars
   if (size <= 5 && size > 0)
   {
        memcpy(cstr, sc->start, size);
        cstr[size] = '\0';
        char *saveptr = NULL;
        long x = strtol(cstr, &saveptr, 10);
        if (*saveptr == '\0' && (x >= 0) && (x <= 32767))
            return 1;
   }
    return 0;
}

static int advance(Scanner *sc)
{
    if (*sc->current == '\0')
    {
//       printf("[INFO] : END OF FILE\n");
         return 0;
    }

    sc->current += 1;
    return 1;
}

static void remove_comments(Scanner *sc)
{
    // single line comments
    if (*sc->current == '/' && *(sc->current + 1) == '/')
    {
        while (*sc->current != '\n'){ if(!advance(sc)) return;}
        // increment line count
        sc->line += 1;
        if(!advance(sc)) return; // takes it outside of comment indicators
    }
    // multi line comments
    else if (*sc->current == '/' && *(sc->current + 1) == '*')
    {
        while (!(*sc->current == '*' && *(sc->current + 1) == '/'))
        {
            if (*sc->current == '\n') sc->line += 1;
            if(!advance(sc)) return;
        }
        if(!advance(sc)) return; // takes it to '/' after '*' 
        if(!advance(sc)) return; // takes it outside the comment 
    }
 
    // comments follow each other.
    if ((*sc->current == '/' && *(sc->current + 1) == '/') ||
        (*sc->current == '/' && *(sc->current + 1) == '*'))
        remove_comments(sc);
   return;
}

static void skip_whitespace(Scanner *sc)
{
    while (isspace((unsigned char)*sc->current))
    {
        if (*sc->current == '\n') sc->line += 1;
        if(!advance(sc)) return;
    }
    return;
}

void remove_spaceNcomments(Scanner *sc)
{
    // case 1: |space| |comment|
    // case 2: |comment| |space|
    
    // remove_whitespace -> remove_comments, handles case 1
    // case 2 is the reverse of case 1
    // case 2 can be handled by doing the process allover again 
    // this helps prevent empty tokens
    skip_whitespace(sc);
    remove_comments(sc);
    if (isspace(*sc->current) ||
        (*sc->current == '/' && *(sc->current + 1) == '/') ||
        (*sc->current == '/' && *(sc->current + 1) == '*'))
        remove_spaceNcomments(sc);
        
}

static Token make_token(TokenType type, Scanner *sc)
{
   Token token = {.type = type,
            .start = sc->start,
            // size == 1 if the token is a symbol or an identifier 
            .size = ((sc->current - sc->start) > 0) ? (sc->current - sc->start) : 1,
            .line = sc->line
   };
   return token;
}

static Token make_token_type_string_const(Scanner *sc)
{
    Token token = {.type = STRING_CONST,
                .start = sc->start + 1,
                // sc->current - 1 to exclude the closing quotation marks
                .size = (sc->current-1) - sc->start,
                .line = sc->line
    };
    if (!advance(sc)) return token;
    sc->start = sc->current;
    return token;
}

/*
static int isint(char c)
{
    if (c >= 48 && c <= 57) return 1;
    return 0;
}
*/

static Token classify_token(Scanner *sc, char *cstr)
{
    if (lookup_keyword(sc))
        return make_token(KEYWORD, sc); // make a token and exit
    else if (is_int_const(sc, cstr))
        return make_token(INT_CONST, sc);
    else // identifier
    {
        //if (isint(*sc->start))
        if (isdigit((unsigned char)*sc->start))
            return make_token(ERROR, sc);
        return make_token(IDENTIFIER, sc); 
    }
    return make_token(ERROR, sc);
}


static Token tokenize(Scanner *sc, char *cstr)
{
   for (;;)
    {
        if (*sc->start == '"')
        {
            if (!advance(sc)) return make_token(ERROR, sc);   
            while (*sc->current != '"') 
                if (!advance(sc)) 
                    return make_token(ERROR, sc);
            return make_token_type_string_const(sc);
        }
        // checks what is between sc->start and sc->current
        // returns an KEYWORD, INT_CONST, IDENTIFIER and ERROR (in case of an error)
        else if (isspace(*sc->current))
        {
            return classify_token(sc, cstr);
        }
        else if (symbols[(unsigned) *sc->current] == 1) // is a hack symbol
        {
            if ((sc->current - sc->start) == 0)
            {
                advance(sc);
                return make_token(SYMBOL, sc);
            }
            return classify_token(sc, cstr);
        }

        if (!advance(sc)) break;
    }

    return make_token(ERROR, sc);
}

Token next_token(Scanner *sc, char *cstr)
{
    remove_spaceNcomments(sc);
    sc->start = sc->current;
    return tokenize(sc, cstr);
}

void print_token(Token *tk, FILE *outFile)
{
    switch (tk->type)
    {
        case KEYWORD:
            if (strncmp(tk->start, "this", tk->size) == 0)
                fprintf(outFile, "pointer 0\n");
            else if (strncmp(tk->start, "true", tk->size) == 0)
                fprintf(outFile, "constant 1\n" "\tneg\n");
            else if (strncmp(tk->start, "false", tk->size) == 0 ||
                    strncmp(tk->start, "null", tk->size) == 0)
                fprintf(outFile, "constant 0\n");
            break;
            
         case SYMBOL:
            if (tk->start[0] == '+')
                fprintf(outFile, "\tadd\n");
            else if (tk->start[0] == '-')
                fprintf(outFile, "\tsub\n");
            else if (tk->start[0] == '=')
                fprintf(outFile, "\teq\n");
            else if (tk->start[0] == '>')
                fprintf(outFile, "\tgt\n");
            else if (tk->start[0] == '<')
                fprintf(outFile, "\tlt\n");
            else if (tk->start[0] == '~')
                fprintf(outFile, "\tnot\n");
            else if (tk->start[0] == '|')
                fprintf(outFile, "\tor\n");
            else if (tk->start[0] == '&')
                fprintf(outFile, "\tand\n");
            else if (tk->start[0] == '/')
                fprintf(outFile, "\tcall Math.divide 2\n");
            else if (tk->start[0] == '*')
                fprintf(outFile, "\tcall Math.multiply 2\n");
            else
                fprintf(outFile, "%.*s\n", tk->size, tk->start);
            break;

        case IDENTIFIER:
            fprintf(outFile, "%.*s\n", tk->size, tk->start);
            break;

        case INT_CONST:
            fprintf(outFile, "constant %.*s\n", tk->size, tk->start);
            break;

        case STRING_CONST:
            fprintf(outFile, "\tpush constant %d\n" "\tcall String.new 1\n", tk->size);
            for (int i=0; i < tk->size; i++)
            {
                fprintf(outFile, "\tpush constant %d\n" "\tcall String.appendChar 2\n",
                        (unsigned char)*(tk->start + i));
            }
            break;

            // just to be safe
            //  default case
        case ERROR:
            fprintf(outFile, "<error> %.*s </error>\n", tk->size, tk->start);
    }
}

