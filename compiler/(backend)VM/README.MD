# WHAT IT DOES
- The program parses a .vm file, based on the hack specification, and outputs a corresponding .asm file.


---
# HOW IT DOES IT

- The .vm file is first copied into a buffer
``` c  
char* copy_file(char *, size_t *)  
``` 

- If copying is successful, the virtual machine instructions are loaded int a hash table
``` c
void load_VMinstructions(hashTable *, const hashEntry *)
```

- To parse the file contents, the file buffer is pointed to by a ```String_View```. Parsing does not depend on the null terminator to make it easier.
``` c 
typedef struct 
{
    char *str;
    size_t count;
} StringView;             

StringView sv(char *cstr) //   creates a String_View
```

- Next, the String_View is chopped into lines, with each line being split into arguments by spaces or tabs, and its comments removed.
``` c
svtok(String_View *, const char *delimiters) 

void remove_comments(char *) 

void extract_arguments(String_View *, char **args, int *argCount) // argCount is an int because the number of arguments is always <= 3
```

- To ensure that the right function is executed, the current instruction is classified based on the arguments/```argCount```.
``` c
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
  // in the case where the it is not an empty line or an instruction.
    C_INVALID
} Instruction; 

Instruction classify_instruction_type(char **args, size_t argCount)
```

- Next, the correct instruction is executed based on the the arguments.
- This involves searching the hash table for the correct instruction based on the arguments and the instruction type.
- After the correct entry if found, it is passed the correct arguments based on the function it has.
``` c
// see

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
    } fn;                   // the function itself
} hashEntry;

hashEntry * ht_get(hashTable *table, char *key, Instruction inst) 

int execute_instruction(FILE *fp, hashTable *table, Instruction inst, char **args, int *lbl) 
```

- The program continues until it reaches the end of the file, or fails to execute an instruction. In the former, the hack assembly code for terminating a program is executed, then memory is cleaned up. In the later, the line where the execution failed is printed (the arguments make up the line), and memory is the cleaned up.

- If a directory is given, instead of a file, the program will loop through the directory to find files with a *'.vm'* extension. The files are parse one at a time as mentioned above.


### hack assembly
- These are the instrucions based on the hack specification ```C_PUSH```, ```C_POP```, ```C_ARITHMETIC```,```C_LABEL```,  ```C_GOTO```,  ```C_IF```, ```C_CALL```, ```C_FUNCTION``` and ```C_RETURN```.

##### C_PUSH
```c
// pushed int to the top of the stack
void push_constant(FILE *, int) // code.c:34

// pushes what value LCL/ARG/THIS/THAT (plus i) points to, onto the stack
// or
// pushes what value is at TEMP/STATIC (plus i) onto the stack
void push_segment(FILE *, SegmentType , int i) // code.c:184

// pushes what value is stored at THIS/THAT  onto the stack
void push_pointer(FILE *, int ) // code.c:222
```

##### C_POP
```c
// pops an element form the stack.
void pop_constant(FILE *) 

// pops the stack and sets:
//     what LCL/ARG/THIS/THAT (plus i) points to, to the popped value
// OR
//     TEMP/STATIC (plus i) to the popped value
void pop_segment(FILE *, SegmentType, int) 

// pops the stack and then sets THIS/THAT to the popped value
void pop_pointer(FILE *, int) 
```

##### C_ARITHMETIC
- These are performed on the stack
```c
void add(FILE *)
void sub(FILE *)
void eq(FILE *, int *)
void gt(FILE *, int *)
void lt(FILE *, int *)
void neg(FILE *)
void And(FILE *)
void Or(FILE *)
void Not(FILE *)
```

##### C_LABEL
``` c
// puts a lablel onto a .asm file (based on the hack specification)
void put_label(FILE *, const char* cstr) // code.c:260
```
##### C_GOTO
``` c
// puts an unconditional jump to the label <cstr>
void put_goto(FILE *, const char* cstr) // code.c:265
```
##### C_IF
``` c
// puts the conditional jump ,JNE to the label <cstr>
void put_if_goto(FILE *, const char *cstr) // code.c:270
```
##### C_CALL
```c
// transfers control to the called function
// and puts a return address label where control comes back to 
// after executing the function
void put_call(FILE *, const char *, int , const char *, int *) 
```
##### C_FUNCTION
```c
// transfers control to the called function through an unconditional jump
// and initializes the function's local variables to zero.
void put_function(FILE *, const char *, int ) 
```
##### C_RETURN
```c
// tranfers control back to the caller.
void put_return(FILE *); 
```

---
# CHALENGES
##### Executing the instructionS
- Using multiple string compares for each segment and/or instuction is indeed easy but slow, hence why I used a hash table.
- Besides the hash table being complex, its entries are quite large, thereby making the program use quite a lot of memory.
- There is also the issue of the hash table entries having too many members, but, since each member has it usefulness, I have kept it as is.
- I plan on reading code that tacles the issue whereby there are a lot of functions to loop over and the functions take in different arguments.

##### DESIGN
- Designing has also been a problem. I can't figure out, where to best place code. Currently parse.c/h only handles copying a file and parsing its contents, code.c/h handles outputing assembly code as well as handling the hash table and executing the instructions, interface.c is where I put everything together.
- I also plan on reading code/books on system design or code desing.