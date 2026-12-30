#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#include "../compilationEngine.h"
#include "../tokenizer.h"


static char* get_cstr(Engine *e)
{
    size_t size = e->currentToken.size + 1;
    char* tmp = malloc(size);
    if (!tmp) 
    {
        fprintf(e->out, "\033[33m" "[ERROR] : Failed to copy class name\n" "\033[0m");
        return NULL;
    }
    tmp[size - 1] = '\0';
    memcpy(tmp, e->currentToken.start, e->currentToken.size);
    return tmp;
}

static void get_varType(Engine *e, Variable *var)
{
    switch (e->currentToken.start[0])
    {
        case 'i':
            var->type = "int";
            var->typeSize = 3;
            break;
        case 'c':
            var->type = "char";
            var->typeSize = 4;
            break;
        case 'b':
            var->type = "boolean";
            var->typeSize = 7;
            break;
        default:
            var->type     = e->currentToken.start;
            var->typeSize = e->sc.current - e->currentToken.start;
    }
}

static void get_varName(Engine *e, Variable *var)
{
    var->name = e->currentToken.start;
    var->nameSize = e->sc.current - e->currentToken.start;
}


// ===============================
//      FORWARD DECLARATIONS
// ===============================
bool compile_class(Engine *e, SymTable *classT, SymTable *subroutineT);
static bool compile_class_var_dec(Engine *e, SymTable *classT,
        Variable *var, SegmentCounter *i);
static bool compile_subroutine(Engine *e, SymTable *classT, SymTable *subroutineT,
        Variable *var, SegmentCounter *i, LabelCounter *lc,
        char* className);
static bool compile_parameter_list(Engine *e, SymTable *subroutineT,
        Variable *var, SegmentCounter *i);
static bool compile_subroutine_body(Engine *e, SymTable *classT, SymTable *subroutineT,
        Variable *var, SegmentCounter *i, LabelCounter *lc,
        char* className, char* functionName, bool isMethod);
static bool compile_var_dec(Engine *e, SymTable *subroutineT,
        Variable *var, SegmentCounter *i, unsigned *varCount);

static bool compile_statements(Engine *e, SymTable *classT, SymTable *subroutineT, LabelCounter *lc, 
        char* className);
static bool compile_let(Engine *e, SymTable *classT, SymTable *subroutineT, char* className);
static bool compile_if(Engine *e, SymTable *classT, SymTable *subroutineT, LabelCounter *lc,
        char* className);
static bool compile_while(Engine *e, SymTable *classT, SymTable *subroutineT, LabelCounter *lc,
        char* className);
static bool compile_do(Engine *e, SymTable *classT, SymTable *subroutineT, char* className);
static bool compile_return(Engine *e, SymTable *classT, SymTable *subroutineT, char* className);

static bool compile_term(Engine *e, SymTable *classT, SymTable *subroutineT, char* className);
static bool compile_expression(Engine *e, SymTable *classT, SymTable *subroutineT, char* className);
static bool compile_expression_list(Engine *e, SymTable *classT, SymTable *subroutineT, int *n,
        char* className);
static bool compile_subroutine_call(Engine *e, SymTable *classT, SymTable *subroutineT, char* className);



// ======================
//      EXPRESSIONS
// ======================
static bool is_keyword_const(Engine *e)
{
    return engine_check_keyword(e, "true")  ||
           engine_check_keyword(e, "false") ||
           engine_check_keyword(e, "null")  ||
           engine_check_keyword(e, "this");
}

// integerConst | stringConst | keywordConst | '(' expression ')' | unaryOp term |
// subroutineCall | varName '[' expression ']'
static bool compile_term(Engine *e, SymTable *classT, SymTable *subroutineT, char* className)
{
    // integerconst stringconst keywordconst
    if (engine_check_type(e, INT_CONST) ||
        engine_check_type(e, STRING_CONST) ||
        is_keyword_const(e) )
    {
        if (engine_check_type(e, STRING_CONST))
            print_token(&e->currentToken, e->out);
        else
            engine_push_token(e, "push");
        engine_advance(e);
    }
    else if (engine_check_type(e, SYMBOL) && (*e->currentToken.start == '('))
    {
        // advance '('
        engine_advance(e);
        if (!compile_expression(e, classT, subroutineT, className)) return false;
        if (!engine_expect_symbol(e, ')')) return false;
    }
    else if (engine_check_type(e, SYMBOL) &&
            (*e->currentToken.start == '-' || *e->currentToken.start == '~'))
    {
        Token toktmp = e->currentToken;
        engine_advance(e);
        if (!compile_term(e, classT, subroutineT, className)) return false;
        if (*toktmp.start == '-') fprintf(e->out, "\tneg\n");
        else fprintf(e->out, "\tnot\n");
    }
    // subroutine call
    else if (engine_check_type(e, IDENTIFIER) &&
                ((engine_peek_next_char(e) == '.') || (engine_peek_next_char(e) == '(')))
    {
        if (!compile_subroutine_call(e, classT, subroutineT, className)) return false;
    }
    //varname or varname[expression]
    else if (engine_check_type(e, IDENTIFIER))
    {
        fprintf(e->out, "\tpush ");
        lookup_and_print_var(subroutineT, classT,
                e->currentToken.start, e->sc.current - e->currentToken.start, e->out);
        engine_advance(e);
        if (engine_check_symbol(e, '['))
        {
            engine_advance(e);
            if (!compile_expression(e, classT, subroutineT, className)) return false;
            fprintf(e->out, "\tadd\n"
                    "\tpop  pointer 1\n"
                    "\tpush that 0\n");
            if (!engine_expect_symbol(e, ']')) return false;
            
        }
    }
    // empty term
    else
    {
        engine_print_error(e, "MISSING TERM");
        return false;
    }

    return true;
}

static bool is_operator(char c)
{
    return (c == '+' ||
            c == '-' ||
            c == '*' ||
            c == '/' ||
            c == '&' ||
            c == '|' ||
            c == '<' ||
            c == '>' ||
            c == '=');
}

// term (op term)*
static bool compile_expression(Engine *e, SymTable *classT, SymTable *subroutineT, char* className)
{
    if (!compile_term(e, classT, subroutineT, className)) return false;

    while (engine_check_type(e, SYMBOL) && is_operator(*e->currentToken.start))
    {
        // print the operator
        Token toktmp = e->currentToken;
        engine_advance(e);
        if (!compile_term(e, classT, subroutineT, className)) return false;
        print_token(&toktmp, e->out);
    }

    return true;
}

// (expression ( ',' expression)* )?
static bool compile_expression_list(Engine *e, SymTable *classT, SymTable *subroutineT, int *n, 
        char* className)
{

    // empty expression list
    if (engine_check_symbol(e, ')'))
    {
        return true;
    }

    if (!compile_expression(e, classT, subroutineT, className)) return false;
    (*n)++;
    while (engine_check_symbol(e, ','))
    {
        engine_advance(e);
        if (!compile_expression(e, classT, subroutineT, className)) return false;
        (*n)++;
    }

    return true;
}

/* subroutineName '(' expressionList ')' | (className/variableName) '.' subroutineName
 *
 * should be in a do or let statement
 * it should also, be of the format func(), classname.func() or varname.func()
 *
 * CASE func()
 *  The compiler pre-appends its class's name and a '.' to become classname.func
 *  The class name is obtained in 'compile_class'
 *  --------- VM ---------
 *      push pointer 0
 *      call className.func 1
 *
 *
 * CASE string.func()
 *  the compiler searches for the string before '.' in the symbol tables
 *  if found it is a variable name (it should be a local variable) and it is replaced
 *   with its type (from the symbol tables) which should be its class name
 *   --------- VM ---------
 *      push segment i
 *      call type.func 1
 *
 *  if not found, it is a class name and hence printed as is in the .vm file with no push statement
 *   --------- VM ---------
 *      call classname.func 
 *
*/
static bool compile_subroutine_call(Engine *e, SymTable *classT, SymTable *subroutineT, char* className)
{
    if (!engine_check_type(e, IDENTIFIER))
    {
        engine_print_error(e, "EXPECTED A SUBROUTINE NAME");
        return false;
    }
    Token toktmp1 = e->currentToken;
    engine_advance(e);

    int nVars = 0, nArgs = 0;
    Token toktmp2   = {0};
    int x           = -1;
    bool isMethod   = engine_check_symbol(e, '.');
    bool isClassT     = false;
    if (isMethod)
    {
        if ((x=lookup_SymTable(subroutineT, toktmp1.start, toktmp1.size)) != -1)
        {
            fprintf(e->out, "\tpush %s %d\n", varKinds[subroutineT->variables[x].kind], 
                    subroutineT->variables[x].num);
            nArgs++;
        }
        else if ((x = lookup_SymTable(classT, toktmp1.start, toktmp1.size)) != -1)
        {
            isClassT = true;
            fprintf(e->out, "\tpush %s %d\n", varKinds[classT->variables[x].kind],
                    classT->variables[x].num);
            nArgs++;
        }

        engine_advance(e);
        if (!engine_check_type(e, IDENTIFIER))
        {
            engine_print_error(e, "EXPECTED A SUBROUTINE NAME/KEYWORD");
            return false;
        }

        toktmp2 = e->currentToken;
        engine_advance(e);
    }
    else
        fprintf(e->out, "\tpush pointer 0\n");

    if (!engine_expect_symbol(e, '(')) return false;
    if (!compile_expression_list(e, classT, subroutineT, &nVars, className)) return false;
    if (!engine_expect_symbol(e, ')')) return false;



    // TODO: better printing function
    if (isMethod)
    {
        // the first token is a variable name and it exists in the symbol tables.
        if (x > -1)
        {
            SymTable *tmp = (isClassT) ? classT : subroutineT;
            fprintf(e->out, "\tcall %.*s.%.*s", 
                    tmp->variables[x].typeSize, tmp->variables[x].type, 
                    toktmp2.size, toktmp2.start);
        }
        // the first token is a class name and it does not exist in the symbol tables.
        else
            fprintf(e->out, "\tcall %.*s.%.*s", 
                    toktmp1.size, toktmp1.start, 
                    toktmp2.size, toktmp2.start);
    }
    else
    {
        fprintf(e->out, "\tcall %s.%.*s", className, toktmp1.size, toktmp1.start);
    }
    fprintf(e->out," %d\n", nVars + nArgs);

    return true;
}


// ====================
//      STATEMENTS
// ====================
/*{'let'} {varName} ('[' expression ']') = {expression?}
 *
 * ------ VM -------
 *      compileExpression(s)
 *      'pop var' (search for var in the symbol tables)
 */ 
static bool compile_let(Engine *e, SymTable *classT, SymTable *subroutineT, char* className)
{

    engine_advance(e);

    // varName
    if (!engine_check_type(e, IDENTIFIER))
    {
        engine_print_error(e, "EXPECTED AN IDENTIFIER");
        return false;
    }
    Token toktmp = e->currentToken;
    engine_advance(e);


    bool isArray = engine_check_symbol(e, '[');
    if (isArray)
    {
        fprintf(e->out, "\tpush ");
        if (!lookup_and_print_var(subroutineT, classT,
                toktmp.start, toktmp.size, e->out))
            return false;

        engine_advance(e);

        if (!compile_expression(e, classT, subroutineT, className)) return false;
        fprintf(e->out, "\tadd\n");

        if (!engine_expect_symbol(e, ']')) return false;
    }

    if (!engine_expect_symbol(e, '=')) return false;
    if (!compile_expression(e, classT, subroutineT, className)) return false;
    
    if (!engine_expect_symbol(e, ';')) return false;
    if (isArray)
    {
        fprintf(e->out, "\tpop  temp 0\n"
                        "\tpop  pointer 1\n"
                        "\tpush temp 0\n"
                        "\tpop  that 0\n");
    }
    else
    {
        fprintf(e->out, "\tpop  ");
        lookup_and_print_var(subroutineT, classT,
                    toktmp.start, toktmp.size, e->out);
    }
    return  true;
}

/* 'if' '(' expression ')' '{' statements '}' ( 'else' '{' statements '}' )?
 *
 * ------ VM -------
 *      compileExpression
 *      'not'
 *      'if-goto L1'
 *      compileStatement(s) 
 *      'goto L2'
 * 'Label L1'
 *      compileStatements
 * 'Label L2'
 */
static bool compile_if(Engine *e, SymTable *classT, SymTable *subroutineT, LabelCounter *lc, 
        char* className)
{
    // if
    engine_advance(e);

    int ifltmp = lc->ifL++;
    // '(' expression ')'
    if (!engine_expect_symbol(e, '(')) return false;
    if (!compile_expression(e, classT, subroutineT, className)) return false;
    if (!engine_expect_symbol(e, ')')) return false;
   
    fprintf(e->out, "\tnot\n" "\tif-goto IF-COND2-L%d\n", ifltmp);
    
    // '{' statements '}'
    if (!engine_expect_symbol(e, '{')) return false;
    if (!compile_statements(e, classT, subroutineT, lc, className)) return false;
    if (!engine_expect_symbol(e, '}')) return false;

    fprintf(e->out, "\tgoto IF-END-L%d\n" "label IF-COND2-L%d\n", ifltmp, ifltmp);


    // else '{ statements '}'
    if (engine_check_keyword(e, "else"))
    {
//        engine_push_token(e, "push");
        engine_advance(e);
       // '{' statements '}'
        if (!engine_expect_symbol(e, '{')) return false;
        if (!compile_statements(e, classT, subroutineT, lc, className)) return false;
        if (!engine_expect_symbol(e, '}')) return false;
    }

    fprintf(e->out, "label IF-END-L%d\n", ifltmp);

    return true;
}

/* 'while' '(' expressions ')' '{' statements '}'
 * 
 * ------ VM -------
 * Label L1
 *      compileExpression(s)
 *      not
 *      if-goto L2
 *      compileStatement(s)
 *      goto L1
 * Label L2
 */
static bool compile_while(Engine *e, SymTable *classT, SymTable *subroutineT, LabelCounter *lc, 
        char* className)
{
    // while
    engine_advance(e);

    unsigned whileLtmp = lc->whileL++;
    fprintf(e->out, "label WHILE-COND-L%d\n", whileLtmp);
    // '(' expression ')'
    if (!engine_expect_symbol(e, '(')) return false;
    if (!compile_expression(e, classT, subroutineT, className)) return false;
    if (!engine_expect_symbol(e, ')')) return false;
    fprintf(e->out, "\tnot\n" "\tif-goto WHILE-END-L%d\n", whileLtmp);

    // '{' statements '}'
    if (!engine_expect_symbol(e, '{')) return false;
    if (!compile_statements(e, classT, subroutineT, lc, className)) return false;
    if (!engine_expect_symbol(e, '}')) return false;
    fprintf(e->out, "\tgoto WHILE-COND-L%d\n" "label WHILE-END-L%d\n", whileLtmp, whileLtmp);

    return true;
}

/* 'do' subroutineCall ';'
 *
 * ------ VM -------
 *      compileExpression(s)
 *      'pop  temp 0'
 */
static bool compile_do(Engine *e, SymTable *classT, SymTable *subroutineT, char* className)
{

    // print do keyword
    engine_advance(e);

    if (!compile_subroutine_call(e, classT, subroutineT, className)) return false;

    if (!engine_expect_symbol(e, ';')) return false;

    fprintf(e->out, "\tpop  temp 0\n");

    return true;
}

/* 'return' expression? ';'
 *
 *      compileExpression(s)
 *      'return'
 *  OR
 *      'push constant 0'
 *      'return'
 *
 * OR (in the case of a constructor where the jack code is 'return this'
 *      'push pointer 0'
 *
 *      return
 */
static bool compile_return(Engine *e, SymTable *classT, SymTable *subroutineT, char* className)
{

    // print return keyword
    engine_advance(e);

    if (!engine_check_symbol(e, ';'))
    {
        if (engine_check_keyword(e, "this"))
        {
            fprintf(e->out, "\tpush pointer 0\n");
            engine_advance(e);
        }
        else 
            if (!compile_expression(e, classT, subroutineT, className))
                    return false;
    }
    else
        fprintf(e->out, "\tpush constant 0\n");

    if (!engine_expect_symbol(e, ';')) return false;
    fprintf(e->out, "\treturn\n\n");
    return true;
}

// statements -> statement*
// statement  -> letStatement | doStatement | ifStatement | whileStatement | returnStatement
static bool compile_statements(Engine *e, SymTable *classT, SymTable *subroutineT, LabelCounter *lc, 
        char* className)
{

    while (engine_check_type(e, KEYWORD))
    {
        if (engine_check_keyword(e, "let"))
                {if (!compile_let(e, classT, subroutineT, className))    return false;}
        else if (engine_check_keyword(e, "do"))
                {if (!compile_do(e, classT, subroutineT, className))     return false;}
        else if (engine_check_keyword(e, "if"))
                {if (!compile_if(e, classT, subroutineT, lc, className))     return false;}
        else if (engine_check_keyword(e, "while"))
                {if (!compile_while(e, classT, subroutineT, lc, className))  return false;}
        else if (engine_check_keyword(e, "return"))
                {if (!compile_return(e, classT, subroutineT, className)) return false;}
        else
            break;
    }

    return true;
}


// ============================
//      PROGRAM STRUCTURE
// ============================
// 'var' type varName (',' varName)* ';'
static bool compile_var_dec(Engine *e, SymTable *subroutineT,
        Variable *var, SegmentCounter *i, unsigned *varCount)
{
    var->kind = LOCAL;

    // the var keyword
    engine_advance(e);

    if (engine_check_keyword(e, "int")         ||
            engine_check_keyword(e, "char")    ||
            engine_check_keyword(e, "boolean") ||
            engine_check_type(e, IDENTIFIER))
    {
        get_varType(e, var);
        engine_advance(e);
    }
    else
    {
        engine_print_error(e, "EXPECTED VARIABLE TYPE\n");
        return false;
    }

    if (engine_check_type(e, IDENTIFIER))
    {
        get_varName(e, var);
        engine_advance(e);
        append(subroutineT, var, &i->locali);
    }
    else
    {
        engine_print_error(e, "EXPECTED VARIABLE NAME\n");
        return false;
    }

    (*varCount)++;

    while (engine_check_symbol(e, ','))
    {
        engine_advance(e);

        if (engine_check_type(e, IDENTIFIER))
        {
            get_varName(e, var);
            engine_advance(e);
            append(subroutineT, var, &i->locali);
        }
        else
        {
            engine_print_error(e, "EXPECTED VARIABLE NAME\n");
            return false;
        }

        (*varCount)++;
    }

    if (!engine_expect_symbol(e, ';')) return false;


    return true;
}

// '{' varDec* statements '}'
static bool compile_subroutine_body(Engine *e, SymTable *classT, SymTable *subroutineT,
        Variable *var, SegmentCounter *i, LabelCounter *lc,
        char* className, char* functionName, bool isMethod)
{

    if (!engine_expect_symbol(e, '{')) return false;

    unsigned varCount = 0;
    // zero or more variables
    while (engine_check_keyword(e, "var"))
        if (!compile_var_dec(e, subroutineT, var, i, &varCount)) return false;

    fprintf(e->out, "function %s.%s %d\n", className, functionName, varCount);

    if (isMethod)
    {
        fprintf(e->out, "\tpush argument 0\n" "\tpop  pointer 0\n");
    }
    /* in the case of a constructor the function name is 'new'
     *
     * this prints the VM code for allocating memory for an objects members 
     * ('feild' and/or 'static')
     */
    else if (strcmp(functionName, "new") == 0)
    {
        fprintf(e->out, "\tpush constant %d\n" 
                "\tcall Memory.alloc 1\n"
                "\tpop  pointer 0\n", 
                i->thisi);
    }
    
    if (!compile_statements(e, classT, subroutineT, lc, className)) return false;

    if (!engine_expect_symbol(e, '}')) return false;

    return true;
}

// (type name) (',' type name)*?
static bool compile_parameter_list(Engine *e, SymTable *subroutineT,
        Variable *var, SegmentCounter *i)
{

    // varType
    // TODO: type checking needs its own function.
    while (!engine_check_symbol(e, ')'))
    {

        var->kind = ARGUMENT;
        if (engine_check_keyword(e, "int")          ||
                engine_check_keyword(e, "char")     ||
                engine_check_keyword(e, "boolean")  ||
                engine_check_type(e, IDENTIFIER))
        {
            get_varType(e, var);
            engine_advance(e);
        }
        else
        {
            engine_print_error(e, "EXPECTED VARIABLE TYPE");
            return false;
        }

        if (engine_check_type(e, IDENTIFIER))
        {
            get_varName(e, var);
            engine_advance(e);
        }
        else
        {
            engine_print_error(e, "EXPECTED VARIABLE NAME\n");
            return false;
        }

        append(subroutineT, var, &i->argumenti);
        if (!engine_check_symbol(e, ')'))
            if(!engine_expect_symbol(e, ',')) return false;
    }

    return true;
}

/* ('constructor' | 'function' | 'method'), ('void' |type), subroutineName, '('parameterList')', subroutineBody
* 
*   compileParameterList
*   compileVarDec
*   ouotput 'function className.subroutineName localVarCount'
*   compileStatement(s)
*
* to get localVarCount you have to first run compile_var_dec
* which is in compile_subroutine_body
*
* this becomes 
* ------- VM ---------
*   'function className.subroutineName localVarCount'
*           compileStatement(s)
*
* if the subroutine is a constructor
* ------- VM ---------
*   'function className.subroutineName localVarCount'
*       push constant thisCount
*       call Memory.alloc 1
*       pop pointer 0
*       compileStatement(s)
*
* if the subroutine is a method 
* ------- VM ---------
*    'function className.subroutineName localVarCount'
*       pop  argument 0
*       push pointer 0
*
* the above code has been implemented in compile_subroutine_body 
* because it has to be printed after 'function className.subroutineName localVarCount'
* which can only be fully figured out after 'compile_var_dec' and before 'compile_statements'
*
* Note that for every subroutine (constructor, method, funcition) declared in a file, 
* the compiler pre-appends its class name-which is also the file name-and '.'. This is also in 
* 'compile_subroutine_body
*/
static bool compile_subroutine(Engine *e, SymTable *classT, SymTable *subroutineT,
        Variable *var, SegmentCounter *i, LabelCounter *lc, 
        char* className)
{
    bool isMethod = (e->currentToken.start[0] == 'm') ? true : false;
    engine_advance(e);

    // TODO: Make a function for checking the type
    if (engine_check_type(e, IDENTIFIER)        ||
            engine_check_keyword(e, "int")      ||
            engine_check_keyword(e, "char")     ||
            engine_check_keyword(e, "boolean")  ||
            engine_check_keyword(e, "void"))
        engine_advance(e);
    else
    {
        engine_print_error(e, "EXPECTED A RETURN TYPE OR VOID");
        return false;
    }

    if (!engine_check_type(e, IDENTIFIER))
    {
        engine_print_error(e, "EXPECTED A SUBROUTINE NAME");
        return false;
    }
    char* functionName = get_cstr(e);
    engine_advance(e);

    if (!engine_expect_symbol(e, '(')) goto free_function_name;

    if (!compile_parameter_list(e, subroutineT, var, i)) goto free_function_name;

    if (!engine_expect_symbol(e, ')')) goto free_function_name;

    if (!compile_subroutine_body(e, classT, subroutineT, var, i, lc, className, functionName, isMethod))
        goto free_function_name;

    free(functionName);
    return true;

free_function_name:
    free(functionName);
    return false;
}

// ('static' | 'field') type variableName (',' variableName)* ';'
static bool compile_class_var_dec(Engine *e, SymTable *classT,
        Variable *var, SegmentCounter *i)
{

    // varKind
    if (e->currentToken.start[0] == 'f') var->kind = THIS;
    else var->kind = STATIC;
    engine_advance(e);

    // varType
    // TODO: type checking needs its own function.
    if (engine_check_keyword(e, "int")          ||
            engine_check_keyword(e, "char")     ||
            engine_check_keyword(e, "boolean")  ||
            engine_check_type(e, IDENTIFIER))
    {
        get_varType(e, var);
        engine_advance(e);
    }
    else
    {
        engine_print_error(e, "EXPECTED A VARIABLE TYPE");
        return false;
    }

    // name and nameSize
    if (!engine_check_type(e, IDENTIFIER))
    {
        engine_print_error(e, "EXPECTED AN IDENTIFIER");
        return false;
    }
    get_varName(e, var);
    engine_advance(e);

    append(classT, var, (var->kind == THIS) ? &i->thisi : &i->statici);

    while (engine_check_symbol(e, ','))
    {
        engine_advance(e);
        // name and nameSize
        if (!engine_check_type(e, IDENTIFIER))
        {
            engine_print_error(e, "EXPECTED AN IDENTIFIER");
            return false;
        }
        get_varName(e, var);
        append(classT, var, (var->kind == THIS) ? &i->thisi : &i->statici);
        engine_advance(e);
    }

    if (!engine_expect_symbol(e, ';')) return false;

    return true;
}


// 'class' className '{' classVarDec* subroutineDec* '}'
bool compile_class(Engine *e, SymTable *classT, SymTable *subroutineT)
{
    // grab the first token
    // this should be the first token
    engine_advance(e);
    if (!engine_check_keyword(e, "class"))
    {
        engine_print_error(e, "EXPECTED KEYWORD 'class'");
        return false;
    }
    engine_advance(e);

    if (!engine_check_type(e, IDENTIFIER))
    {
        engine_print_error(e, "EXPECTED AN IDENTIFIER");
        return false;
    }
    char *className = get_cstr(e);
    if (!className) goto free;
    engine_advance(e);

    if (!engine_expect_symbol(e, '{')) goto free;

    SegmentCounter i = {0};
    Variable var = {.name=NULL, .nameSize=0,
                    .type=NULL, .typeSize=0,
                    .kind=0, .num=0
    };



    // calss variable declarations
    while (engine_check_keyword(e, "static") || engine_check_keyword(e, "field"))
        if (!compile_class_var_dec(e, classT, &var, &i)) goto free;


    // methods and funcs
    var = make_variable("this", 4, className, strlen(className), ARGUMENT);
    // if lablel counter
    LabelCounter labelCounter = {.ifL=0, .whileL=0};
    while (engine_check_keyword(e, "constructor") ||
                engine_check_keyword(e, "method")      ||
                engine_check_keyword(e, "function"))
    {
        recycle_SymTable(subroutineT);
        i.argumenti = 0;
        i.locali    = 0;
        if (engine_check_keyword(e, "method")) append(subroutineT, &var, &i.argumenti);
        if(!compile_subroutine(e, classT, subroutineT, &var, &i, &labelCounter, className))
            goto free;
    }



    if (!engine_expect_symbol(e, '}')) goto free;

    free(className);
    return true;

free:
    free(className);
    return false;
}
