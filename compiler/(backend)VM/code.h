#include <stdio.h>

#ifndef CODE_H
#define CODE_H

typedef enum InstructionType
{
    // for empty lines after removing comments/whitespace
    EMPTY,

    C_PUSH,
    C_POP,
    C_ARITHMETIC,
    C_LABEL,
    C_GOTO,
    C_IF,
    C_CALL,
    C_FUNCTION,
    C_RETURN,
    // in the case where the it is not an empty line or an instruction.
    C_INVALID
} Instruction;

typedef enum RAMsegment
{
    constant,
    local, 
    argument,
    this, 
    that,
    sttatic,
    temp,
    pointer,

    error

} SegmentType;

char* select_SegmentPointer(SegmentType sgmt);
void init_stackPointer(FILE *fp);
void terminate_program(FILE *fp);
void push_constant(FILE *fp, int num);
void pop_constant(FILE *fp);
void add(FILE *fp);
void sub(FILE *fp);
void eq(FILE *fp, int *lbl);
void gt(FILE *fp, int *lbl);
void lt(FILE *fp, int *lbl);
void neg(FILE *fp);
void And(FILE *fp);
void Or(FILE *fp);
void Not(FILE *fp);

void push_segment(FILE *fp, SegmentType sgmt, int i, char *file);
void pop_segment(FILE *fp, SegmentType sgmt, int i, char *file);
void push_pointer(FILE *fp, int i);
void pop_pointer(FILE *fp, int i);

void put_label(FILE *fp, const char* cstr);
void put_goto(FILE *fp, const char* cstr);
void put_if_goto(FILE *fp, const char *cstr);

void put_call(FILE *fp, const char *cstr, int nArgs, const char *flbl, int *count);
void put_function(FILE *fp, const char *cstr, int nVars);
void put_return(FILE *fp);
void boostrap(FILE *fp);

// ##########################################################
// ##########################################################
// ##########################################################

typedef void (*f_math)    (FILE *);
typedef void (*f_pointer) (FILE *, int); //stack this that 
typedef void (*f_compare) (FILE *, int *);
typedef void (*f_mem)     (FILE *, SegmentType, int, char *);

typedef void (*f_lbl)     (FILE *, const char *);
typedef void (*f_call)    (FILE *, const char *, int, const char*, int *);
typedef void (*f_func)    (FILE *, const char *, int);
// I will use f_math for put_return

typedef enum 
{
    FUNC_MATH,
    FUNC_POINTER_PUSH,
    FUNC_POINTER_POP,
    FUNC_COMPARE,
    FUNC_MEM_PUSH,
    FUNC_MEM_POP,
    FUNC_LBL,
    FUNC_CALL,
    FUNC_FUNC
}FunctionType;

typedef struct KeyValuePair
{
    char *key;              // for hashing and searching
    Instruction inst;       // to get the right entry when searching
    FunctionType ftype;     // to pass the correct arguments to the function
    union 
    {
        f_math     math;
        f_pointer  pointer;
        f_compare  compare;
        f_mem      memory;
        f_lbl      lbl;
        f_call     call;
        f_func     func;
    } fn;                   // the function itself
} hashEntry;

extern const hashEntry VMinstructions[];

typedef struct
{
    hashEntry *entries;
    size_t count;
    size_t size;
} hashTable;


hashTable *  ht_create(size_t n);
void ht_destroy(hashTable *table);
hashEntry * ht_get(hashTable *table, char *key, Instruction inst);
int load_VMinstructions(hashTable *table, const hashEntry *VMinsts);
Instruction classify_instruction_type(char **args, int argCount);
SegmentType classify_segment(char *str);
int get_int(char *str);
int execute_instruction(FILE *fp, hashTable *table, Instruction inst, char **args, int *lbl, char *flbl, int *count, char *file);


#endif
