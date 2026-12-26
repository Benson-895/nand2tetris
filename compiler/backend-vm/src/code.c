#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "code.h"
#include "parse.h"

static const char *SegmentPointer[] = {"SP", "LCL", "ARG", "THIS", "THAT", "16", "R5"};

char* select_SegmentPointer(SegmentType sgmt)
{
    // I don't want to disregard SegmentPointer's constness
    // But I am OK with a temp value.
    const char* temp = SegmentPointer[sgmt];
    return temp;
}

void init_stackPointer(FILE *fp)
{
    fprintf(fp, "@256\n");
    fprintf(fp, "D=A\n");
    fprintf(fp, "@ SP\n");
    fprintf(fp, "M=D\n");
}

void terminate_program(FILE *fp)
{
    fprintf(fp, "(P_END)\n");
    fprintf(fp, "@P_END\n");
    fprintf(fp, "0;JMP\n");
}


void push_constant(FILE *fp, int num)
{
    fprintf(fp, "@%d\n", num);
    fprintf(fp, "D=A\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");
}

void pop_constant(FILE *fp)
{
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M-1\n");
    fprintf(fp, "A=M\n");
    fprintf(fp, "D=M\n");
}

void add(FILE *fp)
{
    pop_constant(fp);

    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D+M\n");
}

void sub(FILE *fp)
{
    pop_constant(fp);

    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=M-D\n");
}

void eq(FILE *fp, int *lbl)
{
    pop_constant(fp);

    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "D=M-D\n");
    fprintf(fp, "@eq%d_CONTINUE\n", *lbl);
    fprintf(fp, "D; JEQ\n");
    
    fprintf(fp, "@SP\n");
    fprintf(fp, "   A=M-1\n");
    fprintf(fp, "   M=0\n");
    fprintf(fp, "@eq%d_END\n", *lbl);
    fprintf(fp, "0; JMP\n");

    fprintf(fp, "(eq%d_CONTINUE)\n", *lbl);
    fprintf(fp, "@SP\n");
    fprintf(fp, "   A=M-1\n");
    fprintf(fp, "   M=-1\n");

    fprintf(fp, "(eq%d_END)\n", *lbl);

    (*lbl)++;
}


void gt(FILE *fp, int *lbl)
{
    pop_constant(fp);

    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "D=M-D\n");
    fprintf(fp, "@gt%d_CONTINUE\n", *lbl);
    fprintf(fp, "D; JGT\n");
    
    fprintf(fp, "@SP\n");
    fprintf(fp, "   A=M-1\n");
    fprintf(fp, "   M=0\n");
    fprintf(fp, "@gt%d_END\n", *lbl);
    fprintf(fp, "0; JMP\n");

    fprintf(fp, "(gt%d_CONTINUE)\n", *lbl);
    fprintf(fp, "@SP\n");
    fprintf(fp, "   A=M-1\n");
    fprintf(fp, "   M=-1\n");

    fprintf(fp, "(gt%d_END)\n", *lbl);

    (*lbl)++;
}

void lt(FILE *fp, int *lbl)
{
    pop_constant(fp);

    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "D=M-D\n");
    fprintf(fp, "@lt%d_CONTINUE\n", *lbl);
    fprintf(fp, "D; JLT\n");
    
    fprintf(fp, "@SP\n");
    fprintf(fp, "   A=M-1\n");
    fprintf(fp, "   M=0\n");
    fprintf(fp, "@lt%d_END\n", *lbl);
    fprintf(fp, "0; JMP\n");

    fprintf(fp, "(lt%d_CONTINUE)\n", *lbl);
    fprintf(fp, "@SP\n");
    fprintf(fp, "   A=M-1\n");
    fprintf(fp, "   M=-1\n");

    fprintf(fp, "(lt%d_END)\n", *lbl);

    (*lbl)++;
}

void neg(FILE *fp)
{
    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=-M\n");
}

void And(FILE *fp)
{
    pop_constant(fp);

    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D&M\n");
}

void Or(FILE *fp)
{
    pop_constant(fp);

    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D|M\n");
}

void Not(FILE *fp)
{
    fprintf(fp, "@SP\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=!M\n");
}



// ###########     MEMORY ACCESS     #########
void push_segment(FILE *fp, SegmentType sgmt, int i, char *file)
{
    fprintf(fp, "@%d\n", i);
    fprintf(fp, "D=A\n");
    char *segment = select_SegmentPointer(sgmt);
    if ( strcmp(segment, "16")==0) // static
    {
        fprintf(fp, "@%s.%d\n", file, i);
    }
    else
    {
        fprintf(fp, "@%s\n", segment);

        if (strcmp(segment, "R5") == 0) // temp
            fprintf(fp, "A=D+A\n");
        else
            fprintf(fp, "A=D+M\n");
    }
    
    fprintf(fp, "D=M\n");

    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");
}

void pop_segment(FILE *fp, SegmentType sgmt, int i, char *file)
{
    char *segment = select_SegmentPointer(sgmt);
    if ( strcmp(segment, "16")==0) // static
    {
        pop_constant(fp);
        fprintf(fp, "@%s.%d\n", file, i);
        fprintf(fp, "M=D\n");

        return;
    }
    else
    {
        fprintf(fp, "@%d\n", i);
        fprintf(fp, "D=A\n");
        fprintf(fp, "@%s\n", segment);

        if (strcmp(segment, "R5") == 0) // temp
            fprintf(fp, "D=D+A\n");
        else
            fprintf(fp, "D=D+M\n");
    }   

    fprintf(fp, "@R13\n");
    fprintf(fp, "M=D\n");

    pop_constant(fp);

    fprintf(fp, "@R13\n");
    fprintf(fp, "A=M\n");
    fprintf(fp, "M=D\n");
}

void push_pointer(FILE *fp, int i)
{
    if (i == 0) 
        fprintf(fp, "@THIS\n");
    if (i == 1)
        fprintf(fp, "@THAT\n");

    fprintf(fp, "D=M\n");

    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");
}

void pop_pointer(FILE *fp, int i)
{
    pop_constant(fp);

    if (i == 0) 
        fprintf(fp, "@THIS\n");
    if (i == 1)
        fprintf(fp, "@THAT\n");

    fprintf(fp, "M=D\n");
}


// #################################################################################
void put_label(FILE *fp, const char* cstr)
{
    fprintf(fp, "(%s)\n", cstr);
}

void put_goto(FILE *fp, const char* cstr)
{
    fprintf(fp, "@%s\n", cstr);
    fprintf(fp, "0; JMP\n");
}

void put_if_goto(FILE *fp, const char *cstr)
{
   pop_constant(fp);

   fprintf(fp, "@%s\n", cstr);
   fprintf(fp, "D; JNE\n");
}



// #################################################################################
void put_call(FILE *fp, const char *cstr, int nArgs, const char *flbl, int *count) {
    // 1. Push the return address label
    fprintf(fp, "@%s$ret.%d\n", flbl, *count);
    fprintf(fp, "D=A\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");

    // 2. Push LCL pointer
    fprintf(fp, "@LCL\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");

    // 3. Push ARG pointer
    fprintf(fp, "@ARG\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");

    // 4. Push THIS pointer
    fprintf(fp, "@THIS\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");

    // 5. Push THAT pointer
    fprintf(fp, "@THAT\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=M+1\n");
    fprintf(fp, "A=M-1\n");
    fprintf(fp, "M=D\n");

    // 6. Reposition ARG: ARG = SP - 5 - nArgs
    fprintf(fp, "@SP\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@5\n");
    fprintf(fp, "D=D-A\n");
    fprintf(fp, "@%d\n", nArgs);
    fprintf(fp, "D=D-A\n");
    fprintf(fp, "@ARG\n");
    fprintf(fp, "M=D\n");

    // 7. Reposition LCL: LCL = SP
    fprintf(fp, "@SP\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@LCL\n");
    fprintf(fp, "M=D\n");

    // 8. Goto callee function
    fprintf(fp, "@%s\n", cstr);
    fprintf(fp, "0; JMP\n");

    // 9. Declare the return label
    fprintf(fp, "(%s$ret.%d)\n", flbl, *count);
    (*count)++;
}

void put_function(FILE *fp, const char *cstr, int nVars)
{
    put_label(fp, cstr);

    // initializing the local variables to zero
    for (int i=0; i<nVars; i++)
    {
        push_constant(fp, 0);
    }
}

void put_return(FILE *fp)
{   
    // R14 = endframe = LCL
    fprintf(fp, "@LCL\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@R14\n");
    fprintf(fp, "M=D\n"); 

    // R15 = retAddr = *(endframe - 5)
    fprintf(fp, "@R14\n");
    fprintf(fp, "D=M\n"); 
    fprintf(fp, "@5\n");
    fprintf(fp, "A=D-A\n");
    fprintf(fp, "D=M\n"); 
    fprintf(fp, "@R15\n");
    fprintf(fp, "M=D\n");

    // *ARG = pop()
    // you can substitute this block of code with pop_segment
    pop_constant(fp);
    fprintf(fp, "@ARG\n");
    fprintf(fp, "A=M\n");
    fprintf(fp, "M=D\n");

    // SP = ARG + 1
    fprintf(fp, "@ARG\n");
    fprintf(fp, "D=M+1\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=D\n");

    // THAT = *(endframe - 1)
    fprintf(fp, "@R14\n");
    fprintf(fp, "A=M-1\n"); 
    fprintf(fp, "D=M\n");
    fprintf(fp, "@THAT\n");
    fprintf(fp, "M=D\n"); 

    // THIS = *(endframe - 2)
    fprintf(fp, "@R14\n");
    fprintf(fp, "D=M\n"); 
    fprintf(fp, "@2\n");
    fprintf(fp, "A=D-A\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@THIS\n");
    fprintf(fp, "M=D\n"); 

    // ARG = *(endframe - 3)
    fprintf(fp, "@R14\n");
    fprintf(fp, "D=M\n"); 
    fprintf(fp, "@3\n");
    fprintf(fp, "A=D-A\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@ARG\n");
    fprintf(fp, "M=D\n"); 

    // LCL = *(endframe - 4)
    fprintf(fp, "@R14\n");
    fprintf(fp, "D=M\n"); 
    fprintf(fp, "@4\n");
    fprintf(fp, "A=D-A\n");
    fprintf(fp, "D=M\n");
    fprintf(fp, "@LCL\n");
    fprintf(fp, "M=D\n"); 

    fprintf(fp, "@R15\n");
    fprintf(fp, "A=M\n");
    fprintf(fp, "0; JMP\n");
}

void boostrap(FILE *fp)
{
    fprintf(fp, "@256\n");
    fprintf(fp, "D=A\n");
    fprintf(fp, "@SP\n");
    fprintf(fp, "M=D\n");
    
    int t = 0;
    put_call(fp, "Sys.init", 0, "Sys.init", &t);
}

// #################################################################################
// ################################################################################
// ################################################################################

const hashEntry VMinstructions[] = {
    {.key="add", .inst = C_ARITHMETIC, .ftype = FUNC_MATH, .fn.math = add},
    {.key="sub", .inst = C_ARITHMETIC, .ftype = FUNC_MATH, .fn.math = sub},
    {.key="neg", .inst = C_ARITHMETIC, .ftype = FUNC_MATH, .fn.math = neg},
    {.key="and", .inst = C_ARITHMETIC, .ftype = FUNC_MATH, .fn.math = And},
    {.key="or",  .inst = C_ARITHMETIC, .ftype = FUNC_MATH, .fn.math  = Or},
    {.key="not", .inst = C_ARITHMETIC, .ftype = FUNC_MATH, .fn.math = Not},
    
    {.key="constant", .inst = C_PUSH, .ftype = FUNC_POINTER_PUSH, .fn.pointer = push_constant},
    {.key="constant", .inst = C_POP, .ftype = FUNC_POINTER_POP,  .fn.math    = pop_constant},      // a bit misleading but easier to implement
    {.key="pointer",  .inst = C_PUSH, .ftype = FUNC_POINTER_PUSH, .fn.pointer = push_pointer},
    {.key="pointer",  .inst = C_POP, .ftype = FUNC_POINTER_POP,  .fn.pointer = pop_pointer},

    {.key="gt", .inst = C_ARITHMETIC, .ftype = FUNC_COMPARE, .fn.compare = gt},
    {.key="eq", .inst = C_ARITHMETIC, .ftype = FUNC_COMPARE, .fn.compare = eq},
    {.key="lt", .inst = C_ARITHMETIC, .ftype = FUNC_COMPARE, .fn.compare = lt},

    {.key="local",    .inst = C_PUSH, .ftype = FUNC_MEM_PUSH, .fn.memory = push_segment},
    {.key="argument", .inst = C_PUSH, .ftype = FUNC_MEM_PUSH, .fn.memory = push_segment},
    {.key="this",     .inst = C_PUSH, .ftype = FUNC_MEM_PUSH, .fn.memory = push_segment},
    {.key="that",     .inst = C_PUSH, .ftype = FUNC_MEM_PUSH, .fn.memory = push_segment},
    {.key="static",   .inst = C_PUSH, .ftype = FUNC_MEM_PUSH, .fn.memory = push_segment},
    {.key="temp",     .inst = C_PUSH, .ftype = FUNC_MEM_PUSH, .fn.memory = push_segment},
 
    {.key="local",    .inst = C_POP, .ftype = FUNC_MEM_POP, .fn.memory = pop_segment},
    {.key="argument", .inst = C_POP, .ftype = FUNC_MEM_POP, .fn.memory = pop_segment},
    {.key="this",     .inst = C_POP, .ftype = FUNC_MEM_POP, .fn.memory = pop_segment},
    {.key="that",     .inst = C_POP, .ftype = FUNC_MEM_POP, .fn.memory = pop_segment},
    {.key="static",   .inst = C_POP, .ftype = FUNC_MEM_POP, .fn.memory = pop_segment},
    {.key="temp",     .inst = C_POP, .ftype = FUNC_MEM_POP, .fn.memory = pop_segment},

    {.key="label",    .inst = C_LABEL, .ftype = FUNC_LBL, .fn.lbl = put_label},
    {.key="goto",     .inst = C_GOTO, .ftype = FUNC_LBL,  .fn.lbl = put_goto},
    {.key="if-goto",  .inst = C_IF, .ftype = FUNC_LBL,    .fn.lbl = put_if_goto},

    {.key="call",     .inst = C_CALL,     .ftype = FUNC_CALL, .fn.call= put_call},
    {.key="function", .inst = C_FUNCTION, .ftype = FUNC_FUNC, .fn.func= put_function},
    {.key="return",   .inst = C_RETURN,   .ftype = FUNC_MATH, .fn.math= put_return}
};

#define DEFAULT_HASHTABLE_SIZE 16

hashTable *  ht_create(size_t n)
{
    hashTable *table = malloc(sizeof *table);
    if (table == NULL)
    {
        fprintf(stderr, "[ERROR] : ALLOCATION SPACE FOR THE TABLE\n");
        return NULL;
    }

    if ((table->entries = calloc(n, sizeof *table->entries)) == NULL)
    {
        fprintf(stderr, "[ERROR] : ALLOCATION SPACE FOR THE TABLE\n");
        return NULL;
    }
    
    table->count = 0;
    table->size  = n;

    return table;
}

void ht_destroy(hashTable *table)
{
    free(table->entries);
    free(table);
}

unsigned long hash(char *str)
{
    unsigned long h = 5381;
    int c;
    while ((c=*str++) != '\0')
        h = h * 33 + c;

    return h;
}

int ht_grow(hashTable *table)
{
    if (table == NULL) 
    {
        if ((table = ht_create(DEFAULT_HASHTABLE_SIZE)))
            fprintf(stderr, "[INFO] : TABLE IS NOT INITIALIZED : INITIALIZING WITH DEFAULT SIZE 16\n");
            
        else 
            return 0;
    }

    size_t newSize = table->size * 2;
    hashEntry *entries = calloc(newSize, sizeof *entries);
    if (entries == NULL) 
    {
        fprintf(stderr, "[ERROR] : ALLOCATION SPACE FOR THE TABLE\n");
        return 0;
    }


    for (size_t i=0; i < table->size; i++)
    {
        if (table->entries[i].key != NULL) 
        {
            entries[i].key   = table->entries[i].key;
            entries[i].ftype = table->entries[i].ftype;
            entries[i].fn    = table->entries[i].fn;
        }
    }

    free(table->entries);
    table->entries = entries;
    table->size = newSize;

    return 1;
}

int ht_add_entry(hashTable *table, hashEntry *entry)
{
    if (table == NULL) 
    {
        if ((table = ht_create(DEFAULT_HASHTABLE_SIZE)))
            fprintf(stderr, "[INFO] : TABLE IS NOT INITIALIZED : INITIALIZING WITH DEFAULT SIZE 16\n");
            
        else 
            return 0;
    }

    unsigned index = hash(entry->key) % table->size;

    while (table->entries[index].key != NULL)
    {
        index++;

        if (index >= table->size) index = 0;
    }

    table->entries[index].key    = entry->key;
    table->entries[index].inst   = entry->inst;
    table->entries[index].ftype  = entry->ftype;
    table->entries[index].fn     = entry->fn;
    table->count ++;

    return 1;
}

hashEntry * ht_get(hashTable *table, char *key, Instruction inst)
{
    if (table == NULL)
    {
        fprintf(stderr, "[ERROR] : TABLE IS NOT INITIALIZED\n");
        return NULL;
    }

    unsigned index = hash(key) % table->size;

    while (table->entries[index].key != NULL)
    {
        if (strcmp(table->entries[index].key, key) == 0 && table->entries[index].inst == inst)
            return table->entries + index;

        index++;
        if (index >= table->size) index = 0;
    }

    return NULL;
}

int load_VMinstructions(hashTable *table, const hashEntry *VMinsts)
{
    size_t instCount = sizeof VMinstructions / sizeof VMinstructions[0];

    for (size_t i = 0; i<instCount; i++)
    {
        hashEntry temp = VMinsts[i];
        if(!ht_add_entry(table, &temp))
            return 0;
    }
    return 1;
}

Instruction classify_instruction_type(char **args, int argCount)
{
    if      (args==NULL || argCount == 0) return EMPTY;
    else if (strcmp(args[0], "push") == 0) return C_PUSH;
    else if (strcmp(args[0], "pop")  == 0) return C_POP;
    else if (strcmp(args[0], "label")  == 0) return C_LABEL;
    else if (strcmp(args[0], "goto")  == 0) return C_GOTO;
    else if (strcmp(args[0], "if-goto")  == 0) return C_IF;
    else if (strcmp(args[0], "call")  == 0) return C_CALL;
    else if (strcmp(args[0], "function")  == 0) return C_FUNCTION;
    else if (strcmp(args[0], "return")  == 0) return C_RETURN;
    else if (argCount == 1) return C_ARITHMETIC;

    return C_INVALID;
}

SegmentType classify_segment(char *str)
{
    if      (strcmp(str, "constant") == 0) return constant;
    else if (strcmp(str, "local")    == 0) return local;
    else if (strcmp(str, "argument") == 0) return  argument;
    else if (strcmp(str, "this")     == 0) return this;
    else if (strcmp(str, "that")     == 0) return that;
    else if (strcmp(str, "static")   == 0) return sttatic;
    else if (strcmp(str, "temp")     == 0) return temp;
    else if (strcmp(str, "pointer")  == 0) return pointer;
    
    return error;
}

int get_int(char *str)
{       
    char *saveptr;
    long result = strtol(str, &saveptr, 10);
    if (*saveptr != '\0') 
    {
       fprintf(stderr, "ERROR: Invalid integer %s\n", str);
       // it should be greater than  or equal to zero
       return -1;
    }

    return (int) result;
}

int execute_instruction(FILE *fp, hashTable *table, Instruction inst, char **args, int *lbl, char *flbl, int *count, char *file)
{
    hashEntry *tempEntry;
    if (inst == C_PUSH || inst == C_POP)
        tempEntry = ht_get(table, args[1], inst);
    else
        tempEntry = ht_get(table, args[0], inst);

    if (tempEntry == NULL) 
        return 0;

    SegmentType sgmt;

    int x = 0;
    if (inst != C_ARITHMETIC)
        if ((x = get_int(args[2])) == -1) return 0;

    if (tempEntry->ftype == FUNC_LBL)
    {
        tempEntry->fn.lbl(fp, args[1]);
        return 1;
    }
    else if (tempEntry->ftype == FUNC_MEM_PUSH)
    {
        sgmt = classify_segment(tempEntry->key);
        if (sgmt == error ) return 0;

        tempEntry->fn.memory(fp, sgmt, x, file); 
        return 1;
    }
    else if (tempEntry->ftype == FUNC_POINTER_PUSH)
    {
         tempEntry->fn.pointer(fp, x); 
         return 1;
    }
    else if (tempEntry->ftype == FUNC_MEM_POP)
    {
        sgmt = classify_segment(tempEntry->key);
        if (sgmt == error ) return 0;

        tempEntry->fn.memory(fp, sgmt, x, file); 
        return 1;
    }
    else if (tempEntry->ftype == FUNC_POINTER_POP)
    {
        if (strcmp(tempEntry->key, "constant") == 0)
            tempEntry->fn.math(fp); // the misleading one
        else
            tempEntry->fn.pointer(fp, x);   
         return 1;
    }
    else if (tempEntry->ftype == FUNC_MATH) // handle math and put_return
    {
         tempEntry->fn.math(fp);
         return 1;
    }
    else if (tempEntry->ftype == FUNC_COMPARE)
    {
          tempEntry->fn.compare(fp, lbl);
          return 1;
    }
    else if (tempEntry->ftype == FUNC_CALL)
    {
        tempEntry->fn.call(fp, args[1], x, flbl, count);
        return 1;
    }
    else if (tempEntry->ftype == FUNC_FUNC)
    {
        tempEntry->fn.func(fp, args[1], x);
        return 1;
    }


    return 1;
}


