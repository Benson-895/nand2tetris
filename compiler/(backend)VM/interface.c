#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

#include "code.h"
#include "parse.h"

int process_file(char *vmfile, FILE *outFile,
        hashTable *VMinstTable, 
        char **args, int *argCount,
        Instruction inst, 
        int *lbl, char *funcLbl, int *funcReturnCounter,
        char *file,
        int *vmFileCount)
{
    printf("[INFO] : Translating file <%s>\n", vmfile);

    // first file
    if (*vmFileCount == 0)
    {
        boostrap(outFile);
        // only increment once so it is not always zero. 
        // after that, count has no use.
        (*vmFileCount) ++; 
    }

    // copy file into a buffer.
    size_t fileSize;
    char *fileBuffer = copy_file(vmfile, &fileSize);
    if (fileBuffer == NULL) 
    {
        fprintf(stderr, "[ERROR] : LOADING VM FILE : %s\n", vmfile);
        return 0;
    }

    // point to the filebuffer for parsing.
    StringView s = sv(fileBuffer);
    while (s.count > 0)
    {
        // get the individual lines.
        StringView temp = svtok(&s, "\n\r");
        //__print_sv(temp);
        
        remove_comments(temp.str);

        extract_args(&temp, args, argCount);

        inst = classify_instruction_type(args, *argCount);
        if (inst == C_FUNCTION) strcpy(funcLbl, args[1]);
        
        if (inst == EMPTY) continue;

        if (!execute_instruction(outFile, VMinstTable, inst, args, lbl, funcLbl, funcReturnCounter, file))
        {
            fprintf(stderr, "[ERROR] : EXECUTING INSTRUCTION\t");
            print_args(args, *argCount);

            free(fileBuffer);
            ht_destroy(VMinstTable);
            fclose(outFile);
            return 0;
        }
    }

    free(fileBuffer);
    printf("[INFO] : Translated successfuly\n");
    return 1;
}


int process_dir(char *vmdir, StringView *vmfilePATH, FILE *outFile,
        hashTable *VMinstTable, 
        char **args, int *argCount,
        Instruction inst, 
        int *lbl, char *funclbl, int *funcReturnCounter,
        int *vmFileCount)
{
    DIR *dir = opendir(vmdir);
    if (dir == NULL)
    {
        fprintf(stderr, "[ERROR]: COULD NOT OPEN DIRECTORY : %s\n", vmdir);
        return 0;
    }
    printf("[INFO] : Translating directory <%s>\n", vmdir);

    struct dirent *file; 
    StringView fname;
    StringView fnameLessExtension;

    while ((file = readdir(dir)) != NULL)
    {
        // skip current and parent directory markers
        if (strcmp(file->d_name, ".")==0 || strcmp(file->d_name, "..")==0)
            continue;


        // check if file ends with .vm
        char *ext = strrchr(file->d_name, '.');
        if (ext != NULL && strcmp(ext, ".vm") == 0)
        {
                       size_t size = strlen(file->d_name);

            // concatnate the directory with the file name
            vmfilePATH->str = strcat(vmfilePATH->str, file->d_name);
            vmfilePATH->count += size;

            // get the name of the file less the extension for static variables.
            fname = sv(file->d_name);
            fnameLessExtension = svtok(&fname, ".");

 
            if(!process_file(vmfilePATH->str, outFile,
                        VMinstTable, 
                        args,argCount,
                        inst, 
                        lbl, funclbl, funcReturnCounter,
                        fnameLessExtension.str,
                        vmFileCount))
                {closedir(dir);  return 0;}

            sv_remove_cat(vmfilePATH, size); 
        }


    }

    closedir(dir);
    return 1;
}


int main(int argc, char **argv)
{
    if (argc != 3) 
    {
        fprintf(stderr, "[USAGE] : <exe> <.vm file>/<dir> <.asm>\n");
        return 1;
    }

    // load the vm instructions into a table.
    hashTable *VMTable = ht_create(64);
    load_VMinstructions(VMTable, VMinstructions);
 
    // a save for a single lines commands.
    char *tokens[5] = {0};
    int tokenCount = 0;

    Instruction instruct = EMPTY;

    // for keeping vm emulator declared lables unique.
    int labelCounter = 0;
    char *funclbl = malloc(32);
    if (!funclbl) {fprintf(stderr, "[ERROR]: ALLOCATING FUNCTION RETURN LABEL SPACE\n"); return 1;}
    int funcRetCounter = 1;

    StringView vmfileDIR;
    vmfileDIR.str = malloc(1024);
    if (!vmfileDIR.str ) {fprintf(stderr, "[ERROR]: ALLOCATING vmfileDIR SPACE\n"); return 1;}
    // not using sv() because I am copying
    vmfileDIR.str  = strcpy(vmfileDIR.str , argv[1]);
    vmfileDIR.str = strcat(vmfileDIR.str , "/");
    vmfileDIR.count = strlen(argv[1])+1;

    // the number of .vm files found
    int vmFiles = 0;


    // .asm file 
    FILE *asmfile = fopen(argv[2], "w");
    if (!asmfile) {fprintf(stderr, "[ERROR]: COULD NOT OPEN FILE : %s\n", argv[2]); return 0;}

    char *tempfile = strrchr(argv[1], '.');
    if (tempfile != NULL &&  (strcmp(tempfile, ".vm") == 0))   // a file
    {
        if(!process_file(argv[1], asmfile,
                    VMTable, 
                    tokens, &tokenCount,
                    instruct, 
                    &labelCounter, funclbl, &funcRetCounter, "file$var",
                    &vmFiles))
        {
                free(funclbl);
                ht_destroy(VMTable);
                fclose(asmfile);

                return 1;
        }
    }
    else    // a directory
    {
        if(!process_dir(argv[1], &vmfileDIR, asmfile,
                    VMTable, 
                    tokens, &tokenCount,
                    instruct, 
                    &labelCounter, funclbl, &funcRetCounter,
                    &vmFiles))
         {
                free(funclbl);
                free(vmfileDIR.str);
                ht_destroy(VMTable);
                fclose(asmfile);

                return 1;
        }
    }


    terminate_program(asmfile);

    free(funclbl);
    free(vmfileDIR.str);
    ht_destroy(VMTable);
    fclose(asmfile);

    return 0;
}
