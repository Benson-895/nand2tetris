#ifndef COMPILATION_ENGINE_H
#define COMPILATION_ENGINE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

#include "tokenizer.h"

typedef struct
{
    Scanner sc;
    Token currentToken;
    FILE *out;
    char intCheck[6];
} Engine;

typedef enum
{
    THIS,
    STATIC,
    LOCAL,
    ARGUMENT
} varKind;

//for printing
extern const char* varKinds[];

/*
 * a variable entry in the class and method system tables.
 *
 * the names point to a token in the (current) file buffer
 * since each file has its own .vm file
 * the same goes for the type.
 *
 */
typedef struct
{
    char*   name;
    int     nameSize;      // used for printing since it lives in the file buffer
    char*   type;
    int     typeSize;
    varKind kind;
    int     num;
} Variable;

typedef enum
{
    CLASS_,
    SUBROUTINE                  // subroutine level.
} SymType;

extern const char* sysTypes[2];

typedef struct
{
    Variable *variables;
    SymType type;           // this is for classifying and printing errors 
    size_t count;
    size_t size;
} SymTable;

typedef struct 
{
    unsigned thisi;
    unsigned statici;
    unsigned argumenti;
    unsigned locali;
} SegmentCounter;

typedef struct
{
    unsigned ifL;
    unsigned whileL;
} LabelCounter;


// ==================
//      engine
// ==================
void engine_advance(Engine *e);
void engine_print(Engine *e, const char* cstr);
void engine_push_token(Engine *e, const char* cstr);
void engine_print_error(Engine *e, const char *msg);
char engine_peek_next_char(Engine *e);
bool engine_check_type(Engine *e, TokenType type);
bool engine_check_keyword(Engine *e, const char *keyword);
bool engine_check_symbol(Engine *e, const char symbol);
bool engine_expect_symbol(Engine *e, const char symbol);


// ==================
//      parser
// ==================
/*
 * this function parses a jack class and outputs its tree in a .xml file.
 * In jack, a file can only have on class, with the file name being similar its class name.
 * The resulting .xml file has the same name as the jack file and class name.
 *
 * This function also outputs a message in the terminal once parsing is done or stops in the event
 * of an error
 * errors in the jack code are outputed in the corresponding .xml file
 *
 */
bool compile_class(Engine *e, SymTable *classTable, SymTable *methodTable);


// =====================
//      systable
// =====================
Variable make_variable(char* name, unsigned nameSize, char* type, size_t typeSize, varKind kind);
SymTable make_SymTable(SymType type);
void recycle_SymTable(SymTable *sym);
void delete_SymTable(SymTable *sym);
void printT(SymTable *sym);     // print system table
bool append(SymTable *sym, Variable *var, unsigned *i);
int lookup_SymTable(SymTable *sym, char* varName, int nameSize);
int lookup_and_print_var(SymTable *methodT, SymTable *classT,
        char* varName, int nameSize, 
        FILE *outfile);


// =====================
//      Write
// =====================
void write_Push(FILE *outFile, char* segment, int i);
void write_Pop(FILE *outFile, char* segment, int i);
void write_Arithmetic(FILE *outFile, char symbol);
void write_Label(FILE *outFile, char* label, int i);
void write_Goto(FILE *outFile, char* label, int i);
void write_If(FILE *outFile, char* label, int i);
void write_Call(FILE *outFile, char* name, int nameSize, 
        char* name2, int nameSize2, 
        int nArgs);
void write_Function(FILE *outFile, char* className, char* funcName, int nVars);
void write_Return(FILE *outFile);
void write_Constant(FILE *outFile, Token *tk);



#endif
