#include <dirent.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

#include "analyzer.h"
#include "tokenizer.h"
#include "compilationEngine.h"

// checks if the file extension (if there is one) is '.jack'
int check_if_jack_file(const char *jackFilePath)
{
    char *ext = strrchr(jackFilePath, '.');
    if (ext != NULL )
    {
        if (strcmp(ext, ".jack") == 0) return 1;
        char* tmp = ext;
        tmp = strrchr(jackFilePath, '/');
        if (tmp == NULL) return -1; // not a .jack file or 
    }
    // dir or not a jack file
    return 0; // not a jack file
}

char* copy_file(const char *filePath)
{
    FILE *file = fopen(filePath, "rb");
    if (!file)
    { 
        fprintf(stderr, "\033[31m" "[ERROR]" "\033[0m" ": COULD NOT LOAD FILE : %s\n", filePath); 
        return NULL; 
    }
    

    if (fseek(file, 0, SEEK_END) != 0) { goto terminate; }

    long size = ftell(file);
    if (size == -1) goto terminate;

    char *buffer = malloc(size + 1);
    if (!buffer) { goto terminate; }

    rewind(file);

    size_t readSize = fread(buffer, 1, (size_t) size, file);
    if (readSize != (size_t) size) { free(buffer); goto terminate; }

    buffer[size] = '\0';
    fclose(file);
    return buffer;
    
terminate:
    fclose(file);
    fprintf(stderr, "\033[31m" "[ERROR]" "\033[0m" ": COULD NOT LOAD FILE : %s\n", filePath);
    return NULL;
}

char* create_output_file_path(const char *jackFile)
{
    size_t size = strlen(jackFile);
    char *outFile = malloc(size - 1);
    if (outFile == NULL) 
        goto terminate2;

    memcpy(outFile, jackFile, size-2);
    outFile[size-2] = '\0';
    char *find = strrchr(outFile, '.');
    if (find == NULL) { free(outFile); goto terminate2; }
    
    *(find + 1) = 'v';
    *(find + 2) = 'm';

    return outFile;

terminate2:
    fprintf(stderr, "\033[31m" "[ERROR]" "\033[0m" " : CREATING OUTPUT FILE FOR : %s\n", jackFile);
    return NULL;
}

bool process_file(const char *jackFilePath, Engine *e, 
        SymTable *classTable, SymTable *subroutineTable)
{
    char *jackFile = copy_file(jackFilePath);
    if (jackFile == NULL) return false; // failed to copy file 
                                        
    char *vmFile  = create_output_file_path(jackFilePath);
    if (vmFile == NULL) { free(jackFile); return false;} // failed to create output file

    e->out  = fopen(vmFile, "w");
    if (e->out == NULL) { free(jackFile); free(vmFile); return false; }

    init_Scanner(jackFile, &e->sc);
    recycle_SymTable(classTable);
    recycle_SymTable(subroutineTable);

    remove_spaceNcomments(&e->sc);

    if (!compile_class(e, classTable, subroutineTable))
    {
        free(jackFile);
        free(vmFile);
        fclose(e->out);
        return false;
    }

    char *b = strrchr(jackFilePath, '/');
    if (b) printf("\33[34m" "[INFO]" "\033[0m" " : %-20s : parsed\n", (b+1));
    else printf("\33[34m" "[INFO]" "\033[0m" " : %-20s : parsed\n", jackFilePath);

    free(jackFile);
    free(vmFile);
    fclose(e->out);
    return true;
}


char* get_full_file_path(const char *dir, const char *fileName)
{
    // create a buffer of size strlen(dir) + strlen(fileName) + 2
    // copy the dir to a buffer
    // concatnate it with the file name
    
    // + 2 -> one for '/' and one for '\0'
    size_t size = (strlen(dir) + strlen(fileName) + 2);
    char *buffer = malloc(size);
    strcpy(buffer, dir);
    strcat(buffer, "/");
    strcat(buffer, fileName);
    buffer[size - 1] = '\0';

    return buffer;
}

bool process_dir(const char *jackFileDir, Engine *e, 
        SymTable *classTable, SymTable *subroutineTable)
{
    DIR *dir = opendir(jackFileDir);
    if (dir == NULL)
    {
        perror("opendir");
        fprintf(stderr, "\033[33m" "[ERROR] : COULD NOT OPEN DIR %s\n" "\033[0m", jackFileDir);
        return false; 
    }
    printf("\33[34m" "[INFO]" "\033[0m" " : Parsing directory    : %s\n", jackFileDir);

    struct dirent *file;

    while ((file = readdir(dir)) != NULL)
    {
        // skip current and parent directories
        if (strcmp(file->d_name, ".") == 0 || strcmp(file->d_name, "..") == 0) continue;

        if (check_if_jack_file(file->d_name) == 1)
        {
            char* filePath = get_full_file_path(jackFileDir, file->d_name);
            if (!process_file(filePath, e, classTable, subroutineTable))
            {
                closedir(dir);
                free(filePath);
                return false;
            }
            free(filePath);
        }
    }

    //printf("[INFO] : DIRECTORY PARSED SUCCESSFULLY\n\n");
    closedir(dir);
    return true;
}

