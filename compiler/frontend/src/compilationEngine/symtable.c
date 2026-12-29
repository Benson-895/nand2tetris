#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "../compilationEngine.h"

const char* varKinds[]  = { "this", "static", "local", "argument" };
const char* sysTypes[2] = { "class", "subroutine" };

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

SymTable make_SymTable(SymType type) 
{
    return (SymTable) {
        .variables = NULL,
        .type      = type,
        .count     = 0,
        .size      = 0
    };
}

void recycle_SymTable(SymTable *sym)
{
    sym->count = 0;
    sym->size  = 0;
}

void delete_SymTable(SymTable *sym)
{
    free(sym->variables);
    sym->count = 0;
    sym->size  = 0;
}

void printT(SymTable *sym)
{
    printf("===================================\n");
    printf("\t%s levle table\n", sysTypes[sym->type]);
    printf("===================================\n");
    printf("Variables: \n");
    if (sym->variables || (sym->count == 0))
    {
        for (size_t i=0; i < sym->count; i++)
            printV(&sym->variables[i]);
    }
    else 
        printf("\tnone\n");

    printf("\ncount:[%zu], size:[%zu]\n", sym->count, sym->size);
    printf("-----------------------------------\n\n\n\n");
}


void error_SymTable(SymType type, const char* msg)
{
    fprintf(stderr, "\033[31m" "[ERROR] : %s table : %s\n", sysTypes[type], msg);
}

bool grow_SymTable(SymTable *sym)
{
    size_t newSize = (sym->size == 0) ? 8 : sym->size * 2;
    Variable *tempVars = realloc(sym->variables, sizeof(Variable) * newSize);
    if (!tempVars)
    {
        error_SymTable(sym->type, "Resizing");
        return false;
    }

    sym->variables = tempVars;
    sym->size = newSize;
    return true;
}

bool append(SymTable *sym, Variable *var, unsigned *i)
{
    if (sym->count >= sym->size)
    {
        if (!grow_SymTable(sym)) 
        {
            error_SymTable(sym->type, "Adding a variable");
            fprintf(stderr, "\033[33m" "Variable entry\t --> " "\033[0m");
            printV(var);
            return false;
        }
    }

    sym->variables[sym->count].name     = var->name;
    sym->variables[sym->count].nameSize = var->nameSize;
    sym->variables[sym->count].type     = var->type;
    sym->variables[sym->count].typeSize = var->typeSize;
    sym->variables[sym->count].kind     = var->kind;
    sym->variables[sym->count].num      = (*i)++;
    sym->count++;
    return true;
}

int lookup_SymTable(SymTable *sym, char* varName, int nameSize)
{
 //   printf("\033[32m" "searching for ['%.*s']\n" "\033[0m", nameSize, varName);
    if (!sym->variables || sym->count <= 0) return -1;
    for (size_t i = 0; i < sym->count; i++)
    {
        if ((sym->variables[i].nameSize == nameSize)  &&
                (strncmp(sym->variables[i].name, varName, sym->variables[i].nameSize) == 0))
            return (int) i;
    }

    return -1;
}

int lookup_and_print_var(SymTable *subroutineT, SymTable *classT,
        char* varName, int nameSize,
        FILE *outfile)
{
    if (subroutineT->type != SUBROUTINE || classT->type != CLASS_)
    {
        fprintf(stderr, "\033[30m" "[ERROR] : lookup_var : USAGE : <method table>, <class table>, ...\n" "\033[0m");
        return false;
    }

    int x = 0;
    if ((x = lookup_SymTable(subroutineT, varName, nameSize)) != -1)
    {
       fprintf(outfile, "%s %d\n", varKinds[subroutineT->variables[x].kind], 
                subroutineT->variables[x].num);
//        printf("Subroutine Table    -->");
//        printV(&subroutineT->variables[x]);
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
       
//    error_SymTable(METHOD, "Variable not found");
//    error_SymTable(CLASS_, "Variable not found");
//    fprintf(stderr, "\033[33m" "[ERROR] : Unknown variable : '%.*s' \033[0m\n", (unsigned) nameSize, varName);
    return false;
}

