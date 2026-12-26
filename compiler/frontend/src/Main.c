#include <stdio.h>

#include "analyzer.h"
#include "tokenizer.h"
#include "compilationEngine.h"


int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "\033[33m" "[USAGE] : <exe> <jack file> or <jack file(s) dir>\n");
        return 0;
    }

    // setup
    Engine engine;
    load_symbols();
    SymTable classTable = make_SymTable(CLASS_);
    SymTable methodTable = make_SymTable(METHOD);

    int isJackFile = check_if_jack_file(argv[1]); 
    if (isJackFile == 1)
    {
        if (!process_file(argv[1], &engine, &classTable, &methodTable))
            return 1;
    }
    else if (isJackFile == 0) // directory
    {
        if (!process_dir(argv[1], &engine, &classTable, &methodTable))
             return 1;
    }
    else    // not a jack file or directory
    {
        fprintf(stderr, "[ERROR] : %s is not a jack file\n", argv[1]);
        return 0;
     }

    delete_SymTable(&classTable);
    delete_SymTable(&methodTable);
    return 0;
}
