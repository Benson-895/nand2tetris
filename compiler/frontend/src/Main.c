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
    SymTable subroutineTable = make_SymTable(SUBROUTINE);

    int isJackFile = check_if_jack_file(argv[1]); 
    if (isJackFile == 1)
    {
        if (!process_file(argv[1], &engine, &classTable, &subroutineTable))
            goto exit;
    }
    else if (isJackFile == 0) // directory
    {
        if (!process_dir(argv[1], &engine, &classTable, &subroutineTable))
            goto exit;
    }
    else    // not a jack file or directory
    {
        fprintf(stderr, "[ERROR] : %s is not a jack file\n", argv[1]);
    }

exit:
    delete_SymTable(&classTable);
    delete_SymTable(&subroutineTable);
    return 0;
}
