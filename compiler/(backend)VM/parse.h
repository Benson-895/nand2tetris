#include <stdlib.h>

#ifndef PARSE
#define PARSE


typedef struct 
{
    char *str;
    size_t count;
} StringView;

StringView sv(char *cstr);
StringView svtok(StringView *sv, const char *cstr);
void sv_remove_cat(StringView *sv, size_t size);
void remove_comments(char *line);
int check_delimiter(const char c, const char *delimiters);

#define __print_sv(s) printf("|%.*s|\n", (int)(s).count, (s).str)

char * copy_file(const char *file, size_t *size);

void extract_args(StringView *sv, char **tokens, int *argCount);
void print_args(char **args, int count);


#endif
