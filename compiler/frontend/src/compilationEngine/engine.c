#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#include "../compilationEngine.h"
#include "../tokenizer.h"


void engine_advance(Engine *e)
{
    e->currentToken = next_token(&e->sc, e->intCheck);
}

void engine_print(Engine *e, const char* cstr)
{
    fprintf(e->out, "\t%s\n", cstr);
}


void engine_push_token(Engine *e, const char* cstr)
{
    fprintf(e->out, "\t%s ", cstr);
    print_token(&e->currentToken, e->out);
}

static Token engine_peek_next_token(Engine *e)
{
    char* tempCurrent = e->sc.current;
    int tempLine = e->sc.line;
    Token tempToken = next_token(&e->sc, e->intCheck);
    e->sc.line = tempLine;
    e->sc.current = tempCurrent; 

    return tempToken;
}

void engine_print_error(Engine *e, const char *msg)
{
    fprintf(e->out, "[ERROR] : LINE %d : %s\n", 
            e->currentToken.line, msg);
}

char engine_peek_next_char(Engine *e)
{
    Token temp = engine_peek_next_token(e);
    return *temp.start;
}

bool engine_check_type(Engine *e, TokenType type)
{
    return (e->currentToken.type == type);
}

bool engine_check_keyword(Engine *e, const char *keyword)
{
    if (!engine_check_type(e, KEYWORD)) return false;
    
    size_t size = strlen(keyword);
    if (e->currentToken.size != (int)size) return false;
    return (memcmp(e->currentToken.start, keyword, size) == 0);
}

bool engine_check_symbol(Engine *e, const char symbol)
{
    if (!engine_check_type(e, SYMBOL)) return false;
    return (e->currentToken.start[0] == symbol);
}

bool engine_expect_symbol(Engine *e, const char symbol)
{
    if (engine_check_symbol(e, symbol))
    {
        engine_advance(e);
        return true;
    }

    fprintf(e->out, "[ERROR] : LINE %d : EXPECTED SYMBOL '%c'\n",
            e->currentToken.line, symbol );
    return false;
}
