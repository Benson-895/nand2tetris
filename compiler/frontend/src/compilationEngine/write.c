#include <stdio.h>
#include <string.h>

#include "../compilationEngine.h"
#include "../tokenizer.h"

void write_Push(FILE *outFile, char* segment, int i)
{
    fprintf(outFile, "\tpush %s %d\n", segment, i);
}

void write_Pop(FILE *outFile, char* segment, int i)
{
    fprintf(outFile, "\tpop  %s %d\n", segment, i);
}

void write_Arithmetic(FILE *outFile, char symbol)
{
    if (symbol == '+')
        fprintf(outFile, "\tadd\n");
    else if (symbol == '-')
        fprintf(outFile, "\tsub\n");
    else if (symbol == '=')
        fprintf(outFile, "\teq\n");
    else if (symbol == '>')
        fprintf(outFile, "\tgt\n");
    else if (symbol == '<')
        fprintf(outFile, "\tlt\n");
    else if (symbol == '~')
        fprintf(outFile, "\tnot\n");
    else if (symbol == '|')
        fprintf(outFile, "\tor\n");
    else if (symbol == '&')
        fprintf(outFile, "\tand\n");
    else if (symbol == '/')
        fprintf(outFile, "\tcall Math.divide 2\n");
    else if (symbol == '*')
        fprintf(outFile, "\tcall Math.multiply 2\n");
    else
        fprintf(outFile, "[ERROR]: unknown operator: '%c'\n", symbol);
}

void write_Label(FILE *outFile, char* label, int i)
{
    fprintf(outFile, "\tlabel %s%d\n", label, i);
}

void write_Goto(FILE *outFile, char* label, int i)
{
    fprintf(outFile, "\tgoto %s%d\n", label, i);
}

void write_If(FILE *outFile, char* label, int i)
{
    fprintf(outFile, "\tif-goto %s%d\n", label, i);
}

void write_Call(FILE *outFile, char* name, int nameSize, 
        char* name2, int nameSize2, 
        int nArgs)
{
    if (name2)
            fprintf(outFile, "\tcall %.*s.%.*s %d\n", 
                    nameSize, name, nameSize2, name2, nArgs);
    else
        fprintf(outFile, "\tcall %s %d\n", name, nArgs);
}

void write_Function(FILE *outFile, char* className, char* funcName, int nVars)
{
    fprintf(outFile, "\nfunction %s.%s %d\n", className, funcName, nVars);
}

void write_Return(FILE *outFile)
{
    fprintf(outFile, "\treturn\n");
}

void write_Constant(FILE *outFile, Token *tk)
{
    switch (tk->type)
    {
        case KEYWORD:
            if (strncmp(tk->start, "this", tk->size) == 0)
                write_Push(outFile, "pointer", 0);
            else if (strncmp(tk->start, "true", tk->size) == 0)
            {
                write_Push(outFile, "constant", 1);
                fprintf(outFile, "\tneg\n");
            }
            else if (strncmp(tk->start, "false", tk->size) == 0 ||
                    strncmp(tk->start, "null", tk->size) == 0)
                write_Push(outFile, "constant", 0);
            break;

        case INT_CONST:
            fprintf(outFile, "\tpush constant %.*s\n", tk->size, tk->start);
            break;

        case STRING_CONST:
            write_Push(outFile, "constant", tk->size);
            write_Call(outFile, "String.new", 0, NULL, 0, 1);
            for (int i=0; i < tk->size; i++)
            {
                write_Push(outFile, "constant", (unsigned char) *(tk->start + i));
                write_Call(outFile, "String.appendChar", 0, NULL, 0, 2);
            }
            break;

            // just to be safe
            //  default case
        default:
            fprintf(outFile, "[ERROR] : %.*s </error>\n", tk->size, tk->start);
    }
    
}

