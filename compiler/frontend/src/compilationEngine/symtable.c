#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "../compilationEngine.h"

const char* varKinds[]  = { "this", "static", "local", "argument" };
const char* sysTypes[2] = { "class", "method" };

Variable make_variable(char* name, unsigned nameSize, char* type, size_t typeSize, varKind kind)
{
    return (Variable) {
        .name     = name,
        .nameSize = nameSize,
        .type     = type,
        .typeSize = typeSize,
        .kind     = kind,
        .num      = 0 
    };
}

void printV(Variable *var)
{
    printf("\tname:[%.*s], type:[%.*s], kind[%s], num[%d]\n",
            var->nameSize, var->name, 
            var->typeSize, var->type,
            varKinds[var->kind],
            var->num
            );
}

void printV0(Variable *var)
{
    printf("\tname:[this], type:[%s], kind[argument], num[%d]\n",
            var->type,
            var->num
          );
}

SymTable make_SymTable(SymType type) 
{
    return (SymTable) {
        .variables = NULL,
        .type      = type,
        .count     = 0,
        .size      = 0
    };
}

void recycle_SymTable(SymTable *syt)
{
    syt->count = 0;
    syt->size  = 0;
}

void delete_SymTable(SymTable *syt)
{
    free(syt->variables);
    syt->count = 0;
    syt->size  = 0;
}

void printT(SymTable *syt)
{
    printf("===================================\n");
    printf("\t%s levle table\n", sysTypes[syt->type]);
    printf("===================================\n");
    printf("Variables: \n");
    if (syt->variables || (syt->count == 0))
    {
        size_t i = 0;
        if (syt->type == METHOD)
            printV0(&syt->variables[i++]);
        for (; i < syt->count; i++)
            printV(&syt->variables[i]);
    }
    else 
        printf("\tnone\n");

    printf("\ncount:[%zu], size:[%zu]\n", syt->count, syt->size);
    printf("-----------------------------------\n\n\n\n");
}


void error_SymTable(SymType type, const char* msg)
{
    fprintf(stderr, "\033[31m" "[ERROR] : %s table : %s\n", sysTypes[type], msg);
}

bool grow_SymTable(SymTable *syt)
{
    size_t newSize = (syt->size == 0) ? 8 : syt->size * 2;
    Variable *tempVars = realloc(syt->variables, sizeof(Variable) * newSize);
    if (!tempVars)
    {
        error_SymTable(syt->type, "Resizing");
        return false;
    }

    syt->variables = tempVars;
    syt->size = newSize;
    return true;
}

bool append(SymTable *syt, Variable *var, unsigned *i)
{
    if (syt->count >= syt->size)
    {
        if (!grow_SymTable(syt)) 
        {
            error_SymTable(syt->type, "Adding a variable");
            fprintf(stderr, "\033[33m" "Variable entry\t --> " "\033[0m");
            printV(var);
            return false;
        }
    }

    syt->variables[syt->count].name     = var->name;
    syt->variables[syt->count].nameSize = var->nameSize;
    syt->variables[syt->count].type     = var->type;
    syt->variables[syt->count].typeSize = var->typeSize;
    syt->variables[syt->count].kind     = var->kind;
    syt->variables[syt->count].num      = (*i)++;
    syt->count++;
    return true;
}

int lookup_SymTable(SymTable *syt, char* varName, int nameSize)
{
 //   printf("\033[32m" "searching for ['%.*s']\n" "\033[0m", nameSize, varName);
    if (!syt->variables || syt->count <= 0) return -1;
    for (size_t i = 0; i < syt->count; i++)
    {
        if ((syt->variables[i].nameSize == nameSize)  &&
                (strncmp(syt->variables[i].name, varName, syt->variables[i].nameSize) == 0))
            return (int) i;
    }

    return -1;
}

bool lookup_and_print_var(SymTable *methodT, SymTable *classT,
        char* varName, int nameSize,
        FILE *outfile)
{
    if (methodT->type != METHOD || classT->type != CLASS_)
    {
        fprintf(stderr, "\033[30m" "[ERROR] : lookup_var : USAGE : <method table>, <class table>, ...\n" "\033[0m");
        return false;
    }

    int x = 0;
    if ((x = lookup_SymTable(methodT, varName, nameSize)) != -1)
    {
        fprintf(outfile, "%s %d\n", varKinds[methodT->variables[x].kind], 
                methodT->variables[x].num);
//        printf("Method Table    -->");
//        printV(&methodT->variables[x]);
        return true;
    }
    else if ((x = lookup_SymTable(classT, varName, nameSize)) != -1)
    {
        fprintf(outfile, "%s %d\n", varKinds[classT->variables[x].kind],
                classT->variables[x].num);
//        printf("Class Table    -->");
//        printV(&classT->variables[x]);
        return true;
    }
       
    error_SymTable(METHOD, "Variable not found");
    error_SymTable(CLASS_, "Variable not found");
    fprintf(stderr, "\033[33m" "[ERROR] : Unknown variable : '%.*s' \033[0m\n", (unsigned) nameSize, varName);
    return false;
}

