#include <stdio.h>
#include <string.h>

#include "parse.h"

StringView sv(char *cstr)
{
    return (StringView) {
        .str = cstr,
        .count = strlen(cstr)
    };
}


void  sv_chop_right(StringView *sv, size_t n)
{
    if (n > sv->count) n = sv->count;

    sv->count -= n;
    return;
}

void sv_chop_left(StringView *sv, size_t n)
{
    if (n > sv->count) n = sv->count;

    sv->str += n;
    sv->count -= n;
    return;
}

void  set_delimiters(char *delims, const char *str)
{
    size_t len = strlen(str);

    for (size_t i = 0; i < len; i++)
    {
       delims[(int) str[i]] = 1;
    }

    return;
}

StringView svtok(StringView *sv, const char *cstr)
{
    char delim[256] = {0}; 
    set_delimiters(delim, cstr);

    StringView result;
    for (size_t i = 0; i < sv->count; i++)
    {
        if (delim[(int)sv->str[i]] == 1) 
        {
            result.str = sv->str;
            result.str[i] = '\0';
            result.count = i;

            sv_chop_left(sv, i+1);
            while (delim[(int)sv->str[0]] == 1)
                sv_chop_left(sv, 1);
            return result;
        }
    }

    result.str = sv->str;
    result.count = sv->count;

    sv_chop_left(sv, sv->count);

    return result;
}

void sv_remove_cat(StringView *sv, size_t size)
{
    sv_chop_right(sv, size);
    sv->str[sv->count] = '\0';
}

void remove_comments(char *line)
{
    if (line == NULL) { fprintf(stderr, "EMPTY line\n"); exit(1); }
    int i = 0;
    while (line[i] != '\0')
    {
        if (line[i] == '/' && line[i+1] == '/') break;
        i++;
    }

    line[i] = '\0';
}

char * copy_file(const char *file, size_t *size)
{
	FILE *fp = fopen(file, "rb");
	if (!fp) { return NULL; }

	if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL;}

	long fileSize =  ftell(fp);
	if (fileSize == -1) {fclose(fp); return NULL;}

	char *buffer = malloc(fileSize + 1);
	if (!buffer) { fclose(fp); return NULL; }

	rewind(fp);

	size_t tempSize = fread(buffer, 1, (size_t)fileSize, fp);
	if ((size_t) fileSize != tempSize) {fclose(fp); free(buffer); return NULL;}

	buffer[fileSize] = '\0';

	*size = fileSize;

	return buffer;
}

void extract_args(StringView *line, char **args, int *argCount)
{
    if (line->count == 0) return ;
    
    int i = 0;
    while (line->count > 0 && line->str[0] != '\0' && i<5)
    {
        StringView tok = svtok(line, " \t");
        if (tok.str[0] == '\0') { continue; }
        args[i] = tok.str;
        i++;
    }

    *argCount = i;

    return ;
}

void print_args(char **args, int count)
{
    if (count == 0 || args == NULL)
    {
        fprintf(stderr, "INFO: no args to print\n");
        return;
    }

    for (int i=0; i < count; i++)
        printf("(%s) ", args[i]);
    printf("-> %d token(s)\n", count);
}
